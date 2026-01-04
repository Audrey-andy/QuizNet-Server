#include "./include/server.h"
#include "./include/config.h"
#include <algorithm>
#include <arpa/inet.h>
#include <cstring>
#include <iostream>
#include <netinet/in.h>
#include <sstream>
#include <sys/socket.h>
#include <unistd.h>

QuizNetServer::QuizNetServer(const std::string& name, int tcpPort, int udpPort)
    : serverName(name)
    , tcpPort(tcpPort)
    , udpPort(udpPort)
    , tcpSocket(-1)
    , udpSocket(-1)
    , running(false)
    , nextSessionId(1)
    , nextPlayerId(1)
{
}

QuizNetServer::~QuizNetServer()
{
    stop();
}

bool QuizNetServer::initialize()
{
    std::cout << "[INIT] Initialisation du serveur..." << std::endl;

    if (!initDatabase()) {
        std::cerr << "[INIT] Échec initialisation base de données" << std::endl;
        return false;
    }

    if (!initTcpSocket()) {
        std::cerr << "[INIT] Échec initialisation socket TCP" << std::endl;
        return false;
    }

    if (!initUdpSocket()) {
        std::cerr << "[INIT] Échec initialisation socket UDP" << std::endl;
        return false;
    }

    std::cout << "[INIT] Serveur initialisé avec succès" << std::endl;
    return true;
}

bool QuizNetServer::initDatabase()
{
    database = std::make_unique<Database>(DB_PATH);
    return database->initialize();
}

