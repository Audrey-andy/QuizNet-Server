# QuizNet - Rapport de Projet
## Application Client-Serveur de Quiz Multi-joueurs

**Projet** : Réseaux - Master 1 Informatique  
**Étudiantes** : Adjada Obine, Manal El Moundif  
**Enseignants** : Cyrille d'Halluin, Arthur Marzinkowski  
**Université** : Université d'Artois - Faculté des Sciences Jean Perrin  
**Date** : Décembre 2025

---

## Table des matières

1. [Introduction](#1-introduction)
2. [Architecture du projet](#2-architecture-du-projet)
3. [Fonctionnalités implémentées](#3-fonctionnalités-implémentées)
4. [Choix techniques](#4-choix-techniques)
5. [Protocole de communication](#5-protocole-de-communication)
6. [Gestion du multi-threading et de la synchronisation](#7-gestion-du-multi-threading-et-de-la-synchronisation)
7. [Robustesse et gestion des erreurs](#8-robustesse-et-gestion-des-erreurs)
8. [Tests et validation](#11-tests-et-validation)
9. [Guide d'utilisation](#9-Guide-d'utilisation)


---

## 1. Introduction

### 1.1 Présentation du projet

QuizNet est une application client-serveur permettant à plusieurs joueurs de participer simultanément à des sessions de quiz en temps réel. Le projet implémente un système de jeu complet avec deux modes de jeu distincts (Solo et Battle), un système de questions variées (QCM, Vrai/Faux, Texte libre), et une gestion avancée de la synchronisation entre joueurs.

### 1.2 Objectifs

Les objectifs principaux du projet sont :
- Développer un **serveur robuste en C++** capable de gérer plusieurs sessions simultanées
- Créer un **client Python** avec une interface en mode texte intuitive
- Implémenter un **protocole de communication fiable** entre client et serveur
- Assurer une **synchronisation parfaite** entre tous les joueurs d'une session
- Gérer correctement les **cas limites** (déconnexions, erreurs, triche)

### 1.3 Contraintes respectées

- ✅ Serveur écrit en **C++**
- ✅ Client écrit en **Python**
- ✅ Architecture **client-serveur** avec protocole TCP/UDP
- ✅ Interface en **mode texte** (pas d'interface graphique)
- ✅ Versionnement sous **Git**

---

## 2. Architecture du projet

### 2.1 Vue d'ensemble

```
┌─────────────────┐         UDP Broadcast         ┌─────────────────┐
│                 │ ←──────────────────────────→  │                 │
│  Client Python  │                               |  Serveur C++    │
│                 │ ←────────── TCP ───────────→  │                 │
└─────────────────┘                               └─────────────────┘
        │                                                  │
        │                                                  │
   [Interface]                                      [Base de données]
    Mode texte                                         SQLite3
```

### 2.2 Structure des fichiers

#### Côté Serveur (C++)

```
quiznet_server/
├── include/
│   ├── config.h          # Constantes et configuration
│   ├── database.h        # Interface base de données
│   ├── player.h          # Classe Player
│   ├── server.h          # Classe QuizNetServer
│   └── session.h         # Classe GameSession
├── database.cpp          # Implémentation DB (SQLite3)
├── main.cpp              # Point d'entrée serveur
├── player.cpp            # Gestion des joueurs
├── server.cpp            # Logique serveur principale
├── session.cpp           # Gestion des sessions de jeu
├── makefile              # Compilation
├── build.sh              # Script de compilation et lancement
└── QuizNet.db            # Base de données SQLite
```

#### Côté Client (Python)

```
quiznet_client/
├── client.py             # Classe QuizNetClient principale
├── config.py             # Configuration client
├── game.py               # Boucle de jeu (GameManager)
├── main.py               # Point d'entrée client
├── network.py            # Gestion réseau (NetworkManager)
├── session.py            # Gestion sessions (SessionManager)
└── utils.py              # Fonctions utilitaires
```

### 2.3 Architecture technique

#### Serveur (C++)

Le serveur adopte une **architecture multi-threadée** :

```
Thread Principal
    │
    ├─→ Thread UDP (Discovery)
    │   └─ Écoute broadcasts clients sur port 5555
    │
    ├─→ Thread TCP Acceptation
    │   └─ Accepte nouvelles connexions clients
    │
    └─→ Threads Clients (un par client connecté)
        └─ Thread Session (un par session active)
            └─ Gère la boucle de jeu
```

**Classes principales** :
- `QuizNetServer` : Gestion globale du serveur, threads UDP/TCP
- `Player` : Représente un joueur connecté (socket, pseudo, session)
- `GameSession` : Gère une session de quiz (questions, scores, synchronisation)
- `Database` : Interface avec SQLite (questions, joueurs, thèmes)

#### Client (Python)

Le client adopte une **architecture modulaire** :

```
main.py
    │
    └─→ QuizNetClient
        ├─→ NetworkManager      # UDP discovery, TCP communication
        ├─→ SessionManager      # Création/rejoindre sessions
        └─→ GameManager         # Boucle de jeu, affichage questions
```

---

## 3. Fonctionnalités implémentées

### 3.1 Fonctionnalités obligatoires

| Fonctionnalité | Statut | Description |
|----------------|--------|-------------|
| **Découverte serveurs (UDP)** | ✅ | Broadcast UDP sur port 5555, sélection serveur |
| **Authentification** | ✅ | Inscription et connexion avec pseudo/mot de passe |
| **Stockage sécurisé** | ✅ | Mots de passe hachés (SHA-256) |
| **Gestion des thèmes** | ✅ | 4 thèmes : Culture Générale, Informatique, Histoire, Sciences |
| **Types de questions** | ✅ | QCM (4 choix), Vrai/Faux, Texte libre |
| **Création de session** | ✅ | Configuration complète (thèmes, difficulté, nb questions, temps) |
| **Rejoindre session** | ✅ | Liste des sessions disponibles, rejoindre une session |
| **Mode Solo** | ✅ | Jeu basé sur le score, classement final |
| **Mode Battle** | ✅ | 4 vies, élimination, dernier survivant gagne |
| **Système de scoring** | ✅ | Points de base + bonus de rapidité |
| **Jokers** | ✅ | 50/50 (QCM) et Skip (passer question) |
| **Synchronisation** | ✅ | Tous les joueurs reçoivent les mêmes questions simultanément |
| **Classement temps réel** | ✅ | Affichage après chaque question |
| **Gestion déconnexions** | ✅ | Notification aux autres joueurs, transfert de créateur |
| **Multi-threading** | ✅ | Plusieurs sessions simultanées, plusieurs clients |
| **Base de données** | ✅ | SQLite3 avec 200+ questions |

### 3.2 Fonctionnalités bonus implémentées

| Fonctionnalité bonus | Statut | Description |
|---------------------|--------|-------------|
| **Classement global** | ✅ | Top joueurs par nombre de victoires/scores |
| **Statistiques joueur** | ✅ | Historique des parties, taux de réussite, progression |

### 3.3 Base de questions

Notre base de données contient **plus de 200 questions** réparties comme suit :

| Thème | Facile | Moyen | Difficile | Total |
|-------|--------|-------|-----------|-------|
| **Culture Générale** | 20 | 20 | 10 | 50 |
| **Informatique** | 20 | 20 | 10 | 50 |
| **Histoire** | 20 | 20 | 10 | 50 |
| **Sciences** | 20 | 20 | 10 | 50 |
| **TOTAL** | 80 | 80 | 40 | **200** |

**Répartition par type** :
- QCM : 60%
- Vrai/Faux : 25%
- Texte libre : 15%

---

## 4. Choix techniques

### 4.1 Langages et bibliothèques

#### Serveur (C++)

| Composant | Choix | Justification |
|-----------|-------|---------------|
| **Langage** | C++ (standard C++17) | Performance, gestion mémoire, multi-threading natif |
| **Base de données** | SQLite3 | Léger, sans serveur, parfait pour applications embarquées |
| **Cryptographie** | OpenSSL (SHA-256) | Hachage sécurisé des mots de passe |
| **Threads** | `<thread>` C++11 | Support natif, pas de dépendance externe |
| **Sockets** | API POSIX | Standard Unix/Linux, portable |
| **JSON** | Parsing manuel | Évite dépendance lourde, contrôle total du format |

#### Client (Python)

| Composant | Choix | Justification |
|-----------|-------|---------------|
| **Langage** | Python 3.8+ | Rapidité de développement, lisibilité |
| **Sockets** | `socket` (standard) | Bibliothèque native, pas de dépendance |
| **JSON** | `json` (standard) | Parsing natif, robuste |
| **Interface** | Mode texte | Simplicité, respect des consignes |

### 4.2 Protocole de communication

#### Découverte (UDP)

```
Client → Broadcast UDP (port 5555)
    "looking for quiznet servers"

Serveur → Réponse UDP
    "hello i'm a quiznet server:QuizNet_Server:8080"
```

#### Communication (TCP)

**Format des messages** :
```
[COMMANDE HTTP-like]\n
[JSON]\n
```

Exemple :
```
POST player/login
{"pseudo":"Alice","password":"test123"}
```

**Avantages** :
- Format textuel lisible (débogage facile)
- JSON standardisé (interopérabilité)
- Délimiteur `\n` clair (parsing simple)

### 4.3 Gestion de la persistance

**Choix de SQLite3** :
- ✅ Pas de serveur DB séparé
- ✅ Fichier unique portable
- ✅ Transactions ACID
- ✅ Support SQL complet

---

## 5. Base de données et stockage

### 5.1 Sécurité des mots de passe

Les mots de passe sont **hachés avec SHA-256** avant stockage :

```cpp
std::string Database::hashPassword(const std::string& password) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(password.c_str()), 
           password.length(), hash);
    
    std::stringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') 
           << static_cast<int>(hash[i]);
    }
    return ss.str();
}
```

**Avantages** :
- ✅ Mots de passe non stockés en clair
- ✅ Impossible de retrouver le mot de passe original
- ✅ Vérification par comparaison de hash

### 5.2 Sélection aléatoire des questions

Le serveur sélectionne aléatoirement des questions correspondant aux critères :

```cpp
std::vector<Question> Database::getQuestionsByThemesAndDifficulty(
    const std::vector<int>& themeIds,
    const std::string& difficulty,
    int count
) {
    // 1. Requête SQL avec filtres
    std::string sql = 
        "SELECT DISTINCT q.id, q.question, q.type, q.difficulty, ... "
        "FROM questions q "
        "JOIN question_themes qt ON q.id = qt.question_id "
        "WHERE q.difficulty = ? AND qt.theme_id IN (?)";
    
    // 2. Récupération de toutes les questions correspondantes
    std::vector<Question> allQuestions;
    // ... exécution requête ...
    
    // 3. Mélange aléatoire
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(allQuestions.begin(), allQuestions.end(), g);
    
    // 4. Sélection des 'count' premières
    return std::vector<Question>(
        allQuestions.begin(), 
        allQuestions.begin() + std::min(count, (int)allQuestions.size())
    );
}
```

---

## 6. Gestion du multi-threading et de la synchronisation

### 6.1 Architecture multi-threadée côté serveur

Le serveur gère **plusieurs threads simultanés** :

```cpp
class QuizNetServer {
private:
    std::thread udpThread;                          // Discovery UDP
    std::thread tcpAcceptThread;                    // Acceptation clients
    std::vector<std::thread> clientThreads;         // Un par client
    std::map<int, std::shared_ptr<GameSession>> sessions;  // Sessions actives
    
    std::mutex clientsMutex;                        // Protection liste clients
    std::mutex sessionsMutex;                       // Protection sessions
};
```

### 6.2 Synchronisation des sessions

Chaque session (`GameSession`) utilise des **mutex** pour protéger les données partagées :

```cpp
class GameSession {
private:
    std::map<int, std::shared_ptr<Player>> players;
    mutable std::mutex playersMutex;                // Protection players
    
    std::map<int, PlayerAnswer> currentAnswers;
    std::mutex answersMutex;                        // Protection réponses
    
    void gameLoop() {
        for (size_t i = 0; i < questions.size(); i++) {
            // 1. Envoyer question à tous
            sendQuestionToPlayers(questions[i]);
            
            // 2. Attendre réponses
            waitForAnswers();
            
            // 3. Calculer scores (section critique)
            {
                std::lock_guard<std::mutex> lock(answersMutex);
                calculateScores(questions[i]);
            }
            
            // 4. Envoyer résultats
            sendResultsToPlayers(questions[i]);
        }
    }
};
```

### 6.3 Gestion du temps et des timeouts

**Côté serveur** : Le serveur fait **autorité** sur le temps :

```cpp
void GameSession::waitForAnswers() {
    auto startTime = std::chrono::steady_clock::now();
    auto endTime = startTime + std::chrono::seconds(timeLimit);
    
    while (std::chrono::steady_clock::now() < endTime) {
        {
            std::lock_guard<std::mutex> lock(answersMutex);
            std::lock_guard<std::mutex> lockPlayers(playersMutex);
            
            // Tous les joueurs ont répondu ?
            if (currentAnswers.size() == players.size() && players.size() > 0) {
                break;
            }
            
            // Plus aucun joueur connecté ?
            if (players.empty()) {
                break;
            }
        }
        
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    
    // Marquer les non-répondants en timeout
    markTimeouts();
}
```

**Côté client** : Le client affiche un timer local mais **respecte** le timeout serveur :

```python
def display_timer(time_limit):
    """Affiche un compte à rebours local (informatif)"""
    start = time.time()
    while time.time() - start < time_limit:
        remaining = time_limit - (time.time() - start)
        print(f"\rTemps restant: {remaining:.1f}s ", end="", flush=True)
        time.sleep(0.1)
```

---

## 7. Robustesse et gestion des erreurs

### 7.1 Déconnexion brutale d'un client

**Détection** : Le serveur détecte les déconnexions via :
- `recv()` retournant 0 (connexion fermée proprement)
- Exception `std::system_error` (déconnexion brutale)

**Action** :
```cpp
void QuizNetServer::handleClient(std::shared_ptr<Player> player) {
    try {
        while (running) {
            char buffer[BUFFER_SIZE];
            int bytesRead = recv(player->getSocket(), buffer, BUFFER_SIZE, 0);
            
            if (bytesRead <= 0) {
                // Déconnexion détectée
                handlePlayerDisconnection(player);
                break;
            }
            
            // Traitement message...
        }
    } catch (const std::exception& e) {
        handlePlayerDisconnection(player);
    }
}

void QuizNetServer::handlePlayerDisconnection(std::shared_ptr<Player> player) {
    // 1. Retirer de la session
    if (player->getSessionId() != -1) {
        auto session = getSession(player->getSessionId());
        if (session) {
            session->removePlayer(player->getId());
            
            // 2. Notifier les autres joueurs
            session->broadcastToPlayers(
                "POST session/player/left\n"
                "{\"pseudo\":\"" + player->getPseudo() + "\","
                "\"reason\":\"disconnected\"}\n"
            );
        }
    }
    
    // 3. Fermer socket
    close(player->getSocket());
    
    // 4. Retirer de la liste globale
    removeClient(player->getId());
}
```

### 7.2 Transfert de créateur

Quand le créateur se déconnecte, un autre joueur devient créateur :

```cpp
bool GameSession::removePlayer(int playerId) {
    std::lock_guard<std::mutex> lock(playersMutex);
    
    players.erase(playerId);
    
    // Si le créateur part, transférer à un autre joueur
    if (playerId == creatorId && !players.empty()) {
        int oldCreator = creatorId;
        creatorId = players.begin()->first;
        std::string newCreatorPseudo = players.begin()->second->getPseudo();
        
        // Notifier le changement
        std::stringstream ss;
        ss << "POST creator/changed\n"
           << "{\"oldCreator\":\"" << oldPseudo << "\","
           << "\"newCreator\":\"" << newCreatorPseudo << "\"}\n";
        broadcastToPlayers(ss.str());
    }
    
    return true;
}
```

### 7.4 Protection contre la triche

**Vérifications côté serveur** :

```cpp
bool GameSession::submitAnswer(int playerId, const PlayerAnswer& answer) {
    std::lock_guard<std::mutex> lock(answersMutex);
    
    // 1. Vérifier que le joueur n'a pas déjà répondu
    if (currentAnswers.find(playerId) != currentAnswers.end()) {
        return false;  // Réponse en double
    }
    
    // 2. Vérifier le temps de réponse
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(
        now - questionStartTime
    ).count();
    
    if (elapsed > timeLimit) {
        return false;  // Trop tard (triche timer)
    }
    
    // 3. Stocker la réponse
    currentAnswers[playerId] = answer;
    return true;
}
```
---

## 8. Tests et validation

### 8.1 Tests fonctionnels

| Test | Résultat | Description |
|------|----------|-------------|
| **Découverte serveur UDP** | ✅ | Broadcast fonctionnel, sélection parmi plusieurs serveurs |
| **Authentification** | ✅ | Inscription, connexion, refus doublons |
| **Création session** | ✅ | Configuration complète, validation paramètres |
| **Rejoindre session** | ✅ | Liste sessions, rejoindre, notification autres joueurs |
| **Mode Solo 2 joueurs** | ✅ | Questions synchronisées, scores corrects, classement final |
| **Mode Solo 4 joueurs** | ✅ | Synchronisation parfaite, tous reçoivent Q1→Q20 |
| **Mode Battle 2 joueurs** | ✅ | Gestion vies, élimination, dernier survivant gagne |
| **Mode Battle 4 joueurs** | ✅ | Éliminations progressives, classement correct |
| **Questions QCM** | ✅ | 4 choix, validation réponse |
| **Questions Vrai/Faux** | ✅ | Validation binaire |
| **Questions Texte libre** | ✅ | Insensible à la casse, trim espaces |
| **Joker 50/50** | ✅ | Élimine 2 mauvaises réponses, utilisable 1 fois |
| **Joker Skip** | ✅ | Passe question sans pénalité, utilisable 1 fois |
| **Système de scoring** | ✅ | Points de base + bonus rapidité corrects |
| **Timer synchronisé** | ✅ | Timeout serveur respecté, affichage client informatif |
| **Classement temps réel** | ✅ | Affiché après chaque question |

### 8.2 Tests de robustesse

| Test | Résultat | Description |
|------|----------|-------------|
| **Déconnexion joueur normal** | ✅ | Notification, partie continue |
| **Déconnexion créateur** | ✅ | Transfert à un autre joueur, notification |
| **Déconnexion pendant question** | ✅ | Marqué timeout, autres continuent |
| **Tous joueurs déconnectés** | ✅ | Session s'arrête automatiquement |
| **Session complète** | ✅ | Refus avec message "session is full" |
| **Rejoindre session inexistante** | ✅ | Erreur 404 gérée |
| **Réponse en double** | ✅ | Ignorée par le serveur |
| **Réponse hors timeout** | ✅ | Rejetée par le serveur |
| **Joker déjà utilisé** | ✅ | Refus avec message explicite |
| **Connexion perdue** | ✅ | Détection, nettoyage, retour menu |

---

## 9. Guide d'utilisation

### 9.1 Compilation et lancement

#### Serveur

```bash
cd quiznet_server/

# Compilation
./build.sh

# Ou manuellement
make

# Lancement
./server

# Avec options
./server --name "Mon Serveur" --tcp-port 8080 --udp-port 5555
```

#### Client

```bash
cd quiznet_client/

# Lancement
python3 main.py

# Ou
chmod +x main.py
./main.py
```
---