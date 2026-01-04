#ifndef PLAYER_H
#define PLAYER_H

#include <atomic>
#include <mutex>
#include <string>

class Player {
public:
    Player(int id, const std::string& pseudo, int socket);

    // Getters
    int getId() const { return playerId; }
    std::string getPseudo() const { return pseudo; }
    int getSocket() const { return clientSocket; }
    int getSessionId() const { return currentSessionId; }

    /*
     * définit l'identifiant de la session actuelle
     * @param sessionId : identifiant de la session
     * @return void
     */
    void setSessionId(int sessionId) { currentSessionId = sessionId; }
    void setSocket(int socket) { clientSocket = socket; }

    /*
     * etat de connexion
     * @return true si le joueur est connecté, false sinon
     */
    bool isConnected() const { return connected; }
    void disconnect() { connected = false; }

    // envoie un message au joueur via son socket
    bool sendMessage(const std::string& message);

private:
    int playerId;
    std::string pseudo;
    int clientSocket;
    int currentSessionId;
    std::atomic<bool> connected;
    std::mutex sendMutex;
};

#endif // PLAYER_H