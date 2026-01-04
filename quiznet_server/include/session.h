#ifndef SESSION_H
#define SESSION_H

#include "database.h"
#include <atomic>
#include <chrono>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class Player;

enum class SessionStatus {
    WAITING,
    PLAYING,
    FINISHED
};

struct PlayerAnswer {
    int playerId;
    std::string pseudo;
    int answerIndex; // -1 = pas de réponse, -2 = skip
    std::string textAnswer;
    bool correct;
    int points;
    int totalScore;
    int lives;
    double responseTime;
    bool eliminated;
    std::chrono::steady_clock::time_point submitTime;
};

struct PlayerStats {
    int playerId;
    std::string pseudo;
    int score;
    int correctAnswers;
    int lives;
    bool eliminated;
    int eliminatedAt; // Question number
};

class GameSession {
public:
    GameSession(int id, const std::string& name, const std::vector<int>& themeIds,
        const std::string& difficulty, int nbQuestions, int timeLimit,
        const std::string& mode, int maxPlayers, int creatorId);

    ~GameSession();

    // Getters
    int getId() const { return sessionId; }
    std::string getName() const { return sessionName; }
    std::string getMode() const { return mode; }
    SessionStatus getStatus() const { return status; }
    int getPlayerCount() const;
    int getMaxPlayers() const { return maxPlayers; }
    std::vector<int> getThemeIds() const { return themeIds; }
    std::string getDifficulty() const { return difficulty; }
    int getNbQuestions() const { return nbQuestions; }
    int getTimeLimit() const { return timeLimit; }

    // Gestion des joueurs
    bool addPlayer(std::shared_ptr<Player> player);
    bool removePlayer(int playerId);
    bool hasPlayer(int playerId) const;
    std::vector<std::string> getPlayerNames() const;
    std::shared_ptr<Player> getPlayer(int playerId);
    void setCreator(int playerId);
    bool isCreator(int playerId) const { return playerId == creatorId; }

    // Gestion de la partie
    bool canStart() const;
    void start(Database* db);
    void processAnswer(int playerId, int answerIndex, const std::string& textAnswer, double responseTime);
    void processJoker(int playerId, const std::string& jokerType, std::vector<std::string>& remainingAnswers);

    // État de la partie
    bool isGameRunning() const { return gameThread.joinable(); }
    int getCurrentQuestionNum() const { return currentQuestionNum; }

private:
    // Configuration
    int sessionId;
    std::string sessionName;
    std::vector<int> themeIds;
    std::string difficulty;
    int nbQuestions;
    int timeLimit;
    std::string mode; // "solo" ou "battle"
    int maxPlayers;
    int creatorId;

    // État
    SessionStatus status;
    std::map<int, std::shared_ptr<Player>> players;
    mutable std::mutex playersMutex;

    // Partie en cours
    std::vector<Question> questions;
    int currentQuestionNum;
    std::map<int, PlayerAnswer> currentAnswers;
    std::map<int, PlayerStats> playerStats;
    std::mutex answersMutex;
    std::thread gameThread;
    std::atomic<bool> questionAnswered;

    // Jokers
    std::map<int, std::map<std::string, int>> playerJokers; // playerId -> {jokerType -> count}

    // Méthodes de jeu
    void gameLoop(Database* db);
    void sendQuestionToPlayers(const Question& question);
    void waitForAnswers();
    void sendResultsToPlayers(const Question& question);
    void sendFinalResults();
    void broadcastToPlayers(const std::string& message);
    void calculateScores(const Question& question);
    void handleEliminationsInBattle();

    // Helpers
    std::string generateQuestionJson(const Question& question, int questionNum) const;
    std::string generateResultsJson(const Question& question) const;
    std::string generateFinalResultsJson() const;
};

#endif // SESSION_H