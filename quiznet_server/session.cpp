#include "./include/session.h"
#include "./include/config.h"
#include "./include/player.h"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <iostream>
#include <random>
#include <sstream>
#include <thread>

GameSession::GameSession(int id, const std::string& name, const std::vector<int>& themeIds,
    const std::string& difficulty, int nbQuestions, int timeLimit,
    const std::string& mode, int maxPlayers, int creatorId)
    : sessionId(id)
    , sessionName(name)
    , themeIds(themeIds)
    , difficulty(difficulty)
    , nbQuestions(nbQuestions)
    , timeLimit(timeLimit)
    , mode(mode)
    , maxPlayers(maxPlayers)
    , creatorId(creatorId)
    , status(SessionStatus::WAITING)
    , currentQuestionNum(0)
    , questionAnswered(false)
{
}

GameSession::~GameSession()
{
    if (gameThread.joinable()) {
        gameThread.join();
    }
}

int GameSession::getPlayerCount() const
{
    std::lock_guard<std::mutex> lock(playersMutex);
    return players.size();
}

bool GameSession::addPlayer(std::shared_ptr<Player> player)
{
    std::lock_guard<std::mutex> lock(playersMutex);

    if (players.size() >= static_cast<size_t>(maxPlayers)) {
        return false;
    }

    if (status != SessionStatus::WAITING) {
        return false;
    }

    players[player->getId()] = player;

    // Initialiser les jokers
    playerJokers[player->getId()]["fifty"] = 1;
    playerJokers[player->getId()]["skip"] = 1;

    // Initialiser les stats
    PlayerStats stats;
    stats.playerId = player->getId();
    stats.pseudo = player->getPseudo();
    stats.score = 0;
    stats.correctAnswers = 0;
    stats.lives = (mode == "battle") ? DEFAULT_LIVES_BATTLE : 999;
    stats.eliminated = false;
    stats.eliminatedAt = 0;
    playerStats[player->getId()] = stats;

    std::cout << "[SESSION " << sessionId << "] Joueur ajouté: " << player->getPseudo()
              << " (" << players.size() << "/" << maxPlayers << ")" << std::endl;

    return true;
}

bool GameSession::removePlayer(int playerId)
{
    std::lock_guard<std::mutex> lock(playersMutex);

    auto it = players.find(playerId);
    if (it == players.end()) {
        return false;
    }

    std::string pseudo = it->second->getPseudo();
    players.erase(it);

    std::cout << "[SESSION " << sessionId << "] Joueur retiré: " << pseudo
              << " (" << players.size() << "/" << maxPlayers << ")" << std::endl;

    // Si le créateur part, transférer à un autre joueur
    if (playerId == creatorId && !players.empty()) {
        int oldCreator = creatorId;
        creatorId = players.begin()->first;
        std::string newCreatorPseudo = players.begin()->second->getPseudo();

        std::cout << "[SESSION " << sessionId << "] Nouveau créateur: " << newCreatorPseudo << std::endl;

        // Notifier le changement
        std::stringstream ss;
        ss << "POST creator/changed\n"
           << "{\"oldCreator\":\"" << pseudo << "\","
           << "\"newCreator\":\"" << newCreatorPseudo << "\"}\n";  
        broadcastToPlayers(ss.str());
    }

    return true;
}

bool GameSession::hasPlayer(int playerId) const
{
    std::lock_guard<std::mutex> lock(playersMutex);
    return players.find(playerId) != players.end();
}

std::vector<std::string> GameSession::getPlayerNames() const
{
    std::lock_guard<std::mutex> lock(playersMutex);
    std::vector<std::string> names;
    for (const auto& pair : players) {
        names.push_back(pair.second->getPseudo());
    }
    return names;
}

std::shared_ptr<Player> GameSession::getPlayer(int playerId)
{
    std::lock_guard<std::mutex> lock(playersMutex);
    auto it = players.find(playerId);
    if (it != players.end()) {
        return it->second;
    }
    return nullptr;
}

void GameSession::setCreator(int playerId)
{
    creatorId = playerId;
}

bool GameSession::canStart() const
{
    if (status != SessionStatus::WAITING) {
        return false;
    }
    
    // Mode solo : 1 joueur minimum
    if (mode == "solo") {
        return getPlayerCount() >= 1;
    }
    
    // Mode battle : 2 joueurs minimum
    return getPlayerCount() >= 2;
}