bool QuizNetServer::initTcpSocket()
{
    tcpSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (tcpSocket < 0) {
        std::cerr << "[TCP] Erreur création socket" << std::endl;
        return false;
    }

    // Réutilisation de l'adresse
    int opt = 1;
    if (setsockopt(tcpSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        std::cerr << "[TCP] Erreur setsockopt" << std::endl;
        close(tcpSocket);
        return false;
    }

    // Bind
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(tcpPort);

    if (bind(tcpSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "[TCP] Erreur bind sur port " << tcpPort << std::endl;
        close(tcpSocket);
        return false;
    }

    // Listen
    if (listen(tcpSocket, 10) < 0) {
        std::cerr << "[TCP] Erreur listen" << std::endl;
        close(tcpSocket);
        return false;
    }

    std::cout << "[TCP] Socket initialisé sur port " << tcpPort << std::endl;
    return true;
}

bool QuizNetServer::initUdpSocket()
{
    udpSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (udpSocket < 0) {
        std::cerr << "[UDP] Erreur création socket" << std::endl;
        return false;
    }

    // Broadcast
    int opt = 1;
    if (setsockopt(udpSocket, SOL_SOCKET, SO_BROADCAST, &opt, sizeof(opt)) < 0) {
        std::cerr << "[UDP] Erreur setsockopt broadcast" << std::endl;
        close(udpSocket);
        return false;
    }

    // Réutilisation
    if (setsockopt(udpSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        std::cerr << "[UDP] Erreur setsockopt reuseaddr" << std::endl;
        close(udpSocket);
        return false;
    }

    // Bind
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(udpPort);

    if (bind(udpSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "[UDP] Erreur bind sur port " << udpPort << std::endl;
        close(udpSocket);
        return false;
    }

    std::cout << "[UDP] Socket initialisé sur port " << udpPort << std::endl;
    return true;
}

void QuizNetServer::start()
{
    running = true;

    // Lancer le thread UDP
    udpThread = std::thread(&QuizNetServer::udpDiscoveryThread, this);

    // Lancer le thread TCP accept
    tcpAcceptThread = std::thread(&QuizNetServer::tcpAcceptLoop, this);

    std::cout << "[START] Serveur démarré" << std::endl;
}

void QuizNetServer::stop()
{
    if (!running)
        return;

    std::cout << "[STOP] Arrêt du serveur..." << std::endl;
    running = false;

    // Fermer les sockets
    if (tcpSocket >= 0)
        close(tcpSocket);
    if (udpSocket >= 0)
        close(udpSocket);

    // Attendre les threads
    if (udpThread.joinable())
        udpThread.join();
    if (tcpAcceptThread.joinable())
        tcpAcceptThread.join();

    // Attendre les threads clients
    for (auto& thread : clientThreads) {
        if (thread.joinable())
            thread.join();
    }

    std::cout << "[STOP] Serveur arrêté" << std::endl;
}

void QuizNetServer::udpDiscoveryThread()
{
    std::cout << "[UDP] Thread de découverte démarré" << std::endl;

    char buffer[BUFFER_SIZE];
    struct sockaddr_in clientAddr;
    socklen_t clientLen = sizeof(clientAddr);

    while (running) {
        memset(buffer, 0, BUFFER_SIZE);

        ssize_t received = recvfrom(udpSocket, buffer, BUFFER_SIZE - 1, 0,
            (struct sockaddr*)&clientAddr, &clientLen);

        if (received < 0) {
            if (running) {
                std::cerr << "[UDP] Erreur recvfrom" << std::endl;
            }
            continue;
        }

        std::string message(buffer);
        std::cout << "[UDP] Reçu: " << message << " de "
                  << inet_ntoa(clientAddr.sin_addr) << std::endl;

        // Vérifier le message
        if (message.find(UDP_DISCOVERY_MESSAGE) != std::string::npos) {
            // Répondre avec format standard
            std::stringstream response;
            response << "hello i'm a quiznet server:" << serverName << ":" << tcpPort;

            std::string responseStr = response.str();
            sendto(udpSocket, responseStr.c_str(), responseStr.length(), 0,
                (struct sockaddr*)&clientAddr, clientLen);

            std::cout << "[UDP] Réponse envoyée: " << responseStr << std::endl;
        }
    }

    std::cout << "[UDP] Thread de découverte terminé" << std::endl;
}

void QuizNetServer::tcpAcceptLoop()
{
    std::cout << "[TCP] Thread d'acceptation démarré" << std::endl;

    while (running) {
        struct sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);

        int clientSocket = accept(tcpSocket, (struct sockaddr*)&clientAddr, &clientLen);

        if (clientSocket < 0) {
            if (running) {
                std::cerr << "[TCP] Erreur accept" << std::endl;
            }
            continue;
        }

        std::cout << "[TCP] Nouvelle connexion de " << inet_ntoa(clientAddr.sin_addr)
                  << ":" << ntohs(clientAddr.sin_port) << std::endl;

        // Créer un thread pour gérer le client
        clientThreads.emplace_back(&QuizNetServer::handleClient, this, clientSocket);
    }

    std::cout << "[TCP] Thread d'acceptation terminé" << std::endl;
}

void QuizNetServer::handleClient(int clientSocket)
{
    std::cout << "[CLIENT " << clientSocket << "] Thread de gestion démarré" << std::endl;

    char buffer[BUFFER_SIZE];
    std::shared_ptr<Player> player = nullptr;

    while (running) {
        memset(buffer, 0, BUFFER_SIZE);

        ssize_t received = recv(clientSocket, buffer, BUFFER_SIZE - 1, 0);

        if (received <= 0) {
            std::cout << "[CLIENT " << clientSocket << "] Déconnexion" << std::endl;
            break;
        }

        std::string data(buffer, received);
        
        for (size_t i = 0; i < std::min(size_t(30), data.length()); i++) {
            if (data[i] == '\n') std::cout << "\\n";
            else if (data[i] == '\r') std::cout << "\\r";
            else std::cout << data[i];
        }
        std::cout << std::endl;

        // Parser le message (format: COMMAND\n{JSON} ou juste COMMAND)
        size_t newlinePos = data.find('\n');
        
        
        std::string command;
        std::string jsonData;
        
        if (newlinePos == std::string::npos) {
            // Pas de newline : c'est juste une commande sans JSON
            command = data;
            jsonData = "";
        } else {
            // Format classique : COMMAND\n{JSON}
            command = data.substr(0, newlinePos);
            jsonData = data.substr(newlinePos + 1);
        }

        // Traiter le message
        processClientMessage(clientSocket, command, jsonData, player);
    }

    // Nettoyage à la déconnexion
    if (player) {
        player->disconnect();
        removePlayerFromSession(player);

        std::lock_guard<std::mutex> lock(playersMutex);
        connectedPlayers.erase(player->getId());
    }

    close(clientSocket);
    std::cout << "[CLIENT " << clientSocket << "] Thread terminé" << std::endl;
}

void QuizNetServer::processClientMessage(int clientSocket, const std::string& command,
    const std::string& jsonData, std::shared_ptr<Player>& player)
{
    std::cout << "[PROCESS] Processing command: '" << command << "'" << std::endl;

    if (command.find("player/register") != std::string::npos) {
        handleRegister(clientSocket, jsonData, player);
    } else if (command.find("player/login") != std::string::npos) {
        handleLogin(clientSocket, jsonData, player);
    } else if (command.find("themes/list") != std::string::npos) {
        handleGetThemes(clientSocket);
    } else if (command.find("sessions/list") != std::string::npos) {
        handleGetSessions(clientSocket);
    } else if (command.find("session/create") != std::string::npos) {
        if (player)
            handleCreateSession(clientSocket, jsonData, player);
        else
            sendError(clientSocket, "401", "Not logged in");
    } else if (command.find("session/join") != std::string::npos) {
        if (player)
            handleJoinSession(clientSocket, jsonData, player);
        else
            sendError(clientSocket, "401", "Not logged in");
    } else if (command.find("session/start") != std::string::npos) {
        if (player)
            handleStartSession(clientSocket, jsonData, player);
        else
            sendError(clientSocket, "401", "Not logged in");
    } else if (command.find("answer/submit") != std::string::npos) {
        if (player)
            handleSubmitAnswer(clientSocket, jsonData, player);
        else
            sendError(clientSocket, "401", "Not logged in");
    } else if (command.find("joker/use") != std::string::npos) {
        if (player)
            handleJokerUse(clientSocket, jsonData, player);
        else
            sendError(clientSocket, "401", "Not logged in");
    } else {
        std::cout << "[CLIENT] Commande inconnue: " << command << std::endl;
        sendError(clientSocket, "400", "Unknown command");
    }
}

// Fonction helper pour parser JSON simple (sans bibliothèque externe)
// Format attendu: {"key":"value","key2":123}
std::map<std::string, std::string> parseSimpleJson(const std::string& json)
{
    std::map<std::string, std::string> result;

    size_t pos = 0;
    while (pos < json.length()) {
        // Trouver le début d'une clé
        size_t keyStart = json.find('"', pos);
        if (keyStart == std::string::npos)
            break;
        keyStart++;

        size_t keyEnd = json.find('"', keyStart);
        if (keyEnd == std::string::npos)
            break;

        std::string key = json.substr(keyStart, keyEnd - keyStart);

        // Trouver le début de la valeur
        size_t colonPos = json.find(':', keyEnd);
        if (colonPos == std::string::npos)
            break;
        colonPos++;

        // Skip whitespace
        while (colonPos < json.length() && std::isspace(json[colonPos]))
            colonPos++;

        std::string value;

        if (json[colonPos] == '"') {
            // Valeur string
            colonPos++;
            size_t valueEnd = json.find('"', colonPos);
            if (valueEnd == std::string::npos)
                break;
            value = json.substr(colonPos, valueEnd - colonPos);
            pos = valueEnd + 1;
        } else if (json[colonPos] == '[') {
            // Valeur array
            size_t arrayEnd = json.find(']', colonPos);
            if (arrayEnd == std::string::npos)
                break;
            value = json.substr(colonPos, arrayEnd - colonPos + 1);
            pos = arrayEnd + 1;
        } else {
            // Valeur numérique ou boolean
            size_t valueEnd = json.find_first_of(",}", colonPos);
            if (valueEnd == std::string::npos)
                valueEnd = json.length();
            value = json.substr(colonPos, valueEnd - colonPos);
            // Trim
            value.erase(0, value.find_first_not_of(" \t\n\r"));
            value.erase(value.find_last_not_of(" \t\n\r") + 1);
            pos = valueEnd;
        }

        result[key] = value;
    }

    return result;
}

std::vector<int> parseJsonArray(const std::string& arrayStr)
{
    std::vector<int> result;
    if (arrayStr.empty() || arrayStr[0] != '[')
        return result;

    size_t pos = 1;
    while (pos < arrayStr.length()) {
        size_t commaPos = arrayStr.find_first_of(",]", pos);
        if (commaPos == std::string::npos)
            break;

        std::string numStr = arrayStr.substr(pos, commaPos - pos);
        // Trim
        numStr.erase(0, numStr.find_first_not_of(" \t\n\r"));
        numStr.erase(numStr.find_last_not_of(" \t\n\r") + 1);

        if (!numStr.empty()) {
            result.push_back(std::stoi(numStr));
        }

        if (arrayStr[commaPos] == ']')
            break;
        pos = commaPos + 1;
    }

    return result;
}

void QuizNetServer::handleRegister(int clientSocket, const std::string& jsonData, std::shared_ptr<Player>& player)
{
    std::cout << "[REGISTER] Tentative d'inscription" << std::endl;

    auto data = parseSimpleJson(jsonData);
    std::string pseudo = data["pseudo"];
    std::string password = data["password"];

    if (pseudo.empty() || password.empty()) {
        sendError(clientSocket, "400", "Missing pseudo or password");
        return;
    }

    if (database->playerExists(pseudo)) {
        std::stringstream response;
        response << "{\"action\":\"player/register\",\"statut\":\"409\","
                 << "\"message\":\"pseudo already exists\"}";
        sendResponse(clientSocket, response.str());
        return;
    }

    if (database->createPlayer(pseudo, password)) {
        // Récupérer l'ID du joueur nouvellement créé
        int playerId = -1;
        if (database->checkPlayerCredentials(pseudo, password, playerId)) {
            // Auto-login : créer l'objet Player
            player = std::make_shared<Player>(playerId, pseudo, clientSocket);
            
            {
                std::lock_guard<std::mutex> lock(playersMutex);
                connectedPlayers[playerId] = player;
            }
            
            std::cout << "[REGISTER] Succès + Auto-login: " << pseudo << " (ID: " << playerId << ")" << std::endl;
        }
        
        std::stringstream response;
        response << "{\"action\":\"player/register\",\"statut\":\"201\","
                 << "\"message\":\"player registered successfully\"}";
        sendResponse(clientSocket, response.str());
    } else {
        sendError(clientSocket, "500", "Registration failed");
    }
}

void QuizNetServer::handleLogin(int clientSocket, const std::string& jsonData, std::shared_ptr<Player>& player)
{
    std::cout << "[LOGIN] Tentative de connexion" << std::endl;

    auto data = parseSimpleJson(jsonData);
    std::string pseudo = data["pseudo"];
    std::string password = data["password"];

    int playerId = -1;
    if (database->checkPlayerCredentials(pseudo, password, playerId)) {
        // Créer l'objet Player
        player = std::make_shared<Player>(playerId, pseudo, clientSocket);

        {
            std::lock_guard<std::mutex> lock(playersMutex);
            connectedPlayers[playerId] = player;
        }

        std::stringstream response;
        response << "{\"action\":\"player/login\",\"statut\":\"200\","
                 << "\"message\":\"login successful\"}";
        sendResponse(clientSocket, response.str());
        std::cout << "[LOGIN] Succès: " << pseudo << " (ID: " << playerId << ")" << std::endl;
    } else {
        std::stringstream response;
        response << "{\"action\":\"player/login\",\"statut\":\"401\","
                 << "\"message\":\"invalid credentials\"}";
        sendResponse(clientSocket, response.str());
        std::cout << "[LOGIN] Échec: " << pseudo << std::endl;
    }
}

void QuizNetServer::handleGetThemes(int clientSocket)
{
    auto themes = database->getThemes();
    

    std::stringstream response;
    response << "{\"action\":\"themes/list\",\"statut\":\"200\",\"message\":\"ok\","
             << "\"nbThemes\":" << themes.size() << ",\"themes\":[";

    for (size_t i = 0; i < themes.size(); i++) {
        response << "{\"id\":" << themes[i].id << ",\"name\":\"" << themes[i].name << "\"}";
        if (i < themes.size() - 1)
            response << ",";
    }

    response << "]}";
    
    sendResponse(clientSocket, response.str());
}

void QuizNetServer::handleGetSessions(int clientSocket)
{
    std::cout << "[SESSIONS] Récupération de la liste" << std::endl;

    std::string response = generateSessionListJson();
    sendResponse(clientSocket, response);
}

void QuizNetServer::handleCreateSession(int clientSocket, const std::string& jsonData, std::shared_ptr<Player> player)
{
    std::cout << "[SESSION] Création par " << player->getPseudo() << std::endl;

    auto data = parseSimpleJson(jsonData);

    std::string name = data["name"];
    std::vector<int> themeIds = parseJsonArray(data["themeIds"]);
    std::string difficulty = data["difficulty"];
    int nbQuestions = std::stoi(data["nbQuestions"]);
    int timeLimit = std::stoi(data["timeLimit"]);
    std::string mode = data["mode"];
    int maxPlayers = std::stoi(data["maxPlayers"]);

    // Validation
    if (themeIds.empty() || nbQuestions < MIN_QUESTIONS || nbQuestions > MAX_QUESTIONS || timeLimit < MIN_TIME_LIMIT || timeLimit > MAX_TIME_LIMIT) {
        sendError(clientSocket, "400", "Invalid parameters");
        return;
    }

    // Vérifier qu'il y a assez de questions
    auto questions = database->getQuestionsByThemesAndDifficulty(themeIds, difficulty, nbQuestions);

    // Créer la session
    int sessionId = nextSessionId++;
    auto session = std::make_shared<GameSession>(
        sessionId, name, themeIds, difficulty, nbQuestions, timeLimit, mode, maxPlayers, player->getId());

    // Ajouter le créateur à la session
    session->addPlayer(player);
    player->setSessionId(sessionId);

    {
        std::lock_guard<std::mutex> lock(sessionsMutex);
        sessions[sessionId] = session;
    }

    // Réponse
    std::stringstream response;
    response << "{\"action\":\"session/create\",\"statut\":\"201\","
             << "\"message\":\"session created\","
             << "\"sessionId\":" << sessionId << ","
             << "\"isCreator\":true";

    if (mode == "battle") {
        response << ",\"lives\":" << DEFAULT_LIVES_BATTLE;
    }

    response << ",\"jokers\":{\"fifty\":1,\"skip\":1}}";

    sendResponse(clientSocket, response.str());
    std::cout << "[SESSION] Créée: ID=" << sessionId << ", Mode=" << mode << std::endl;
}

void QuizNetServer::handleJoinSession(int clientSocket, const std::string& jsonData, std::shared_ptr<Player> player)
{
    std::cout << "[SESSION] Join par " << player->getPseudo() << std::endl;

    auto data = parseSimpleJson(jsonData);
    int sessionId = std::stoi(data["sessionId"]);

    std::shared_ptr<GameSession> session;
    {
        std::lock_guard<std::mutex> lock(sessionsMutex);
        auto it = sessions.find(sessionId);
        if (it == sessions.end()) {
            sendError(clientSocket, "404", "Session not found");
            return;
        }
        session = it->second;
    }

    if (session->getPlayerCount() >= session->getMaxPlayers()) {
        std::stringstream response;
        response << "{\"action\":\"session/join\",\"statut\":\"403\","
                 << "\"message\":\"session is full\"}\n";
        sendResponse(clientSocket, response.str());
        return;
    }

    if (!session->addPlayer(player)) {
        std::stringstream response;
        response << "{\"action\":\"session/join\",\"statut\":\"403\","
                 << "\"message\":\"Game already started or cannot join\"}\n";
        sendResponse(clientSocket, response.str());
        std::cout << "[SESSION] Join refusé pour " << player->getPseudo() << std::endl;
        return;
    }

    player->setSessionId(sessionId);

    // Réponse au joueur
    auto playerNames = session->getPlayerNames();
    std::stringstream response;
    response << "{\"action\":\"session/join\",\"statut\":\"201\","
             << "\"message\":\"session joined\","
             << "\"sessionId\":" << sessionId << ","
             << "\"mode\":\"" << session->getMode() << "\","
             << "\"isCreator\":false,"
             << "\"players\":[";

    for (size_t i = 0; i < playerNames.size(); i++) {
        response << "\"" << playerNames[i] << "\"";
        if (i < playerNames.size() - 1)
            response << ",";
    }
    response << "]";

    if (session->getMode() == "battle") {
        response << ",\"lives\":" << DEFAULT_LIVES_BATTLE;
    }

    response << ",\"jokers\":{\"fifty\":1,\"skip\":1}}";
    sendResponse(clientSocket, response.str());

    // Notifier les autres joueurs
    std::stringstream broadcast;
    broadcast << "POST session/player/joined\n"
              << "{\"pseudo\":\"" << player->getPseudo() << "\","
              << "\"nbPlayers\":" << session->getPlayerCount() << "}\n"; 

    for (const auto& name : playerNames) {
        if (name != player->getPseudo()) {
            // Trouver le joueur et lui envoyer
            std::lock_guard<std::mutex> lock(playersMutex);
            for (const auto& pair : connectedPlayers) {
                if (pair.second->getPseudo() == name) {
                    pair.second->sendMessage(broadcast.str());
                    break;
                }
            }
        }
    }

}

void QuizNetServer::handleStartSession(int clientSocket, const std::string& jsonData, std::shared_ptr<Player> player)
{
    auto data = parseSimpleJson(jsonData);
    int sessionId = player->getSessionId();

    if (sessionId < 0) {
        sendError(clientSocket, "400", "Not in a session");
        return;
    }

    std::shared_ptr<GameSession> session;
    {
        std::lock_guard<std::mutex> lock(sessionsMutex);
        auto it = sessions.find(sessionId);
        if (it == sessions.end()) {
            sendError(clientSocket, "404", "Session not found");
            return;
        }
        session = it->second;
    }

    if (!session->isCreator(player->getId())) {
        sendError(clientSocket, "403", "Only creator can start");
        return;
    }

    if (!session->canStart()) {
        sendError(clientSocket, "400", "Not enough players");
        return;
    }

    std::cout << "[SESSION] Démarrage de la session " << sessionId << std::endl;

    // Réponse au créateur
    std::stringstream response;
    response << "{\"action\":\"session/start\",\"statut\":\"200\","
             << "\"message\":\"session starting\"}";
    sendResponse(clientSocket, response.str());

    // Démarrer la session (dans un thread séparé)
    session->start(database.get());
}

void QuizNetServer::handleSubmitAnswer(int clientSocket, const std::string& jsonData, std::shared_ptr<Player> player)
{
    auto data = parseSimpleJson(jsonData);

    int sessionId = std::stoi(data["sessionId"]);
    int questionId = std::stoi(data["questionId"]);

    std::shared_ptr<GameSession> session;
    {
        std::lock_guard<std::mutex> lock(sessionsMutex);
        auto it = sessions.find(sessionId);
        if (it == sessions.end()) {
            sendError(clientSocket, "404", "Session not found");
            return;
        }
        session = it->second;
    }

    // Parser la réponse
    int answerIndex = -1;
    std::string textAnswer;

    if (data.find("answer") != data.end()) {
        answerIndex = std::stoi(data["answer"]);
    }
    if (data.find("textAnswer") != data.end()) {
        textAnswer = data["textAnswer"];
    }

    double responseTime = 0;
    if (data.find("responseTime") != data.end()) {
        responseTime = std::stod(data["responseTime"]);
    }

    std::cout << "[SESSION] " << player->getPseudo() << " répond à la questionId " 
              << questionId << std::endl;

    // Enregistrer la réponse
    session->processAnswer(player->getId(), answerIndex, textAnswer, responseTime);

    // Accusé de réception
    std::stringstream response;
    response << "{\"action\":\"question/answer\",\"statut\":\"200\","
             << "\"message\":\"answer received\"}\n";  
    sendResponse(clientSocket, response.str());
}

void QuizNetServer::handleJokerUse(int clientSocket, const std::string& jsonData, std::shared_ptr<Player> player)
{
    auto data = parseSimpleJson(jsonData);

    int sessionId = std::stoi(data["sessionId"]);
    std::string jokerType = data["jokerType"];

    std::shared_ptr<GameSession> session;
    {
        std::lock_guard<std::mutex> lock(sessionsMutex);
        auto it = sessions.find(sessionId);
        if (it == sessions.end()) {
            sendError(clientSocket, "404", "Session not found");
            return;
        }
        session = it->second;
    }

    std::vector<std::string> remainingAnswers;
    session->processJoker(player->getId(), jokerType, remainingAnswers);

    // Vérifier si le joker était disponible
    if (jokerType == "fifty" && remainingAnswers.empty()) {
        sendError(clientSocket, "400", "Joker not available or already used");
        return;
    }

    // Réponse
    std::stringstream response;
    response << "{\"action\":\"joker/use\",\"statut\":\"200\","
             << "\"message\":\"joker activated\"";

    if (jokerType == "fifty") {
        response << ",\"remainingAnswers\":[";
        for (size_t i = 0; i < remainingAnswers.size(); i++) {
            response << "{\"index\":" << i << ",\"text\":\"" << remainingAnswers[i] << "\"}";
            if (i < remainingAnswers.size() - 1)
                response << ",";
        }
        response << "]";
    }

    response << ",\"jokers\":{\"fifty\":0,\"skip\":1}}";
    sendResponse(clientSocket, response.str());
}

void QuizNetServer::sendResponse(int clientSocket, const std::string& response)
{
    send(clientSocket, response.c_str(), response.length(), 0);
}

void QuizNetServer::sendError(int clientSocket, const std::string& statusCode, const std::string& message)
{
    std::stringstream response;
    response << "{\"statut\":\"" << statusCode << "\",\"message\":\"" << message << "\"}";
    sendResponse(clientSocket, response.str());
}

std::string QuizNetServer::generateSessionListJson()
{
    std::lock_guard<std::mutex> lock(sessionsMutex);

    std::stringstream ss;
    ss << "{\"action\":\"sessions/list\",\"statut\":\"200\",\"message\":\"ok\","
       << "\"nbSessions\":";

    // Compter les sessions en attente
    int waitingCount = 0;
    for (const auto& pair : sessions) {
        if (pair.second->getStatus() == SessionStatus::WAITING) {
            waitingCount++;
        }
    }

    ss << waitingCount << ",\"sessions\":[";

    bool first = true;
    for (const auto& pair : sessions) {
        auto session = pair.second;
        if (session->getStatus() != SessionStatus::WAITING)
            continue;

        if (!first)
            ss << ",";
        first = false;

        ss << "{\"id\":" << session->getId() << ","
           << "\"name\":\"" << session->getName() << "\","
           << "\"themeIds\":[";

        auto themeIds = session->getThemeIds();
        for (size_t i = 0; i < themeIds.size(); i++) {
            ss << themeIds[i];
            if (i < themeIds.size() - 1)
                ss << ",";
        }

        ss << "],\"themeNames\":[\"Mixed\"],"
           << "\"difficulty\":\"" << session->getDifficulty() << "\","
           << "\"nbQuestions\":" << session->getNbQuestions() << ","
           << "\"timeLimit\":" << session->getTimeLimit() << ","
           << "\"mode\":\"" << session->getMode() << "\","
           << "\"nbPlayers\":" << session->getPlayerCount() << ","
           << "\"maxPlayers\":" << session->getMaxPlayers() << ","
           << "\"status\":\"waiting\"}";
    }

    ss << "]}";
    return ss.str();
}

void QuizNetServer::removePlayerFromSession(std::shared_ptr<Player> player)
{
    int sessionId = player->getSessionId();
    if (sessionId < 0)
        return;

    std::shared_ptr<GameSession> session;
    {
        std::lock_guard<std::mutex> lock(sessionsMutex);
        auto it = sessions.find(sessionId);
        if (it != sessions.end()) {
            session = it->second;
        }
    }

    if (session) {
        session->removePlayer(player->getId());

        // Notifier les autres joueurs
        std::stringstream broadcast;
        broadcast << "POST session/player/left\n"
                  << "{\"pseudo\":\"" << player->getPseudo() << "\","
                  << "\"reason\":\"disconnected\","
                  << "\"nbPlayers\":" << session->getPlayerCount() << "}\n";

        auto playerNames = session->getPlayerNames();
        std::lock_guard<std::mutex> lock(playersMutex);
        for (const auto& pair : connectedPlayers) {
            if (pair.second->getSessionId() == sessionId && pair.second->getId() != player->getId()) {
                pair.second->sendMessage(broadcast.str());
            }
        }
    }
}