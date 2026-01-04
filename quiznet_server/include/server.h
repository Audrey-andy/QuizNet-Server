#ifndef SERVER_H
#define SERVER_H

#include "database.h"
#include "player.h"
#include "session.h"
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// classe principale du serveur QuizNet
class QuizNetServer {
public:
    QuizNetServer(const std::string& name, int tcpPort, int udpPort);
    ~QuizNetServer();

    bool initialize();
    void start();
    void stop();
    bool isRunning() const { return running; }

private:
    // configuration
    std::string serverName;
    int tcpPort;
    int udpPort;

    // sockets
    int tcpSocket;
    int udpSocket;

    // etat
    std::atomic<bool> running;

    // threads
    std::thread udpThread;
    std::thread tcpAcceptThread;
    std::vector<std::thread> clientThreads;

    // Base de données
    std::unique_ptr<Database> database;

    // sessions et joueurs
    std::map<int, std::shared_ptr<GameSession>> sessions;
    std::map<int, std::shared_ptr<Player>> connectedPlayers;
    std::mutex sessionsMutex;
    std::mutex playersMutex;
    int nextSessionId;
    int nextPlayerId;

    // méthodes d'initialisation
    bool initTcpSocket();
    bool initUdpSocket();
    bool initDatabase();

    // threads de service
    void udpDiscoveryThread();
    void tcpAcceptLoop();
    void handleClient(int clientSocket);

    // gestion des messages
    void processClientMessage(int clientSocket, const std::string& command, const std::string& jsonData, std::shared_ptr<Player>& player);


    // Handlers de requêtes
    void handleRegister(int clientSocket, const std::string& jsonData, std::shared_ptr<Player>& player);

    // handlers de requêtes
    void handleRegister(int clientSocket, const std::string& jsonData);
    void handleLogin(int clientSocket, const std::string& jsonData, std::shared_ptr<Player>& player);
    void handleGetThemes(int clientSocket);
    void handleGetSessions(int clientSocket);
    void handleCreateSession(int clientSocket, const std::string& jsonData, std::shared_ptr<Player> player);
    void handleJoinSession(int clientSocket, const std::string& jsonData, std::shared_ptr<Player> player);
    void handleStartSession(int clientSocket, const std::string& jsonData, std::shared_ptr<Player> player);
    void handleSubmitAnswer(int clientSocket, const std::string& jsonData, std::shared_ptr<Player> player);
    void handleJokerUse(int clientSocket, const std::string& jsonData, std::shared_ptr<Player> player);

    // helpers
    void sendResponse(int clientSocket, const std::string& response);
    void sendError(int clientSocket, const std::string& statusCode, const std::string& message);
    std::string generateSessionListJson();

    // nettoyage
    void cleanupDisconnectedClients();
    void removePlayerFromSession(std::shared_ptr<Player> player);
};

#endif // SERVER_H