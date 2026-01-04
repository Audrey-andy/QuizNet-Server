# Makefile pour QuizNet Server

CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread -g
LDFLAGS = -lsqlite3 -lcrypto -lpthread

# Fichiers sources
SOURCES = main.cpp server.cpp database.cpp session.cpp player.cpp
OBJECTS = $(SOURCES:.cpp=.o)
EXECUTABLE = quiznet_server

# Cible par défaut
all: $(EXECUTABLE)

# Compilation de l'exécutable
$(EXECUTABLE): $(OBJECTS)
	@echo "Linking $(EXECUTABLE)..."
	$(CXX) $(OBJECTS) -o $(EXECUTABLE) $(LDFLAGS)
	@echo "Build successful!"

# Compilation des fichiers objets
%.o: %.cpp
	@echo "Compiling $<..."
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Nettoyage
clean:
	@echo "Cleaning..."
	rm -f $(OBJECTS) $(EXECUTABLE) quiznet.db
	@echo "Clean complete!"

# Nettoyage complet (inclus la base de données)
distclean: clean
	rm -f *.db

# Recompilation complète
rebuild: clean all

# Installation des dépendances (Ubuntu/Debian)
install-deps:
	@echo "Installing dependencies..."
	sudo apt-get update
	sudo apt-get install -y build-essential libsqlite3-dev libssl-dev

# Lancer le serveur
run: $(EXECUTABLE)
	./$(EXECUTABLE)

# Aide
help:
	@echo "Makefile pour QuizNet Server"
	@echo ""
	@echo "Cibles disponibles:"
	@echo "  all          - Compiler le serveur (défaut)"
	@echo "  clean        - Supprimer les fichiers de compilation"
	@echo "  distclean    - Supprimer tous les fichiers générés"
	@echo "  rebuild      - Recompiler complètement"
	@echo "  install-deps - Installer les dépendances (Ubuntu/Debian)"
	@echo "  run          - Compiler et lancer le serveur"
	@echo "  help         - Afficher cette aide"
	@echo ""
	@echo "Options de lancement:"
	@echo "  ./quiznet_server --name <nom> --tcp-port <port> --udp-port <port>"

.PHONY: all clean distclean rebuild install-deps run help