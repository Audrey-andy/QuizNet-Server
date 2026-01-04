#ifndef CONFIG_H
#define CONFIG_H

#include <string>

// Configuration réseau
constexpr int DEFAULT_TCP_PORT = 8888;
constexpr int DEFAULT_UDP_PORT = 5555;
constexpr const char* DEFAULT_SERVER_NAME = "QuizNet Server";
constexpr const char* UDP_DISCOVERY_MESSAGE = "looking for quiznet servers";

// Configuration base de données
constexpr const char* DB_PATH = "quiznet.db";

// Configuration sessions
constexpr int MAX_PLAYERS_PER_SESSION = 100;
constexpr int MIN_PLAYERS_TO_START = 2;
constexpr int DEFAULT_LIVES_BATTLE = 4;

// Configuration questions
constexpr int MIN_QUESTIONS = 10;
constexpr int MAX_QUESTIONS = 50;
constexpr int MIN_TIME_LIMIT = 10;
constexpr int MAX_TIME_LIMIT = 60;

// Points par difficulté
constexpr int POINTS_FACILE = 5;
constexpr int POINTS_MOYEN = 10;
constexpr int POINTS_DIFFICILE = 15;

// Bonus de rapidité
constexpr int BONUS_FACILE = 1;
constexpr int BONUS_MOYEN = 3;
constexpr int BONUS_DIFFICILE = 6;

// Timeouts
constexpr int SOCKET_TIMEOUT_SECONDS = 300; // 5 minutes
constexpr int QUESTION_PAUSE_SECONDS = 5;
constexpr int COUNTDOWN_SECONDS = 3;

// Buffer sizes
constexpr int BUFFER_SIZE = 8192;
constexpr int MAX_MESSAGE_SIZE = 16384;

#endif // CONFIG_H