void GameSession::start(Database* db)
{
    if (!canStart()) {
        std::cout << "[SESSION " << sessionId << "] Impossible de démarrer" << std::endl;
        return;
    }

    std::cout << "[SESSION " << sessionId << "] Démarrage de la partie..." << std::endl;

    status = SessionStatus::PLAYING;

    // Charger les questions
    questions = db->getQuestionsByThemesAndDifficulty(themeIds, difficulty, nbQuestions);

    if (questions.empty()) {
        std::cout << "[SESSION " << sessionId << "] ERREUR: Aucune question trouvée" << std::endl;
        status = SessionStatus::FINISHED;
        return;
    }

    std::cout << "[SESSION " << sessionId << "] " << questions.size() << " questions chargées" << std::endl;

    // Lancer le thread de jeu
    gameThread = std::thread(&GameSession::gameLoop, this, db);
}

void GameSession::gameLoop(Database* db)
{
    std::cout << "[SESSION " << sessionId << "] Boucle de jeu démarrée" << std::endl;

    // Compte à rebours
    for (int i = COUNTDOWN_SECONDS; i > 0; i--) {
        std::stringstream ss;
        ss << "POST session/countdown\n{\"countdown\":" << i << "}\n"; 
        broadcastToPlayers(ss.str());
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }

    // Boucle sur chaque question
    for (size_t i = 0; i < questions.size(); i++) {
        // CORRECTION: Vérifier si des joueurs sont toujours connectés
        {
            std::lock_guard<std::mutex> lock(playersMutex);
            if (players.empty()) {
                std::cout << "[SESSION " << sessionId << "] Aucun joueur connecté - Arrêt de la session" << std::endl;
                break;
            }
        }

        currentQuestionNum = i + 1;
        const Question& question = questions[i];

        std::cout << "[SESSION " << sessionId << "] Question " << currentQuestionNum
                  << "/" << questions.size() << std::endl;

        // Envoyer la question
        sendQuestionToPlayers(question);

        // Attendre les réponses
        waitForAnswers();

        // Calculer les scores
        calculateScores(question);

        // Gérer les éliminations en mode Battle
        if (mode == "battle") {
            handleEliminationsInBattle();
        }

        // Envoyer les résultats
        sendResultsToPlayers(question);

        // Vérifier fin de partie en mode Battle
        if (mode == "battle") {
            int playersAlive = 0;
            for (const auto& pair : playerStats) {
                if (!pair.second.eliminated)
                    playersAlive++;
            }

            if (playersAlive <= 1) {
                std::cout << "[SESSION " << sessionId << "] Fin Battle: 1 survivant" << std::endl;
                break;
            }
        }

        // Pause entre questions
        if (i < questions.size() - 1) {
            std::this_thread::sleep_for(std::chrono::seconds(QUESTION_PAUSE_SECONDS));
        }
    }

    // Fin de partie
    sendFinalResults();

    status = SessionStatus::FINISHED;
    std::cout << "[SESSION " << sessionId << "] Partie terminée" << std::endl;
}

void GameSession::sendQuestionToPlayers(const Question& question)
{
    std::string message = generateQuestionJson(question, currentQuestionNum);

    // Réinitialiser les réponses
    {
        std::lock_guard<std::mutex> lock(answersMutex);
        currentAnswers.clear();
        questionAnswered = false;
    }

    broadcastToPlayers(message);
}

