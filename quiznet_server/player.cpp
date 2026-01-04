#include "./include/player.h"
#include <iostream>
#include <sys/socket.h>
#include <unistd.h>

/*
 * constructeur de la classe Player
 * @param id : identifiant unique du joueur
 * @param pseudo : pseudo du joueur
 * @param socket : socket de communication avec le joueur
 */
Player::Player(int id, const std::string& pseudo, int socket)
    : playerId(id)
    , pseudo(pseudo)
    , clientSocket(socket)
    , currentSessionId(-1)
    , connected(true)
{
}

/*
 * envoie un message au joueur via son socket
 * @param message : message à envoyer
 * @return true si le message a été envoyé avec succès, false sinon
 */
bool Player::sendMessage(const std::string& message)
{
    if (!connected || clientSocket < 0) {
        return false;
    }

    std::lock_guard<std::mutex> lock(sendMutex);

    try {
        ssize_t sent = send(clientSocket, message.c_str(), message.length(), 0);
        if (sent < 0) {
            std::cerr << "[PLAYER " << pseudo << "] Erreur d'envoi" << std::endl;
            connected = false;
            return false;
        }
        return true;
    } catch (const std::exception& e) {
        std::cerr << "[PLAYER " << pseudo << "] Exception lors de l'envoi: " << e.what() << std::endl;
        connected = false;
        return false;
    }
}