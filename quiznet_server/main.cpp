#include "./include/config.h"
#include "./include/server.h"
#include <csignal>
#include <cstring>
#include <iostream>
#include <thread>

// variable globale pour le serveur utilisée dans le gestionnaire de signaux
QuizNetServer* g_server = nullptr;

/*
 * gestionnaire de signal pour arrêt propre du serveur
 * @param signal : numéro du signal reçu
 * @return void
 */
void signalHandler(int signal)
{
    std::cout << "\n[SIGNAL] Arrêt du serveur..." << std::endl;
    if (g_server) {
        g_server->stop();
    }
    exit(0);
}

/*
 * point d'entrée principal du serveur
 * @param argc : nombre d'arguments
 * @param argv : tableau des arguments
 * @return code de sortie
 */
int main(int argc, char* argv[])
{
    std::cout << "============================================" << std::endl;
    std::cout << "       QUIZNET SERVER " << std::endl;
    std::cout << "============================================" << std::endl;

    // configuration du signal handler
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    // paramètres par défaut
    std::string serverName = DEFAULT_SERVER_NAME;
    int tcpPort = DEFAULT_TCP_PORT;
    int udpPort = DEFAULT_UDP_PORT;

    // parsing des arguments
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--name" && i + 1 < argc) {
            serverName = argv[++i];
        } else if (arg == "--tcp-port" && i + 1 < argc) {
            tcpPort = std::atoi(argv[++i]);
        } else if (arg == "--udp-port" && i + 1 < argc) {
            udpPort = std::atoi(argv[++i]);
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "\nUsage: " << argv[0] << " [options]" << std::endl;
            std::cout << "Options:" << std::endl;
            std::cout << "  --name <name>       Nom du serveur (défaut: " << DEFAULT_SERVER_NAME << ")" << std::endl;
            std::cout << "  --tcp-port <port>   Port TCP (défaut: " << DEFAULT_TCP_PORT << ")" << std::endl;
            std::cout << "  --udp-port <port>   Port UDP (défaut: " << DEFAULT_UDP_PORT << ")" << std::endl;
            std::cout << "  --help, -h          Affiche cette aide" << std::endl;
            return 0;
        }
    }

    // créer et initialiser le serveur
    try {
        g_server = new QuizNetServer(serverName, tcpPort, udpPort);

        std::cout << "\n[CONFIG]" << std::endl;
        std::cout << "  Nom: " << serverName << std::endl;
        std::cout << "  Port TCP: " << tcpPort << std::endl;
        std::cout << "  Port UDP: " << udpPort << std::endl;

        if (!g_server->initialize()) {
            std::cerr << "[ERREUR] Échec de l'initialisation du serveur" << std::endl;
            delete g_server;
            return 1;
        }

        std::cout << "\n[DÉMARRAGE] Serveur prêt !" << std::endl;
        std::cout << "============================================\n"
                  << std::endl;

        // démarrer le serveur
        g_server->start();

        // boucle principale
        while (g_server->isRunning()) {
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

    } catch (const std::exception& e) {
        std::cerr << "[ERREUR FATALE] " << e.what() << std::endl;
        if (g_server)
            delete g_server;
        return 1;
    }

    // nettoyage
    if (g_server) {
        g_server->stop();
        delete g_server;
    }

    std::cout << "\n[ARRÊT] Serveur arrêté proprement" << std::endl;
    return 0;
}