void GameSession::waitForAnswers()
{
    auto startTime = std::chrono::steady_clock::now();
    auto endTime = startTime + std::chrono::seconds(timeLimit);

    std::cout << "[SESSION " << sessionId << "] Attente des réponses (timeout: " 
              << timeLimit << "s, joueurs: " << players.size() << ")" << std::endl;

    while (std::chrono::steady_clock::now() < endTime) {
        {
            std::lock_guard<std::mutex> lock(answersMutex);
            std::lock_guard<std::mutex> lockPlayers(playersMutex);

            // CORRECTION: Sortir si plus aucun joueur connecté
            if (players.empty()) {
                std::cout << "[SESSION " << sessionId << "] Plus aucun joueur - Sortie de waitForAnswers" << std::endl;
                break;
            }

            // Vérifier si tous les joueurs ont répondu
            size_t answeredCount = 0;
            for (const auto& pair : players) {
                if (currentAnswers.find(pair.first) != currentAnswers.end()) {
                    answeredCount++;
                }
            }

            // Log périodique du statut
            auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::steady_clock::now() - startTime
            ).count();
            

            if (answeredCount == players.size() && players.size() > 0) {
                std::cout << "[SESSION " << sessionId << "] Tous les joueurs ont répondu" << std::endl;
                break;
            }
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    // Marquer comme timeout ceux qui n'ont pas répondu
    {
        std::lock_guard<std::mutex> lock(answersMutex);
        std::lock_guard<std::mutex> lockPlayers(playersMutex);

        int timeoutCount = 0;
        for (const auto& pair : players) {
            if (currentAnswers.find(pair.first) == currentAnswers.end()) {
                PlayerAnswer answer;
                answer.playerId = pair.first;
                answer.pseudo = pair.second->getPseudo();
                answer.answerIndex = -1; // Pas de réponse
                answer.correct = false;
                answer.points = 0;
                answer.responseTime = timeLimit;
                answer.submitTime = std::chrono::steady_clock::now();
                currentAnswers[pair.first] = answer;
                timeoutCount++;
            }
        }
        
        if (timeoutCount > 0) {
            std::cout << "[SESSION " << sessionId << "] " << timeoutCount 
                      << " joueur(s) en timeout" << std::endl;
        }
    }
}

void GameSession::processAnswer(int playerId, int answerIndex, const std::string& textAnswer, double responseTime)
{
    std::lock_guard<std::mutex> lock(answersMutex);

    // Vérifier si déjà répondu
    if (currentAnswers.find(playerId) != currentAnswers.end()) {
        std::cout << "[SESSION " << sessionId << "] Joueur " << playerId << " a déjà répondu" << std::endl;
        return;
    }

    PlayerAnswer answer;
    answer.playerId = playerId;

    auto player = getPlayer(playerId);
    if (player) {
        answer.pseudo = player->getPseudo();
    }

    answer.answerIndex = answerIndex;
    answer.textAnswer = textAnswer;
    answer.responseTime = responseTime;
    answer.submitTime = std::chrono::steady_clock::now();

    currentAnswers[playerId] = answer;

    std::cout << "[SESSION " << sessionId << "] Réponse reçue de " << answer.pseudo 
              << " (question " << currentQuestionNum << ")" << std::endl;
}

void GameSession::calculateScores(const Question& question)
{
    std::lock_guard<std::mutex> lock(answersMutex);

    // Déterminer la bonne réponse
    for (auto& pair : currentAnswers) {
        PlayerAnswer& answer = pair.second;

        // Vérifier la réponse
        if (question.type == "qcm" || question.type == "boolean") {
            answer.correct = (answer.answerIndex == question.correctAnswer);
        } else if (question.type == "text") {
            // Comparaison insensible à la casse
            std::string userAnswer = answer.textAnswer;
            std::string correctAnswer = question.correctText;

            std::transform(userAnswer.begin(), userAnswer.end(), userAnswer.begin(), ::tolower);
            std::transform(correctAnswer.begin(), correctAnswer.end(), correctAnswer.begin(), ::tolower);

            answer.correct = (userAnswer == correctAnswer);
        }

        // Calculer les points
        if (answer.correct && answer.answerIndex != -2) { // -2 = skip
            int basePoints = 0;
            int bonus = 0;

            if (difficulty == "facile") {
                basePoints = POINTS_FACILE;
                bonus = BONUS_FACILE;
            } else if (difficulty == "moyen") {
                basePoints = POINTS_MOYEN;
                bonus = BONUS_MOYEN;
            } else if (difficulty == "difficile") {
                basePoints = POINTS_DIFFICILE;
                bonus = BONUS_DIFFICILE;
            }

            answer.points = basePoints;

            // Bonus de rapidité (première moitié du temps)
            if (answer.responseTime <= timeLimit / 2.0) {
                answer.points += bonus;
            }
        } else {
            answer.points = 0;
        }

        // Mettre à jour les stats
        if (playerStats.find(answer.playerId) != playerStats.end()) {
            playerStats[answer.playerId].score += answer.points;
            if (answer.correct) {
                playerStats[answer.playerId].correctAnswers++;
            }

            answer.totalScore = playerStats[answer.playerId].score;
            answer.lives = playerStats[answer.playerId].lives;
        }
    }
}

void GameSession::handleEliminationsInBattle()
{
    if (mode != "battle")
        return;

    std::lock_guard<std::mutex> lock(answersMutex);

    // Trouver le joueur le plus lent
    int slowestPlayerId = -1;
    auto slowestTime = std::chrono::steady_clock::time_point::min();

    for (const auto& pair : currentAnswers) {
        const PlayerAnswer& answer = pair.second;
        if (answer.answerIndex != -2 && // Pas skip
            !playerStats[answer.playerId].eliminated && answer.submitTime > slowestTime) {
            slowestTime = answer.submitTime;
            slowestPlayerId = answer.playerId;
        }
    }

    // Perte de vie pour:
    // 1. Réponses incorrectes
    // 2. Le joueur le plus lent
    for (auto& pair : currentAnswers) {
        PlayerAnswer& answer = pair.second;

        if (playerStats[answer.playerId].eliminated)
            continue;
        if (answer.answerIndex == -2)
            continue; // Skip protège

        bool loseLife = false;

        // Réponse incorrecte
        if (!answer.correct) {
            loseLife = true;
        }

        // Dernier joueur
        if (answer.playerId == slowestPlayerId) {
            loseLife = true;
        }

        if (loseLife && playerStats[answer.playerId].lives > 0) {
            playerStats[answer.playerId].lives--;

            if (playerStats[answer.playerId].lives == 0) {
                playerStats[answer.playerId].eliminated = true;
                playerStats[answer.playerId].eliminatedAt = currentQuestionNum;
                answer.eliminated = true;

                std::cout << "[SESSION " << sessionId << "] Joueur éliminé: "
                          << answer.pseudo << " à la question " << currentQuestionNum << std::endl;
            }
        }

        answer.lives = playerStats[answer.playerId].lives;
        answer.eliminated = playerStats[answer.playerId].eliminated;
    }
}

void GameSession::sendResultsToPlayers(const Question& question)
{
    std::string message = generateResultsJson(question);
    broadcastToPlayers(message);
}

void GameSession::sendFinalResults()
{
    std::string message = generateFinalResultsJson();
    broadcastToPlayers(message);
}

void GameSession::broadcastToPlayers(const std::string& message)
{
    std::lock_guard<std::mutex> lock(playersMutex);

    std::cout << "[SESSION " << sessionId << "] Broadcast à " 
              << players.size() << " joueur(s): " 
              << message.substr(0, 50) << "..." << std::endl;

    for (auto& pair : players) {
        std::cout << "[SESSION " << sessionId << "]   → Envoi à " 
                  << pair.second->getPseudo() << std::endl;
        pair.second->sendMessage(message);
    }
}

std::string GameSession::generateQuestionJson(const Question& question, int questionNum) const
{
    std::stringstream ss;
    ss << "POST question/new\n{";
    ss << "\"questionId\":" << question.id << ",";
    ss << "\"questionNum\":" << questionNum << ",";
    ss << "\"totalQuestions\":" << questions.size() << ",";
    ss << "\"type\":\"" << question.type << "\",";
    ss << "\"difficulty\":\"" << difficulty << "\",";
    ss << "\"question\":\"" << question.question << "\",";
    ss << "\"timeLimit\":" << timeLimit << ",";
    ss << "\"theme\":\"";

    // Ajouter le nom du thème (simplifié)
    if (!themeIds.empty()) {
        ss << "Mixed";
    }
    ss << "\"";

    if (question.type == "qcm") {
        ss << ",\"answers\":[";
        for (size_t i = 0; i < question.answers.size(); i++) {
            ss << "\"" << question.answers[i] << "\"";
            if (i < question.answers.size() - 1)
                ss << ",";
        }
        ss << "]";
    }

    ss << "}";
    return ss.str() + "\n";  // Ajouter \n final pour le client
}

std::string GameSession::generateResultsJson(const Question& question) const
{
    std::stringstream ss;
    ss << "POST question/results\n{";

    // Réponse correcte
    if (question.type == "qcm" || question.type == "boolean") {
        ss << "\"correctAnswer\":" << question.correctAnswer << ",";
    }

    if (question.type == "qcm" && question.correctAnswer < static_cast<int>(question.answers.size())) {
        ss << "\"correctAnswerText\":\"" << question.answers[question.correctAnswer] << "\",";
    } else if (question.type == "text") {
        ss << "\"correctAnswerText\":\"" << question.correctText << "\",";
    }

    ss << "\"explanation\":\"" << question.explanation << "\",";

    // Résultats des joueurs
    ss << "\"results\":[";

    bool first = true;
    for (const auto& pair : currentAnswers) {
        if (!first)
            ss << ",";
        first = false;

        const PlayerAnswer& answer = pair.second;
        ss << "{";
        ss << "\"pseudo\":\"" << answer.pseudo << "\",";
        ss << "\"answer\":" << answer.answerIndex << ",";
        ss << "\"correct\":" << (answer.correct ? "true" : "false") << ",";
        ss << "\"points\":" << answer.points << ",";
        ss << "\"totalScore\":" << answer.totalScore << ",";
        ss << "\"responseTime\":" << answer.responseTime;

        if (mode == "battle") {
            ss << ",\"lives\":" << answer.lives;
            ss << ",\"eliminated\":" << (answer.eliminated ? "true" : "false");
        }

        ss << "}";
    }

    ss << "]}";
    return ss.str() + "\n";  // Ajouter \n final pour le client
}

std::string GameSession::generateFinalResultsJson() const
{
    std::stringstream ss;
    ss << "POST session/finished\n{";
    ss << "\"mode\":\"" << mode << "\",";

    // Créer un vecteur de stats pour le tri
    std::vector<PlayerStats> sortedStats;
    for (const auto& pair : playerStats) {
        sortedStats.push_back(pair.second);
    }

    // Trier selon le mode
    if (mode == "battle") {
        std::sort(sortedStats.begin(), sortedStats.end(), [](const PlayerStats& a, const PlayerStats& b) {
            if (a.lives != b.lives)
                return a.lives > b.lives;
            if (a.eliminatedAt != b.eliminatedAt)
                return a.eliminatedAt > b.eliminatedAt;
            return a.score > b.score;
        });

        if (!sortedStats.empty()) {
            ss << "\"winner\":\"" << sortedStats[0].pseudo << "\",";
        }
    } else {
        std::sort(sortedStats.begin(), sortedStats.end(), [](const PlayerStats& a, const PlayerStats& b) {
            return a.score > b.score;
        });
    }

    // Classement
    ss << "\"ranking\":[";
    for (size_t i = 0; i < sortedStats.size(); i++) {
        if (i > 0)
            ss << ",";
        const PlayerStats& stats = sortedStats[i];

        ss << "{";
        ss << "\"rank\":" << (i + 1) << ",";
        ss << "\"pseudo\":\"" << stats.pseudo << "\",";
        ss << "\"score\":" << stats.score << ",";
        ss << "\"correctAnswers\":" << stats.correctAnswers;

        if (mode == "battle") {
            ss << ",\"lives\":" << stats.lives;
            ss << ",\"eliminated\":" << (stats.eliminated ? "true" : "false");
            if (stats.eliminated) {
                ss << ",\"eliminatedAt\":" << stats.eliminatedAt;
            }
        }

        ss << "}";
    }
    ss << "]}";

    return ss.str() + "\n";  // Ajouter \n final pour le client
}

void GameSession::processJoker(int playerId, const std::string& jokerType, std::vector<std::string>& remainingAnswers)
{
    std::lock_guard<std::mutex> lock(answersMutex);

    // Vérifier si le joker est disponible
    if (playerJokers[playerId][jokerType] <= 0) {
        std::cout << "[SESSION " << sessionId << "] Joker " << jokerType 
                  << " non disponible pour joueur " << playerId << std::endl;
        return;  // Garder void mais ne rien faire
    }

    std::cout << "[SESSION " << sessionId << "] Joker " << jokerType 
              << " utilisé par joueur " << playerId << std::endl;

    playerJokers[playerId][jokerType]--;

    if (jokerType == "fifty" && currentQuestionNum > 0) {
        const Question& currentQuestion = questions[currentQuestionNum - 1];
        if (currentQuestion.type == "qcm") {
            // Garder la bonne réponse + une mauvaise au hasard
            std::vector<int> wrongIndices;
            for (int i = 0; i < static_cast<int>(currentQuestion.answers.size()); i++) {
                if (i != currentQuestion.correctAnswer) {
                    wrongIndices.push_back(i);
                }
            }

            // Garder 2 réponses: la bonne + 1 mauvaise
            if (wrongIndices.size() > 1) {
                std::random_device rd;
                std::mt19937 g(rd());
                std::shuffle(wrongIndices.begin(), wrongIndices.end(), g);
                wrongIndices.resize(1);
            }

            remainingAnswers.push_back(currentQuestion.answers[currentQuestion.correctAnswer]);
            for (int idx : wrongIndices) {
                remainingAnswers.push_back(currentQuestion.answers[idx]);
            }
        }
    } else if (jokerType == "skip") {
        // Marquer comme skip
        PlayerAnswer answer;
        answer.playerId = playerId;
        auto player = getPlayer(playerId);
        if (player) {
            answer.pseudo = player->getPseudo();
        }
        answer.answerIndex = -2; // Skip
        answer.correct = false;
        answer.points = 0;
        answer.responseTime = 0;
        answer.submitTime = std::chrono::steady_clock::now();
        currentAnswers[playerId] = answer;
    }
}