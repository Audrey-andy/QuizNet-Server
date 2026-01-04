#!/bin/bash

# Script de build et lancement

set -e  # arrêter en cas d'erreur

# couleurs pour l'affichage
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# fonction d'affichage de l'en-tête
print_header() {
    echo -e "${BLUE}========================================${NC}"
    echo -e "${BLUE}$1${NC}"
    echo -e "${BLUE}========================================${NC}"
}

print_success() {
    echo -e "${GREEN}✓ $1${NC}"
}

print_error() {
    echo -e "${RED}✗ $1${NC}"
}

print_warning() {
    echo -e "${YELLOW}⚠ $1${NC}"
}

# vérifier les dépendances (dépendances requises : g++, sqlite3, OpenSSL)
check_dependencies() {
    print_header "Vérification des dépendances"
    
    local missing_deps=0
    
    # vérifier g++
    if command -v g++ &> /dev/null; then
        print_success "g++ installé ($(g++ --version | head -n1))"
    else
        print_error "g++ non installé"
        missing_deps=1
    fi
    
    # Vérifier sqlite3
    if ldconfig -p | grep -q libsqlite3; then
        print_success "SQLite3 installé"
    else
        print_error "SQLite3 non installé"
        missing_deps=1
    fi
    
    # Vérifier OpenSSL
    if ldconfig -p | grep -q libcrypto; then
        print_success "OpenSSL installé"
    else
        print_error "OpenSSL non installé"
        missing_deps=1
    fi
    
    if [ $missing_deps -eq 1 ]; then
        echo ""
        print_warning "Dépendances manquantes détectées !"
        echo -e "Pour installer sur Ubuntu/Debian:"
        echo -e "  ${YELLOW}sudo apt-get install build-essential libsqlite3-dev libssl-dev${NC}"
        echo ""
        echo -e "Pour installer sur Fedora/RHEL:"
        echo -e "  ${YELLOW}sudo dnf install gcc-c++ sqlite-devel openssl-devel${NC}"
        echo ""
        read -p "Voulez-vous tenter l'installation automatique (Ubuntu/Debian) ? (o/N) " -n 1 -r
        echo
        if [[ $REPLY =~ ^[Oo]$ ]]; then
            sudo apt-get update
            sudo apt-get install -y build-essential libsqlite3-dev libssl-dev
        else
            exit 1
        fi
    fi
    
    echo ""
}

# nettoyer les fichiers de compilation
clean() {
    print_header "Nettoyage"
    
    if [ -f "quiznet_server" ]; then
        rm -f quiznet_server
        print_success "Exécutable supprimé"
    fi
    
    rm -f *.o
    print_success "Fichiers objets supprimés"
    
    echo ""
}

# nettoyer complètement (inclus la DB)
distclean() {
    clean
    
    if [ -f "quiznet.db" ]; then
        rm -f quiznet.db
        print_success "Base de données supprimée"
    fi
    
    echo ""
}

# compiler le serveur
compile() {
    print_header "Compilation du serveur"
    
    # vérifier que tous les fichiers sources existent
    local sources=("main.cpp" "server.cpp" "database.cpp" "session.cpp" "player.cpp")
    local missing=0
    
    for src in "${sources[@]}"; do
        if [ ! -f "$src" ]; then
            print_error "Fichier manquant: $src"
            missing=1
        fi
    done
    
    if [ $missing -eq 1 ]; then
        print_error "Fichiers sources manquants !"
        exit 1
    fi
    
    # utiliser le Makefile s'il existe
    if [ -f "Makefile" ]; then
        print_success "Utilisation du Makefile..."
        make
    else
        # compilation manuelle
        print_success "Compilation manuelle..."
        g++ -std=c++17 -Wall -Wextra -pthread -g \
            main.cpp server.cpp database.cpp session.cpp player.cpp \
            -o quiznet_server \
            -lsqlite3 -lcrypto -lpthread
    fi
    
    if [ -f "quiznet_server" ]; then
        print_success "Compilation réussie !"
        chmod +x quiznet_server
    else
        print_error "Échec de la compilation"
        exit 1
    fi
    
    echo ""
}

# lancer le serveur
run() {
    if [ ! -f "quiznet_server" ]; then
        print_warning "Serveur non compilé, compilation en cours..."
        compile
    fi
    
    print_header "Lancement du serveur"
    
    # arguments par défaut
    local server_name="QuizNet Server"
    local tcp_port=8888
    local udp_port=5555
    
    # parser les arguments
    while [[ $# -gt 0 ]]; do
        case $1 in
            --name)
                server_name="$2"
                shift 2
                ;;
            --tcp-port)
                tcp_port="$2"
                shift 2
                ;;
            --udp-port)
                udp_port="$2"
                shift 2
                ;;
            *)
                shift
                ;;
        esac
    done
    
    print_success "Nom: $server_name"
    print_success "Port TCP: $tcp_port"
    print_success "Port UDP: $udp_port"
    echo ""
    
    ./quiznet_server --name "$server_name" --tcp-port $tcp_port --udp-port $udp_port
}

# tester la compilation
test_compile() {
    print_header "Test de compilation"
    
    clean
    compile
    
    if [ -f "quiznet_server" ]; then
        print_success "Test réussi !"
        ./quiznet_server --help
    else
        print_error "Test échoué"
        exit 1
    fi
    
    echo ""
}

# afficher l'aide
show_help() {
    echo "QuizNet Server - Script de build et lancement"
    echo ""
    echo "Usage: $0 [commande] [options]"
    echo ""
    echo "Commandes:"
    echo "  check       Vérifier les dépendances"
    echo "  clean       Nettoyer les fichiers de compilation"
    echo "  distclean   Nettoyer complètement (inclus la DB)"
    echo "  compile     Compiler le serveur"
    echo "  run         Compiler et lancer le serveur"
    echo "  test        Tester la compilation"
    echo "  help        Afficher cette aide"
    echo ""
    echo "Options pour 'run':"
    echo "  --name <nom>        Nom du serveur (défaut: QuizNet Server)"
    echo "  --tcp-port <port>   Port TCP (défaut: 8888)"
    echo "  --udp-port <port>   Port UDP (défaut: 5555)"
    echo ""
    echo "Exemples:"
    echo "  $0 check                  # Vérifier les dépendances"
    echo "  $0 compile                # Compiler le serveur"
    echo "  $0 run                    # Lancer avec paramètres par défaut"
    echo "  $0 run --name \"Mon Serveur\" --tcp-port 9000"
    echo ""
}

# script principal
main() {
    # vérifier qu'on est dans le bon répertoire
    if [ ! -f "./include/config.h" ]; then
        print_error "Erreur: ce script doit être exécuté depuis le répertoire du serveur"
        exit 1
    fi
    
    case "${1:-help}" in
        check)
            check_dependencies
            ;;
        clean)
            clean
            ;;
        distclean)
            distclean
            ;;
        compile)
            check_dependencies
            compile
            ;;
        run)
            shift
            check_dependencies
            run "$@"
            ;;
        test)
            check_dependencies
            test_compile
            ;;
        help|--help|-h)
            show_help
            ;;
        *)
            print_error "Commande inconnue: $1"
            echo ""
            show_help
            exit 1
            ;;
    esac
}

# lancer le script
main "$@"