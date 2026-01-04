#include "./include/database.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <openssl/sha.h>
#include <random>
#include <sstream>

Database::Database(const std::string& path)
    : db(nullptr)
    , dbPath(path)
{
}

Database::~Database()
{
    if (db) {
        sqlite3_close(db);
    }
}

bool Database::initialize()
{
    std::cout << "[DB] Ouverture de la base de données: " << dbPath << std::endl;

    int rc = sqlite3_open(dbPath.c_str(), &db);
    if (rc != SQLITE_OK) {
        std::cerr << "[DB ERREUR] Impossible d'ouvrir: " << sqlite3_errmsg(db) << std::endl;
        return false;
    }

    if (!createTables()) {
        return false;
    }

    if (!insertDefaultData()) {
        return false;
    }

    std::cout << "[DB] Base de données initialisée avec succès" << std::endl;
    return true;
}

bool Database::createTables()
{
    const char* sqlPlayers = R"(
        CREATE TABLE IF NOT EXISTS players (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            pseudo TEXT UNIQUE NOT NULL,
            password_hash TEXT NOT NULL
        );
    )";

    const char* sqlThemes = R"(
        CREATE TABLE IF NOT EXISTS themes (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT UNIQUE NOT NULL
        );
    )";

    const char* sqlQuestions = R"(
        CREATE TABLE IF NOT EXISTS questions (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            question TEXT NOT NULL,
            type TEXT NOT NULL,
            difficulty TEXT NOT NULL,
            correct_answer INTEGER,
            correct_text TEXT,
            explanation TEXT
        );
    )";

    const char* sqlAnswers = R"(
        CREATE TABLE IF NOT EXISTS answers (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            question_id INTEGER NOT NULL,
            answer_text TEXT NOT NULL,
            answer_index INTEGER NOT NULL,
            FOREIGN KEY (question_id) REFERENCES questions(id)
        );
    )";

    const char* sqlQuestionThemes = R"(
        CREATE TABLE IF NOT EXISTS question_themes (
            question_id INTEGER NOT NULL,
            theme_id INTEGER NOT NULL,
            PRIMARY KEY (question_id, theme_id),
            FOREIGN KEY (question_id) REFERENCES questions(id),
            FOREIGN KEY (theme_id) REFERENCES themes(id)
        );
    )";

    char* errMsg = nullptr;

    if (sqlite3_exec(db, sqlPlayers, nullptr, nullptr, &errMsg) != SQLITE_OK || sqlite3_exec(db, sqlThemes, nullptr, nullptr, &errMsg) != SQLITE_OK || sqlite3_exec(db, sqlQuestions, nullptr, nullptr, &errMsg) != SQLITE_OK || sqlite3_exec(db, sqlAnswers, nullptr, nullptr, &errMsg) != SQLITE_OK || sqlite3_exec(db, sqlQuestionThemes, nullptr, nullptr, &errMsg) != SQLITE_OK) {
        std::cerr << "[DB ERREUR] Création des tables: " << errMsg << std::endl;
        sqlite3_free(errMsg);
        return false;
    }

    return true;
}

bool Database::insertDefaultData()
{
    // Vérifier si des données existent déjà
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db, "SELECT COUNT(*) FROM themes", -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW && sqlite3_column_int(stmt, 0) > 0) {
            sqlite3_finalize(stmt);
            return true;
        }
        sqlite3_finalize(stmt);
    }

    std::cout << "[DB] Insertion des données par défaut..." << std::endl;

    // Créer les thèmes
    createTheme("Culture Générale");
    createTheme("Informatique");
    createTheme("Histoire");
    createTheme("Sciences");

    // Créer des questions d'exemple (30+ questions)
    // Culture Générale = 1, Informatique = 2, Histoire = 3, Sciences = 4
    std::vector<Question> questions = {
        // =====================================================================================================
        // INFORMATIQUE - Facile (20 Questions) - ID { 1 }
        // =====================================================================================================
        { 0, "Que signifie CPU ?", "qcm", "facile", { "Central Processing Unit", "Computer Personal Unit", "Central Program Unit", "Core Processing Unit" }, 0, "", "CPU signifie Central Processing Unit, le cerveau de l'ordinateur.", { 1 } },
        { 0, "Quel langage est utilisé pour structurer les pages web ?", "qcm", "facile", { "HTML", "Python", "Java", "C++" }, 0, "", "HTML (HyperText Markup Language) est le langage de balisage de base pour le web.", { 1 } },
        { 0, "Qu'est-ce qu'un 'octet' ?", "qcm", "facile", { "Une unité de stockage de 8 bits", "Une unité de vitesse de processeur", "Un type de câble réseau", "Le nom d'un virus informatique" }, 0, "", "Un octet est l'unité de base pour stocker des données informatiques, composé de 8 bits.", { 1 } },
        { 0, "Quel est l'acronyme d'une adresse unique pour identifier un appareil sur un réseau IP ?", "qcm", "facile", { "IP", "URL", "MAC", "DNS" }, 0, "", "IP signifie Internet Protocol, c'est l'adresse unique d'un appareil sur un réseau.", { 1 } },
        { 0, "Quel composant d'un PC est principalement responsable du rendu graphique ?", "qcm", "facile", { "GPU", "RAM", "HDD", "BIOS" }, 0, "", "Le GPU (Graphics Processing Unit) est spécialisé dans le traitement graphique.", { 1 } },
        { 0, "Un téraoctet (To) est plus petit qu'un gigaoctet (Go)", "boolean", "facile", {}, 1, "", "Un To (1024 Go) est beaucoup plus grand qu'un Go.", { 1 } },
        { 0, "Un pare-feu (firewall) est un logiciel ou matériel de sécurité réseau", "boolean", "facile", {}, 0, "", "Un pare-feu filtre le trafic entre différents réseaux.", { 1 } },
        { 0, "Les données en RAM sont perdues lorsque l'ordinateur est éteint", "boolean", "facile", {}, 0, "", "La RAM est une mémoire volatile, les données ne sont pas conservées sans alimentation.", { 1 } },
        { 0, "Le 'Cloud Computing' fait référence à l'utilisation de serveurs distants via Internet", "boolean", "facile", {}, 0, "", "Le cloud permet de stocker et d'accéder à des données à distance.", { 1 } },
        { 0, "TCP est un protocole orienté connexion", "boolean", "facile", {}, 0, "", "TCP établit une connexion fiable avant de transmettre les données.", { 1 } },
        { 0, "Quelle est la commande pour lister les fichiers sous Linux ?", "text", "facile", {}, -1, "ls", "La commande 'ls' (list segments) permet de visualiser le contenu d'un répertoire.", { 1 } },
        { 0, "Quel est le nom du système d'exploitation le plus populaire pour les smartphones ?", "text", "facile", {}, -1, "Android", "Android est le système d'exploitation le plus utilisé sur les téléphones mobiles.", { 1 } },
        { 0, "Quel terme est utilisé pour un logiciel malveillant déguisé en programme utile ?", "text", "facile", {}, -1, "Cheval de Troie", "Un cheval de Troie est un type de malware qui semble légitime.", { 1 } },
        { 0, "Que signifie l'acronyme 'WWW' ?", "text", "facile", {}, -1, "World Wide Web", "Le World Wide Web est le système de navigation par hyperliens.", { 1 } },
        { 0, "Quel terme désigne la mémoire rapide et coûteuse utilisée par le CPU pour stocker temporairement des données ?", "text", "facile", {}, -1, "Cache", "Le cache permet un accès rapide aux données fréquemment utilisées.", { 1 } },
        { 0, "Quel navigateur web est développé par Google ?", "qcm", "facile", { "Chrome", "Firefox", "Safari", "Edge" }, 0, "", "Google Chrome est le navigateur web le plus populaire de Google.", { 1 } },
        { 0, "Quel port standard est utilisé par le protocole HTTP ?", "text", "facile", {}, -1, "80", "Le port 80 est le port par défaut pour le trafic web non sécurisé.", { 1 } },
        { 0, "Le langage Java est la même chose que JavaScript", "boolean", "facile", {}, 1, "", "Java et JavaScript sont deux langages de programmation distincts.", { 1 } },
        { 0, "Quel type de périphérique est une souris d'ordinateur ?", "qcm", "facile", { "Périphérique d'entrée", "Périphérique de sortie", "Périphérique de stockage", "Unité centrale" }, 0, "", "La souris envoie des données à l'ordinateur, c'est un périphérique d'entrée.", { 1 } },
        { 0, "Quel est le terme anglais pour 'sauvegarde' des données ?", "text", "facile", {}, -1, "Backup", "Un 'backup' est une copie de sécurité des données.", { 1 } },

        // =====================================================================================================
        // INFORMATIQUE - Moyen (20 Questions) - ID { 1 }
        // =====================================================================================================
        { 0, "Quel protocole est principalement utilisé pour l'envoi d'emails entre serveurs ?", "qcm", "moyen", { "SMTP", "HTTP", "FTP", "POP3" }, 0, "", "SMTP (Simple Mail Transfer Protocol) est le standard pour l'envoi d'emails.", { 1 } },
        { 0, "Quel est l'objectif principal du protocole DNS ?", "qcm", "moyen", { "Traduire les noms de domaine en adresses IP", "Sécuriser les connexions web", "Crypter les emails", "Gérer le stockage cloud" }, 0, "", "Le DNS (Domain Name System) est l'annuaire du web pour la résolution de noms.", { 1 } },
        { 0, "Quelle est la complexité temporelle typique d'une recherche binaire dans le pire des cas ?", "qcm", "moyen", { "O(log n)", "O(n)", "O(n²)", "O(1)" }, 0, "", "La recherche binaire réduit l'espace de recherche de moitié à chaque étape.", { 1 } },
        { 0, "Quel est le rôle d'un compilateur ?", "qcm", "moyen", { "Traduire le code source en langage machine", "Exécuter le code ligne par ligne", "Gérer les requêtes HTTP", "Organiser les bases de données" }, 0, "", "Le compilateur transforme le code de haut niveau en exécutable natif.", { 1 } },
        { 0, "Quelle structure de données est associée au principe LIFO ?", "qcm", "moyen", { "Pile (Stack)", "File (Queue)", "Liste chaînée", "Arbre" }, 0, "", "LIFO (Last In, First Out) est le principe de fonctionnement d'une pile.", { 1 } },
        { 0, "Python est un langage compilé", "boolean", "moyen", {}, 1, "", "Python est un langage interprété (ou bytecode compilé puis interprété), et non purement compilé.", { 1 } },
        { 0, "Le protocole POP3 est utilisé pour la réception d'e-mails", "boolean", "moyen", {}, 0, "", "POP3 (Post Office Protocol) permet de télécharger les emails sur le client.", { 1 } },
        { 0, "Une clé primaire dans une base de données doit être unique et non nulle", "boolean", "moyen", {}, 0, "", "La clé primaire garantit l'identification unique de chaque enregistrement.", { 1 } },
        { 0, "Le protocole HTTPS utilise le port 80 par défaut", "boolean", "moyen", {}, 1, "", "HTTPS utilise le port 443 pour la communication sécurisée.", { 1 } },
        { 0, "Un 'deadlock' (interblocage) est une situation où deux processus s'attendent mutuellement", "boolean", "moyen", {}, 0, "", "L'interblocage est un problème classique en programmation concurrente.", { 1 } },
        { 0, "Quel terme est utilisé pour décrire un tableau dont la taille peut changer dynamiquement ?", "text", "moyen", {}, -1, "Vecteur dynamique", "Un vecteur dynamique (ou liste) permet d'ajouter et de retirer des éléments.", { 1 } },
        { 0, "Quel type de mémoire non volatile est principalement utilisé dans les SSD ?", "text", "moyen", {}, -1, "Flash NAND", "La mémoire Flash NAND est le composant clé des disques SSD.", { 1 } },
        { 0, "Quelle est la principale différence entre un Hub et un Switch (commutateur) en réseau ?", "text", "moyen", {}, -1, "Le switch est plus intelligent", "Le switch dirige le trafic de manière sélective, le Hub l'envoie à tous.", { 1 } },
        { 0, "Quel acronyme représente le système de contrôle de version distribué le plus populaire ?", "text", "moyen", {}, -1, "Git", "Git est utilisé pour suivre les modifications dans le code source.", { 1 } },
        { 0, "Quel langage est la norme pour interroger les bases de données relationnelles ?", "text", "moyen", {}, -1, "SQL", "SQL (Structured Query Language) est le langage standard pour la manipulation de données.", { 1 } },
        { 0, "Dans le modèle OSI, quelle couche est responsable du chiffrement et de la compression ?", "qcm", "moyen", { "Présentation", "Application", "Session", "Transport" }, 0, "", "La couche Présentation (6) gère la syntaxe et le format des données.", { 1 } },
        { 0, "Quel est le nom de la technique consistant à cacher l'implémentation des détails d'un objet ?", "text", "moyen", {}, -1, "Encapsulation", "L'encapsulation est un principe fondamental de la programmation orientée objet.", { 1 } },
        { 0, "La fonction 'ping' permet de tester la connectivité réseau", "boolean", "moyen", {}, 0, "", "Ping utilise le protocole ICMP pour vérifier l'accessibilité d'un hôte.", { 1 } },
        { 0, "Quel protocole permet de transférer des fichiers sur Internet de manière non sécurisée ?", "text", "moyen", {}, -1, "FTP", "FTP (File Transfer Protocol) est l'ancien standard non chiffré pour le transfert de fichiers.", { 1 } },
        { 0, "Le terme 'latency' (latence) désigne la vitesse de transmission des données sur un réseau", "boolean", "moyen", {}, 1, "", "La latence est le délai (temps) nécessaire pour qu'un paquet voyage d'un point à un autre.", { 1 } },

        // =====================================================================================================
        // INFORMATIQUE - Difficile (20 Questions) - ID { 1 }
        // =====================================================================================================
        { 0, "Quel algorithme de tri a une complexité O(n log n) dans le meilleur, le pire et le cas moyen ?", "qcm", "difficile", { "MergeSort", "QuickSort", "InsertionSort", "BubbleSort" }, 0, "", "MergeSort est stable avec O(n log n) dans tous les cas, contrairement à QuickSort qui est O(n²) dans le pire cas.", { 1 } },
        { 0, "Combien de couches compte le modèle de référence OSI ?", "qcm", "difficile", { "7", "5", "4", "6" }, 0, "", "Le modèle OSI (Open Systems Interconnection) est composé de 7 couches.", { 1 } },
        { 0, "Quel type d'attaque réseau utilise l'empoisonnement du cache ARP ?", "qcm", "difficile", { "Man-in-the-Middle", "DDoS", "Phishing", "SQL Injection" }, 0, "", "L'empoisonnement ARP permet de rediriger le trafic vers l'attaquant pour une attaque MitM.", { 1 } },
        { 0, "Quelle est la principale caractéristique d'une base de données NoSQL de type 'document' ?", "qcm", "difficile", { "Utilisation de paires clé-valeur avec JSON/BSON", "Organisation en tables et lignes fixes", "Exigences strictes de transactions ACID", "Modèle de graphe pour les relations" }, 0, "", "Les bases de données NoSQL de type document stockent les données sous forme de documents flexibles (souvent JSON).", { 1 } },
        { 0, "Quelle est la fonction d'un 'Transistor' dans un circuit intégré ?", "qcm", "difficile", { "Agir comme un interrupteur ou un amplificateur électronique", "Stocker de l'énergie électrique", "Convertir le courant alternatif en courant continu", "Générer des fréquences d'horloge" }, 0, "", "Les transistors sont les blocs de construction fondamentaux des circuits numériques.", { 1 } },
        { 0, "UDP garantit la livraison des paquets", "boolean", "difficile", {}, 1, "", "UDP (User Datagram Protocol) est sans connexion et ne garantit pas la livraison, il est plus rapide.", { 1 } },
        { 0, "Le hachage (hashing) est une fonction réversible", "boolean", "difficile", {}, 1, "", "Le hachage est irréversible (à sens unique) et utilisé pour la vérification d'intégrité ou le stockage de mots de passe.", { 1 } },
        { 0, "Dans le modèle relationnel, une 'jointure externe gauche' inclut toutes les lignes de la table de gauche, même sans correspondance dans la table de droite", "boolean", "difficile", {}, 0, "", "C'est la définition exacte d'une LEFT JOIN en SQL.", { 1 } },
        { 0, "Une 'classe abstraite' en POO ne peut pas être instanciée directement", "boolean", "difficile", {}, 0, "", "Les classes abstraites servent de modèles pour les classes dérivées.", { 1 } },
        { 0, "Le protocole de routage OSPF utilise l'algorithme de Bellman-Ford", "boolean", "difficile", {}, 1, "", "OSPF utilise l'algorithme de Dijkstra (Link-State), Bellman-Ford est utilisé par RIP.", { 1 } },
        { 0, "Quel terme désigne la technique consistant à permettre à un objet de prendre plusieurs formes, un concept clé de la POO ?", "text", "difficile", {}, -1, "Polymorphisme", "Le polymorphisme permet d'utiliser une seule interface pour différentes implémentations.", { 1 } },
        { 0, "Quel est l'objectif principal d'un 'Hyperviseur' ?", "text", "difficile", {}, -1, "Gérer et exécuter des machines virtuelles", "L'hyperviseur est le logiciel qui permet la virtualisation.", { 1 } },
        { 0, "Quel nom donne-t-on à un processus de conversion de l'information d'un état lisible à un état chiffré (sécurisé) ?", "text", "difficile", {}, -1, "Cryptage (ou chiffrement)", "Le cryptage sécurise les données en les rendant illisibles sans clé.", { 1 } },
        { 0, "Quel type d'erreur se produit lorsqu'un programme est sémantiquement ou logiquement incorrect, mais ne plante pas ?", "text", "difficile", {}, -1, "Erreur logique", "Les erreurs logiques sont les plus difficiles à détecter, car elles produisent des résultats inattendus.", { 1 } },
        { 0, "Dans le réseau, quel terme désigne un ensemble de règles régissant l'échange d'informations ?", "text", "difficile", {}, -1, "Protocole", "Un protocole définit le format et l'ordre des messages échangés.", { 1 } },
        { 0, "Quel est le nom de la principale spécification pour la communication sans fil à courte portée ?", "qcm", "difficile", { "Bluetooth", "Wi-Fi 6", "NFC", "Li-Fi" }, 0, "", "Bluetooth est le standard le plus connu pour la courte portée (jusqu'à 10m).", { 1 } },
        { 0, "Quel type de mémoire est le plus rapide : RAM ou Cache L1 ?", "text", "difficile", {}, -1, "Cache L1", "Le Cache L1 est la mémoire la plus rapide, intégrée au CPU.", { 1 } },
        { 0, "Le 'Thread' est l'unité de base pour la planification dans un système d'exploitation", "boolean", "difficile", {}, 0, "", "Un thread (fil d'exécution) est une partie d'un processus qui peut être exécutée de manière indépendante.", { 1 } },
        { 0, "Quel type de recherche garantit de trouver la solution la plus courte dans un graphe non pondéré ?", "text", "difficile", {}, -1, "Breadth-First Search (BFS)", "BFS (Recherche en largeur d'abord) explore par niveaux, garantissant l'optimalité.", { 1 } },
        { 0, "Quelle est la taille en bits d'une adresse IPv6 ?", "qcm", "difficile", { "128 bits", "32 bits", "64 bits", "256 bits" }, 0, "", "Les adresses IPv6 sont longues de 128 bits (16 octets), contre 32 bits pour IPv4.", { 1 } },

        // =====================================================================================================
        // CULTURE GÉNÉRALE - Facile (20 Questions) - ID { 0 }
        // =====================================================================================================
        { 0, "Quelle est la capitale de la France ?", "text", "facile", {}, -1, "Paris", "Paris est la capitale française et la ville la plus peuplée.", { 0 } },
        { 0, "Combien de continents y a-t-il (modèle à 7) ?", "qcm", "facile", { "7", "5", "6", "8" }, 0, "", "Le modèle commun reconnaît 7 continents : Afrique, Antarctique, Asie, Australie, Europe, Amérique du Nord, Amérique du Sud.", { 0 } },
        { 0, "Qui a peint La Joconde ?", "text", "facile", {}, -1, "Léonard de Vinci", "La Joconde est une œuvre célèbre de l'artiste italien Léonard de Vinci.", { 0 } },
        { 0, "La Tour Eiffel est à Paris", "boolean", "facile", {}, 0, "", "La Tour Eiffel est l'un des monuments emblématiques de la capitale française.", { 0 } },
        { 0, "Quel est l'animal le plus rapide sur terre ?", "qcm", "facile", { "Le guépard", "Le lion", "Le faucon pèlerin", "L'antilope" }, 0, "", "Le guépard est l'animal terrestre le plus rapide, capable d'atteindre 112 km/h.", { 0 } },
        { 0, "Quel océan est le plus grand du monde ?", "qcm", "facile", { "Pacifique", "Atlantique", "Indien", "Arctique" }, 0, "", "L'océan Pacifique couvre la plus grande surface sur Terre.", { 0 } },
        { 0, "Quelle est la langue la plus parlée au monde en nombre de locuteurs natifs ?", "text", "facile", {}, -1, "Mandarin", "Le mandarin (chinois) a le plus grand nombre de locuteurs de naissance.", { 0 } },
        { 0, "La Terre tourne autour de la Lune", "boolean", "facile", {}, 1, "", "La Lune tourne autour de la Terre, et la Terre tourne autour du Soleil.", { 0 } },
        { 0, "Combien de couleurs principales y a-t-il dans un arc-en-ciel (conventionnel) ?", "qcm", "facile", { "7", "6", "5", "8" }, 0, "", "Les couleurs sont traditionnellement : Rouge, Orange, Jaune, Vert, Bleu, Indigo, Violet.", { 0 } },
        { 0, "Quel pays est connu pour ses pyramides et ses pharaons ?", "text", "facile", {}, -1, "Égypte", "L'Égypte est le berceau de la civilisation des pharaons et des grandes pyramides.", { 0 } },
        { 0, "Quel est le plus grand désert chaud du monde ?", "text", "facile", {}, -1, "Sahara", "Le Sahara est le désert chaud le plus vaste du monde.", { 0 } },
        { 0, "L'eau bout à 100°C au niveau de la mer", "boolean", "facile", {}, 0, "", "C'est la température d'ébullition standard de l'eau pure à pression atmosphérique normale.", { 0 } },
        { 0, "Quel est le nom du célèbre détective privé créé par Arthur Conan Doyle ?", "text", "facile", {}, -1, "Sherlock Holmes", "Sherlock Holmes est un personnage iconique de la littérature anglaise.", { 0 } },
        { 0, "Le sport du baseball se joue avec un filet", "boolean", "facile", {}, 1, "", "Le baseball se joue avec des bases et une batte, sans filet.", { 0 } },
        { 0, "Quel est le gaz le plus abondant dans l'atmosphère terrestre ?", "qcm", "facile", { "Azote", "Oxygène", "Argon", "Dioxyde de carbone" }, 0, "", "L'azote (environ 78%) est le gaz le plus présent.", { 0 } },
        { 0, "Quel pays est la patrie du kangourou ?", "text", "facile", {}, -1, "Australie", "Le kangourou est un symbole de l'Australie.", { 0 } },
        { 0, "Un kilomètre équivaut à 1000 mètres", "boolean", "facile", {}, 0, "", "Le préfixe 'kilo' signifie mille.", { 0 } },
        { 0, "Qui est le créateur du personnage de Mickey Mouse ?", "text", "facile", {}, -1, "Walt Disney", "Walt Disney a créé Mickey Mouse en 1928.", { 0 } },
        { 0, "Le Mont Everest est la plus haute montagne du monde", "boolean", "facile", {}, 0, "", "Le Mont Everest se situe dans l'Himalaya et culmine à environ 8 848 mètres.", { 0 } },
        { 0, "Quelle est la monnaie officielle de la Suisse ?", "qcm", "facile", { "Franc suisse", "Euro", "Livre sterling", "Dollar" }, 0, "", "La Suisse utilise le Franc suisse (CHF).", { 0 } },

        // =====================================================================================================
        // CULTURE GÉNÉRALE - Moyen (20 Questions) - ID { 0 }
        // =====================================================================================================
        { 0, "En quelle année l'homme a-t-il marché pour la première fois sur la Lune ?", "qcm", "moyen", { "1969", "1968", "1970", "1971" }, 0, "", "C'était la mission Apollo 11, avec Neil Armstrong.", { 0 } },
        { 0, "Quel instrument est l'emblème de la musique classique espagnole, souvent associé au flamenco ?", "text", "moyen", {}, -1, "Guitare", "La guitare, notamment la guitare flamenco, est centrale dans cette tradition.", { 0 } },
        { 0, "Combien d'États composent les États-Unis d'Amérique ?", "qcm", "moyen", { "50", "51", "52", "49" }, 0, "", "Il y a 50 États fédérés et le District de Columbia.", { 0 } },
        { 0, "Le Soleil est une planète", "boolean", "moyen", {}, 1, "", "Le Soleil est une étoile, une boule de gaz chaud qui produit sa propre lumière.", { 0 } },
        { 0, "Quelle est la capitale de l'Australie ?", "text", "moyen", {}, -1, "Canberra", "Contrairement à une idée reçue, ce n'est ni Sydney ni Melbourne.", { 0 } },
        { 0, "Qui a écrit 'Don Quichotte' ?", "qcm", "moyen", { "Miguel de Cervantes", "Gabriel García Márquez", "Federico García Lorca", "Jorge Luis Borges" }, 0, "", "Miguel de Cervantes a publié la première partie de Don Quichotte en 1605.", { 0 } },
        { 0, "Combien de joueurs y a-t-il sur un terrain dans une équipe de football (soccer) ?", "qcm", "moyen", { "11", "10", "12", "9" }, 0, "", "Une équipe se compose de 10 joueurs de champ et un gardien de but.", { 0 } },
        { 0, "Quel fleuve traverse Londres ?", "text", "moyen", {}, -1, "Tamise", "La Tamise est le fleuve le plus célèbre d'Angleterre et traverse Londres.", { 0 } },
        { 0, "L'italien fait partie des langues germaniques", "boolean", "moyen", {}, 1, "", "L'italien est une langue romane, dérivée du latin.", { 0 } },
        { 0, "De quel pays est originaire le célèbre plat 'sushi' ?", "text", "moyen", {}, -1, "Japon", "Le sushi est un mets emblématique de la cuisine japonaise.", { 0 } },
        { 0, "Quelle est la plus grande île du monde ?", "qcm", "moyen", { "Groenland", "Australie", "Nouvelle-Guinée", "Madagascar" }, 0, "", "Le Groenland est la plus grande île, l'Australie étant considérée comme un continent.", { 0 } },
        { 0, "Qui est l'auteur du roman 'Le Petit Prince' ?", "text", "moyen", {}, -1, "Antoine de Saint-Exupéry", "Ce conte philosophique a été publié en 1943.", { 0 } },
        { 0, "Le prix Nobel est décerné à Stockholm, sauf le prix Nobel de la Paix", "boolean", "moyen", {}, 0, "", "Le prix Nobel de la Paix est traditionnellement remis à Oslo, en Norvège.", { 0 } },
        { 0, "Quel est le nom du plus grand lac d'Afrique ?", "text", "moyen", {}, -1, "Lac Victoria", "Le Lac Victoria est le plus grand lac du continent africain.", { 0 } },
        { 0, "Quelle était l'ancienne monnaie de l'Italie avant l'Euro ?", "qcm", "moyen", { "Lire", "Deutsche Mark", "Peseta", "Franc" }, 0, "", "La Lire italienne a été remplacée par l'Euro en 2002.", { 0 } },
        { 0, "L'artiste connu sous le nom de Banksy est un peintre de l'ère victorienne", "boolean", "moyen", {}, 1, "", "Banksy est un artiste contemporain de 'street art', actif depuis les années 90.", { 0 } },
        { 0, "Quel métal précieux est mesuré en 'carats' pour évaluer sa pureté ?", "text", "moyen", {}, -1, "Or", "L'or est souvent évalué en carats, où 24 carats est l'or pur.", { 0 } },
        { 0, "Combien de temps faut-il à la lumière du Soleil pour atteindre la Terre ?", "qcm", "moyen", { "Environ 8 minutes", "Environ 8 secondes", "Environ 1 heure", "Environ 1 jour" }, 0, "", "La lumière du Soleil voyage à 300 000 km/s et met environ 8 minutes à parcourir la distance.", { 0 } },
        { 0, "L'Australie est à la fois un pays et un continent", "boolean", "moyen", {}, 0, "", "L'Océanie est le continent, mais l'Australie est un des rares pays à couvrir l'intégralité d'une plaque continentale.", { 0 } },
        { 0, "Quel est le nom du plus long fleuve du monde ?", "text", "moyen", {}, -1, "Nil", "Le Nil (ou l'Amazone selon les mesures) est traditionnellement considéré comme le plus long.", { 0 } },

        // =====================================================================================================
        // CULTURE GÉNÉRALE - Difficile (20 Questions) - ID { 0 }
        // =====================================================================================================
        { 0, "Quel terme grec désigne la peur des espaces ouverts ?", "text", "difficile", {}, -1, "Agoraphobie", "L'agoraphobie est l'anxiété liée aux lieux ou situations d'où l'évasion pourrait être difficile.", { 0 } },
        { 0, "Quel philosophe grec est le fondateur de l'Académie d'Athènes ?", "qcm", "difficile", { "Platon", "Aristote", "Socrate", "Pythagore" }, 0, "", "Platon a fondé l'Académie, une des premières institutions d'enseignement supérieur.", { 0 } },
        { 0, "Le 'Traité de Westphalie' (1648) est un événement fondamental dans l'histoire des relations internationales", "boolean", "difficile", {}, 0, "", "Ce traité est souvent considéré comme le point de départ du système des États-nations souverains.", { 0 } },
        { 0, "Quel est le nombre maximum de pièces qu'un joueur peut avoir sur l'échiquier aux échecs, y compris les pions, au début de la partie ?", "qcm", "difficile", { "16", "32", "18", "24" }, 0, "", "Chaque joueur commence avec 16 pièces : 8 pions, 2 tours, 2 cavaliers, 2 fous, 1 dame, 1 roi.", { 0 } },
        { 0, "Dans quelle ville se déroule le festival de cinéma le plus célèbre d'Allemagne ?", "text", "difficile", {}, -1, "Berlin", "La Berlinale est l'un des plus grands festivals de cinéma au monde.", { 0 } },
        { 0, "Quel empereur romain a légalisé le christianisme ?", "qcm", "difficile", { "Constantin Ier", "Néron", "Auguste", "Dioclétien" }, 0, "", "Constantin Ier a promulgué l'Édit de Milan en 313, légalisant le christianisme.", { 0 } },
        { 0, "L'œuvre 'Guernica' de Picasso dépeint un bombardement de la Première Guerre mondiale", "boolean", "difficile", {}, 1, "", "Guernica dénonce le bombardement de la ville basque de Guernica pendant la Guerre d'Espagne (1937).", { 0 } },
        { 0, "Quel pays est l'inventeur du jeu d'échecs ?", "text", "difficile", {}, -1, "Inde", "Le jeu d'échecs est dérivé du chaturanga, joué en Inde au VIe siècle.", { 0 } },
        { 0, "Qui a popularisé le terme 'la main invisible' pour décrire l'autorégulation des marchés ?", "qcm", "difficile", { "Adam Smith", "Karl Marx", "John Maynard Keynes", "Milton Friedman" }, 0, "", "Le concept est au cœur de l'économie classique libérale d'Adam Smith (Recherches sur la nature et les causes de la richesse des nations).", { 0 } },
        { 0, "Quel est le nom de l'architecte qui a conçu la Sagrada Familia à Barcelone ?", "text", "difficile", {}, -1, "Antoni Gaudí", "Gaudí est l'architecte principal de cette basilique inachevée.", { 0 } },
        { 0, "Le terme 'décimal' vient du latin 'decem' qui signifie 'dix'", "boolean", "difficile", {}, 0, "", "Le système décimal est basé sur le chiffre 10.", { 0 } },
        { 0, "Dans la mythologie grecque, qui est le dieu du vin et de l'ivresse ?", "qcm", "difficile", { "Dionysos", "Apollon", "Hermès", "Arès" }, 0, "", "Dionysos est le dieu de la vigne, du vin et de la folie religieuse.", { 0 } },
        { 0, "Quel roman est l'unique œuvre publiée par Emily Brontë ?", "text", "difficile", {}, -1, "Les Hauts de Hurlevent", "Publié en 1847, c'est le seul roman d'Emily Brontë.", { 0 } },
        { 0, "Quel philosophe est l'auteur de la célèbre maxime 'Je pense, donc je suis' ?", "text", "difficile", {}, -1, "Descartes", "René Descartes l'a exprimée dans son 'Discours de la méthode'.", { 0 } },
        { 0, "La 'Cité Interdite' se trouve à Tokyo, au Japon", "boolean", "difficile", {}, 1, "", "La Cité Interdite est un ancien palais impérial situé à Pékin, en Chine.", { 0 } },
        { 0, "Dans quelle ville se situe le siège social de l'ONU ?", "qcm", "difficile", { "New York", "Genève", "La Haye", "Vienne" }, 0, "", "Le siège principal de l'Organisation des Nations Unies est à New York.", { 0 } },
        { 0, "Quel était le nom de plume de l'écrivain français François-Marie Arouet ?", "text", "difficile", {}, -1, "Voltaire", "Voltaire était un célèbre écrivain et philosophe des Lumières.", { 0 } },
        { 0, "La 'doctrine Monroe' (1823) est une politique étrangère américaine visant l'intervention en Europe", "boolean", "difficile", {}, 1, "", "La doctrine Monroe visait à empêcher l'intervention européenne dans les affaires des Amériques.", { 0 } },
        { 0, "Quel pays a pour devise nationale 'Liberté, Égalité, Fraternité' ?", "text", "difficile", {}, -1, "France", "Cette devise est issue de la Révolution française.", { 0 } },
        { 0, "Quel art martial est originaire du Brésil ?", "qcm", "difficile", { "Capoeira", "Judo", "Karaté", "Taekwondo" }, 0, "", "La Capoeira est un art martial afro-brésilien qui mélange combat, danse et musique.", { 0 } },

        // =====================================================================================================
        // HISTOIRE - Facile (20 Questions) - ID { 2 }
        // =====================================================================================================
        { 0, "En quelle année a commencé la Première Guerre mondiale ?", "qcm", "facile", { "1914", "1918", "1939", "1945" }, 0, "", "La Première Guerre mondiale a débuté avec l'assassinat de l'archiduc François-Ferdinand en 1914.", { 2 } },
        { 0, "Qui a découvert l'Amérique en 1492 ?", "text", "facile", {}, -1, "Christophe Colomb", "L'explorateur Christophe Colomb a atteint les Amériques en 1492.", { 2 } },
        { 0, "Napoléon Bonaparte était empereur de France", "boolean", "facile", {}, 0, "", "Napoléon fut empereur des Français de 1804 à 1815 (avec une brève interruption).", { 2 } },
        { 0, "La Révolution Française a eu lieu au XIXe siècle", "boolean", "facile", {}, 1, "", "La Révolution française a commencé en 1789, au XVIIIe siècle.", { 2 } },
        { 0, "Quel mur a divisé la ville de Berlin de 1961 à 1989 ?", "text", "facile", {}, -1, "Mur de Berlin", "Le Mur de Berlin séparait Berlin-Ouest de Berlin-Est et de l'Allemagne de l'Est.", { 2 } },
        { 0, "En quelle année la Seconde Guerre mondiale s'est-elle terminée ?", "qcm", "facile", { "1945", "1944", "1946", "1943" }, 0, "", "La guerre en Europe s'est terminée en mai 1945, et en Asie en septembre 1945.", { 2 } },
        { 0, "Quel empire a construit le Colisée de Rome ?", "qcm", "facile", { "Empire Romain", "Empire Grec", "Empire Égyptien", "Empire Perse" }, 0, "", "Le Colisée est le plus grand amphithéâtre jamais construit sous l'Empire Romain.", { 2 } },
        { 0, "La période de l'Antiquité se situe avant le Moyen Âge", "boolean", "facile", {}, 0, "", "L'Antiquité est généralement considérée comme se terminant avec la chute de l'Empire Romain d'Occident en 476 après J.-C.", { 2 } },
        { 0, "Qui a été le premier président des États-Unis ?", "text", "facile", {}, -1, "George Washington", "George Washington a été en fonction de 1789 à 1797.", { 2 } },
        { 0, "Quel événement marque traditionnellement la fin du Moyen Âge en Europe ?", "qcm", "facile", { "La découverte de l'Amérique (1492)", "La chute de l'Empire Romain (476)", "Le début de la Révolution Française (1789)", "La Réforme Protestante (1517)" }, 0, "", "La découverte de l'Amérique par Colomb est un point de repère commun pour la fin du Moyen Âge.", { 2 } },
        { 0, "Quel pays a été gouverné par les Tsars ?", "text", "facile", {}, -1, "Russie", "Les Tsars étaient les monarques de la Russie impériale.", { 2 } },
        { 0, "Le Titanic a coulé en 1912", "boolean", "facile", {}, 0, "", "Le célèbre paquebot a fait naufrage dans l'Atlantique Nord en avril 1912.", { 2 } },
        { 0, "Qui est le chef militaire des Carthaginois qui a traversé les Alpes avec des éléphants ?", "text", "facile", {}, -1, "Hannibal Barca", "Hannibal est célèbre pour cette prouesse lors de la deuxième guerre punique.", { 2 } },
        { 0, "La période de la Renaissance a eu lieu après la Seconde Guerre mondiale", "boolean", "facile", {}, 1, "", "La Renaissance a eu lieu entre le XIVe et le XVIe siècle, bien avant les guerres mondiales.", { 2 } },
        { 0, "Dans quelle ville sainte se trouvent la Kaaba et la Grande Mosquée ?", "text", "facile", {}, -1, "La Mecque", "La Mecque est la ville la plus sainte de l'Islam, en Arabie Saoudite.", { 2 } },
        { 0, "Quel célèbre dictateur était le chef de l'Allemagne nazie ?", "qcm", "facile", { "Adolf Hitler", "Benito Mussolini", "Joseph Staline", "Francisco Franco" }, 0, "", "Adolf Hitler a dirigé l'Allemagne de 1933 à 1945.", { 2 } },
        { 0, "Quelle était l'ancienne capitale de l'Empire Ottoman ?", "text", "facile", {}, -1, "Istanbul (ou Constantinople)", "Constantinople est devenue Istanbul après la conquête ottomane en 1453.", { 2 } },
        { 0, "La Déclaration d'Indépendance des États-Unis a été signée en 1776", "boolean", "facile", {}, 0, "", "Ce document a proclamé l'indépendance des treize colonies vis-à-vis du Royaume de Grande-Bretagne.", { 2 } },
        { 0, "Quel nom est donné aux guerres entre Rome et Carthage ?", "text", "facile", {}, -1, "Guerres puniques", "Ces guerres ont eu lieu entre 264 et 146 av. J.-C.", { 2 } },
        { 0, "Quelle civilisation a inventé la roue ?", "qcm", "facile", { "Sumériens", "Égyptiens", "Grecs", "Chinois" }, 0, "", "Les Sumériens, en Mésopotamie, sont considérés comme les inventeurs de la roue.", { 2 } },

        // =====================================================================================================
        // HISTOIRE - Moyen (20 Questions) - ID { 2 }
        // =====================================================================================================
        { 0, "Quel événement historique a eu lieu en 1789 ?", "text", "moyen", {}, -1, "Révolution française", "L'année 1789 est marquée par la prise de la Bastille et le début de la Révolution.", { 2 } },
        { 0, "Quelle dynastie a construit la Grande Muraille de Chine ?", "qcm", "moyen", { "Qin", "Han", "Ming", "Zhou" }, 0, "", "La dynastie Qin est traditionnellement associée à la construction initiale de la Grande Muraille.", { 2 } },
        { 0, "Jules César était un empereur romain", "boolean", "moyen", {}, 1, "", "César était un dictateur et général, le premier empereur fut Auguste.", { 2 } },
        { 0, "Quel était le nom du navire utilisé par Charles Darwin lors de son voyage fondateur pour ses recherches sur l'évolution ?", "text", "moyen", {}, -1, "HMS Beagle", "Le voyage à bord du Beagle a duré de 1831 à 1836.", { 2 } },
        { 0, "Qui a dirigé la campagne non-violente pour l'indépendance de l'Inde ?", "qcm", "moyen", { "Mahatma Gandhi", "Jawaharlal Nehru", "Indira Gandhi", "Muhammad Ali Jinnah" }, 0, "", "Mahatma Gandhi est le leader emblématique de la résistance non-violente.", { 2 } },
        { 0, "L'Âge d'or d'Athènes a eu lieu après les guerres du Péloponnèse", "boolean", "moyen", {}, 1, "", "L'Âge d'or a eu lieu avant (le Ve siècle av. J.-C.), et les guerres du Péloponnèse ont conduit à son déclin.", { 2 } },
        { 0, "Quel célèbre philosophe a été l'élève d'Alexandre le Grand ?", "text", "moyen", {}, -1, "Aristote", "Aristote a été le précepteur d'Alexandre le Grand.", { 2 } },
        { 0, "Quel nom porte la période de tension politique et idéologique entre les États-Unis et l'URSS après 1945 ?", "qcm", "moyen", { "Guerre Froide", "Guerre de Corée", "Guerre du Vietnam", "Crise de Suez" }, 0, "", "La Guerre Froide a duré de 1947 à 1991.", { 2 } },
        { 0, "La 'Magna Carta' a été signée par le roi Jean d'Angleterre en 1215", "boolean", "moyen", {}, 0, "", "Ce document a limité le pouvoir du monarque et garanti certains droits féodaux.", { 2 } },
        { 0, "Où se sont déroulés les célèbres procès des criminels de guerre nazis après la Seconde Guerre mondiale ?", "text", "moyen", {}, -1, "Nuremberg", "Les Procès de Nuremberg ont eu lieu de 1945 à 1946 en Allemagne.", { 2 } },
        { 0, "Quel mouvement de pensée a précédé la Révolution Française et a mis l'accent sur la raison et les droits individuels ?", "text", "moyen", {}, -1, "Les Lumières", "Le Siècle des Lumières a inspiré les principes de la Révolution.", { 2 } },
        { 0, "Qui était le chef de l'URSS au moment de la crise des missiles de Cuba en 1962 ?", "qcm", "moyen", { "Nikita Khrouchtchev", "Joseph Staline", "Léonid Brejnev", "Mikhaïl Gorbatchev" }, 0, "", "Khrouchtchev a dirigé l'Union Soviétique de 1953 à 1964.", { 2 } },
        { 0, "Le terme 'apartheid' désigne un système de ségrégation raciale en Afrique du Sud", "boolean", "moyen", {}, 0, "", "Ce système a été officiellement en place de 1948 à 1991.", { 2 } },
        { 0, "Quel empereur a été le premier à diviser l'Empire romain en deux parties (Occident et Orient) ?", "text", "moyen", {}, -1, "Dioclétien", "Dioclétien a institué la Tétrarchie à la fin du IIIe siècle, divisant l'Empire.", { 2 } },
        { 0, "Quel événement a déclenché l'entrée en guerre des États-Unis lors de la Seconde Guerre mondiale ?", "qcm", "moyen", { "Attaque de Pearl Harbor", "Invasion de la Pologne", "Bataille de Midway", "Jour J" }, 0, "", "L'attaque japonaise sur Pearl Harbor en décembre 1941 a forcé l'entrée en guerre des États-Unis.", { 2 } },
        { 0, "La loi du 'Habeas Corpus' (1679) garantit la liberté religieuse en Angleterre", "boolean", "moyen", {}, 1, "", "Elle garantit la liberté individuelle contre l'emprisonnement arbitraire.", { 2 } },
        { 0, "Quel nom donne-t-on à la période de l'histoire humaine avant l'invention de l'écriture ?", "text", "moyen", {}, -1, "Préhistoire", "La Préhistoire s'étend jusqu'à l'invention des premiers systèmes d'écriture.", { 2 } },
        { 0, "Où se situait la capitale de l'Empire byzantin ?", "qcm", "moyen", { "Constantinople", "Rome", "Alexandrie", "Athènes" }, 0, "", "Constantinople (aujourd'hui Istanbul) était la capitale de l'Empire romain d'Orient (byzantin).", { 2 } },
        { 0, "Les croisades étaient principalement menées pour établir de nouvelles routes commerciales en Asie", "boolean", "moyen", {}, 1, "", "Les croisades étaient des expéditions militaires et religieuses visant à reprendre la Terre Sainte.", { 2 } },
        { 0, "Qui a été le dernier roi de France avant la Révolution Française ?", "text", "moyen", {}, -1, "Louis XVI", "Louis XVI a été guillotiné en 1793.", { 2 } },

        // =====================================================================================================
        // HISTOIRE - Difficile (20 Questions) - ID { 2 }
        // =====================================================================================================
        { 0, "Quel pays a été le principal opposant de la Prusse lors de la guerre franco-allemande de 1870 ?", "qcm", "difficile", { "France", "Autriche-Hongrie", "Russie", "Royaume-Uni" }, 0, "", "Cette guerre est la principale cause de la chute du Second Empire français et de l'unification allemande.", { 2 } },
        { 0, "La 'Paix d'Augsbourg' (1555) a établi le principe de 'Cuius regio, eius religio' (tel prince, telle religion)", "boolean", "difficile", {}, 0, "", "Cette paix a mis fin temporairement aux conflits religieux dans le Saint-Empire romain germanique.", { 2 } },
        { 0, "Quel traité de 1919 a mis fin officiellement à la Première Guerre mondiale ?", "text", "difficile", {}, -1, "Traité de Versailles", "Le Traité de Versailles a été signé le 28 juin 1919 en France.", { 2 } },
        { 0, "Quel événement marque le début du schisme de l'Église orthodoxe (séparation avec l'Église catholique romaine) ?", "qcm", "difficile", { "Le Grand Schisme de 1054", "Le Concile de Nicée", "La Réforme Protestante", "La Chute de Constantinople" }, 0, "", "Le Grand Schisme d'Orient en 1054 est la rupture définitive entre Rome et Constantinople.", { 2 } },
        { 0, "Quelle était la capitale de l'Empire Aztèque ?", "text", "difficile", {}, -1, "Tenochtitlan", "Tenochtitlan était une cité impressionnante construite sur un lac (aujourd'hui Mexico).", { 2 } },
        { 0, "Qui était le chef militaire des forces alliées pendant la Seconde Guerre mondiale, puis président des États-Unis ?", "qcm", "difficile", { "Dwight D. Eisenhower", "Harry S. Truman", "Franklin D. Roosevelt", "George C. Marshall" }, 0, "", "Eisenhower était le commandant suprême des Forces Expéditionnaires Alliées en Europe.", { 2 } },
        { 0, "La période de la 'Terreur' pendant la Révolution française a été principalement dirigée par Danton", "boolean", "difficile", {}, 1, "", "C'est Maximilien de Robespierre qui a dominé le Comité de salut public pendant la Terreur.", { 2 } },
        { 0, "Quel philosophe anglais est l'auteur du 'Léviathan' (1651), posant les bases du contrat social ?", "text", "difficile", {}, -1, "Thomas Hobbes", "Le Léviathan explore la structure de la société et la légitimité du gouvernement.", { 2 } },
        { 0, "Quel nom porte la période de l'histoire japonaise (1603-1868) caractérisée par l'isolement et la domination des shoguns Tokugawa ?", "qcm", "difficile", { "Ère Edo", "Ère Meiji", "Ère Heian", "Ère Kamakura" }, 0, "", "L'Ère Edo est la période du Shogunat Tokugawa, avec Edo (Tokyo) comme capitale.", { 2 } },
        { 0, "Quel événement a marqué le début de l'effondrement de l'URSS ?", "text", "difficile", {}, -1, "Chute du mur de Berlin (1989)", "La chute du Mur symbolise l'affaiblissement du bloc de l'Est.", { 2 } },
        { 0, "La ville de Carthage était située dans l'actuelle Tunisie", "boolean", "difficile", {}, 0, "", "Carthage était une puissante cité punique en Afrique du Nord.", { 2 } },
        { 0, "Quel explorateur portugais est le premier à avoir accompli un tour du monde, bien qu'il soit mort aux Philippines ?", "qcm", "difficile", { "Ferdinand Magellan", "Vasco de Gama", "Jacques Cartier", "Amerigo Vespucci" }, 0, "", "Magellan a organisé l'expédition, mais son équipage a terminé le voyage après sa mort.", { 2 } },
        { 0, "Quel nom donne-t-on au système de castes hindoues, codifié dans la tradition Védique ?", "text", "difficile", {}, -1, "Varna", "Les Varnas (classes sociales) et les Jatis (groupes de naissance) forment le système de castes.", { 2 } },
        { 0, "La bataille de Lépante (1571) fut une victoire majeure de l'Empire ottoman sur les puissances européennes", "boolean", "difficile", {}, 1, "", "La Sainte Ligue (Espagne, Venise, États pontificaux) a vaincu la flotte ottomane.", { 2 } },
        { 0, "Quelle guerre fut la première à utiliser le napalm de manière significative ?", "text", "difficile", {}, -1, "Guerre de Corée", "Le napalm a été largement utilisé pendant la Guerre de Corée (1950-1953) puis au Vietnam.", { 2 } },
        { 0, "Quel roi de France fut surnommé 'Le Roi Soleil' ?", "qcm", "difficile", { "Louis XIV", "Louis XIII", "Henri IV", "François Ier" }, 0, "", "Louis XIV est célèbre pour avoir centralisé le pouvoir à Versailles.", { 2 } },
        { 0, "Le terme 'Pax Romana' désigne une période de paix et de prospérité sous l'Empire romain", "boolean", "difficile", {}, 0, "", "La Pax Romana (27 av. J.-C. à 180 ap. J.-C.) fut une période de stabilité relative.", { 2 } },
        { 0, "Quel chef de guerre mongol est célèbre pour avoir créé le plus grand empire terrestre contigu de l'histoire ?", "text", "difficile", {}, -1, "Gengis Khan", "Gengis Khan (Temüjin) a unifié les tribus mongoles au début du XIIIe siècle.", { 2 } },
        { 0, "Quel était le nom de l'organisation politique des ouvriers dirigée par Lénine lors de la Révolution Russe de 1917 ?", "qcm", "difficile", { "Bolcheviks", "Mencheviks", "Socialistes-Révolutionnaires", "Cadets" }, 0, "", "Les Bolcheviks (majoritaires) ont pris le pouvoir lors de la Révolution d'Octobre.", { 2 } },
        { 0, "Quel événement déclenche la 'Crise des missiles' de Cuba ?", "text", "difficile", {}, -1, "Découverte de rampes de lancement de missiles soviétiques à Cuba", "La crise a débuté par la découverte de sites de missiles nucléaires par des avions espions américains.", { 2 } },

        // =====================================================================================================
        // SCIENCES - Facile (20 Questions) - ID { 3 }
        // =====================================================================================================
        { 0, "Quelle est la formule chimique de l'eau ?", "text", "facile", {}, -1, "H2O", "H2O est composée de deux atomes d'hydrogène et un atome d'oxygène.", { 3 } },
        { 0, "La Terre tourne autour du Soleil", "boolean", "facile", {}, 0, "", "La Terre effectue sa révolution autour du Soleil en environ 365,25 jours.", { 3 } },
        { 0, "Quel est le plus petit composant d'un élément chimique qui conserve les propriétés de cet élément ?", "qcm", "facile", { "Atome", "Molécule", "Proton", "Neutron" }, 0, "", "L'atome est l'unité de base de la matière.", { 3 } },
        { 0, "Quel gaz les plantes absorbent-elles pour la photosynthèse ?", "text", "facile", {}, -1, "Dioxyde de carbone", "Elles utilisent le CO2 de l'atmosphère pour produire leur nourriture et de l'oxygène.", { 3 } },
        { 0, "Quel est l'organe qui pompe le sang dans le corps humain ?", "qcm", "facile", { "Cœur", "Poumon", "Foie", "Estomac" }, 0, "", "Le cœur est un muscle qui assure la circulation sanguine.", { 3 } },
        { 0, "Combien de planètes compte le système solaire (depuis 2006) ?", "qcm", "facile", { "8", "9", "7", "10" }, 0, "", "Pluton ayant été déclassée en planète naine, il reste 8 planètes.", { 3 } },
        { 0, "Un aimant attire les objets en bois", "boolean", "facile", {}, 1, "", "Les aimants n'attirent que les matériaux ferromagnétiques comme le fer.", { 3 } },
        { 0, "L'unité de mesure de la force est le Newton", "boolean", "facile", {}, 0, "", "Le Newton (N) est l'unité de force dans le Système international.", { 3 } },
        { 0, "Quel est le nom de la force qui nous maintient au sol ?", "text", "facile", {}, -1, "Gravité", "La gravité est l'attraction mutuelle entre deux masses.", { 3 } },
        { 0, "Quel est le seul satellite naturel de la Terre ?", "text", "facile", {}, -1, "Lune", "La Lune tourne autour de la Terre à une distance moyenne d'environ 384 400 km.", { 3 } },
        { 0, "La lumière voyage plus vite que le son", "boolean", "facile", {}, 0, "", "C'est pourquoi on voit l'éclair avant d'entendre le tonnerre.", { 3 } },
        { 0, "Quel est le point d'ébullition de l'eau en degrés Fahrenheit ?", "qcm", "facile", { "212 °F", "100 °F", "32 °F", "0 °F" }, 0, "", "L'eau bout à 100 °C, soit 212 °F.", { 3 } },
        { 0, "Quel nom donne-t-on au changement d'état de l'eau de liquide à gaz ?", "text", "facile", {}, -1, "Vaporisation (ou Évaporation)", "La vaporisation est le passage de l'état liquide à l'état gazeux.", { 3 } },
        { 0, "Les mammifères sont des animaux à sang froid", "boolean", "facile", {}, 1, "", "Les mammifères sont à sang chaud (homéothermes).", { 3 } },
        { 0, "Quelle est la science qui étudie les étoiles et l'univers ?", "text", "facile", {}, -1, "Astronomie", "L'astronomie étudie les corps célestes et les phénomènes cosmiques.", { 3 } },
        { 0, "Quel type de cellule est la plus petite unité structurelle et fonctionnelle du vivant ?", "qcm", "facile", { "Cellule", "Organe", "Tissu", "Molécule" }, 0, "", "La cellule est la brique de base de la vie.", { 3 } },
        { 0, "Quel est le pH d'une substance neutre (comme l'eau pure) ?", "qcm", "facile", { "7", "0", "14", "10" }, 0, "", "Un pH de 7 indique la neutralité; en dessous, c'est acide; au-dessus, c'est basique.", { 3 } },
        { 0, "L'ADN est un acide nucléique porteur de l'information génétique", "boolean", "facile", {}, 0, "", "L'ADN (acide désoxyribonucléique) est le support de l'hérédité.", { 3 } },
        { 0, "Quelle est la couleur de la peau qui a le plus de mélanine (pigment) ?", "text", "facile", {}, -1, "Noire", "La mélanine est le pigment qui protège la peau contre les rayons UV.", { 3 } },
        { 0, "Quel gaz produit par la respiration des humains est essentiel pour les plantes ?", "qcm", "facile", { "Dioxyde de carbone", "Oxygène", "Azote", "Méthane" }, 0, "", "Le CO2 que nous rejetons est utilisé par les plantes.", { 3 } },

        // =====================================================================================================
        // SCIENCES - Moyen (20 Questions) - ID { 3 }
        // =====================================================================================================
        { 0, "Quelle est la vitesse de la lumière dans le vide (environ) ?", "qcm", "moyen", { "300 000 km/s", "150 000 km/s", "500 000 km/s", "200 000 km/s" }, 0, "", "La lumière se propage à environ 299 792 km/s, soit environ 300 000 km/s.", { 3 } },
        { 0, "Qui est considéré comme le père de la théorie de la relativité ?", "qcm", "moyen", { "Albert Einstein", "Isaac Newton", "Niels Bohr", "Galilée" }, 0, "", "Albert Einstein a formulé la théorie de la relativité restreinte et générale.", { 3 } },
        { 0, "Quelle est la principale fonction des mitochondries dans la cellule ?", "qcm", "moyen", { "Production d'énergie (ATP)", "Synthèse des protéines", "Stockage des déchets", "Contrôle de la division cellulaire" }, 0, "", "Les mitochondries sont la centrale énergétique de la cellule (respiration cellulaire).", { 3 } },
        { 0, "La masse d'un objet dépend de sa position dans l'univers", "boolean", "moyen", {}, 1, "", "La masse est une propriété intrinsèque, c'est le poids qui dépend de la gravité (donc de la position).", { 3 } },
        { 0, "Quel est le nom du scientifique qui a découvert la pénicilline ?", "text", "moyen", {}, -1, "Alexander Fleming", "Fleming a découvert cet antibiotique majeur en 1928.", { 3 } },
        { 0, "Quel élément chimique est le composant principal du diamant ?", "text", "moyen", {}, -1, "Carbone", "Le diamant est un allotrope (forme cristalline) du carbone pur.", { 3 } },
        { 0, "Quel type de réaction chimique libère de l'énergie sous forme de chaleur ou de lumière ?", "qcm", "moyen", { "Exothermique", "Endothermique", "Catalytique", "Isothermique" }, 0, "", "Une réaction exothermique dégage de l'énergie thermique.", { 3 } },
        { 0, "Le sang humain circule dans un système ouvert", "boolean", "moyen", {}, 1, "", "Le système circulatoire humain est fermé (le sang reste dans les vaisseaux).", { 3 } },
        { 0, "Qu'est-ce que l'unité de mesure 'Joule' mesure ?", "qcm", "moyen", { "Énergie", "Puissance", "Force", "Pression" }, 0, "", "Le Joule (J) est l'unité d'énergie ou de travail.", { 3 } },
        { 0, "Quel est le nom de la couche de l'atmosphère terrestre qui contient l'ozone protégeant des UV ?", "text", "moyen", {}, -1, "Stratosphère", "La couche d'ozone se situe principalement dans la stratosphère.", { 3 } },
        { 0, "Quel est le phénomène physique qui fait dévier la lumière lorsqu'elle passe d'un milieu à un autre (ex : air à eau) ?", "text", "moyen", {}, -1, "Réfraction", "La réfraction est le changement de direction de l'onde lumineuse.", { 3 } },
        { 0, "La théorie de la tectonique des plaques explique le mouvement des continents", "boolean", "moyen", {}, 0, "", "Cette théorie explique la formation des montagnes, volcans et séismes.", { 3 } },
        { 0, "Quel est l'organe humain responsable de la détoxification du sang et de la production de la bile ?", "text", "moyen", {}, -1, "Foie", "Le foie est l'une des glandes les plus importantes du corps.", { 3 } },
        { 0, "Quel nom donne-t-on aux organismes qui produisent leur propre nourriture par photosynthèse ?", "qcm", "moyen", { "Autotrophes", "Hétérotrophes", "Chimiotrophes", "Saprophytes" }, 0, "", "Les autotrophes (comme les plantes) n'ont pas besoin de consommer d'autres organismes.", { 3 } },
        { 0, "Quelle partie de l'œil est responsable de la mise au point de l'image sur la rétine ?", "text", "moyen", {}, -1, "Cristallin", "Le cristallin (avec la cornée) ajuste la focale pour la netteté.", { 3 } },
        { 0, "Quelle loi stipule que l'énergie ne peut être ni créée ni détruite, seulement transformée ?", "qcm", "moyen", { "Première loi de la thermodynamique", "Loi de la conservation de la masse", "Loi de la gravitation universelle", "Loi d'Ohm" }, 0, "", "C'est le principe de la conservation de l'énergie.", { 3 } },
        { 0, "Le fer (Fe) est le métal le plus lourd", "boolean", "moyen", {}, 1, "", "L'osmium (Os) est le métal le plus dense (lourd au volume).", { 3 } },
        { 0, "Quel est le nom de la principale hormone qui régule le taux de sucre (glucose) dans le sang ?", "text", "moyen", {}, -1, "Insuline", "L'insuline est produite par le pancréas.", { 3 } },
        { 0, "Le son ne peut pas se propager dans le vide", "boolean", "moyen", {}, 0, "", "Le son est une onde mécanique et a besoin d'un milieu matériel pour se propager.", { 3 } },
        { 0, "Quelle est la température du zéro absolu en degrés Celsius ?", "qcm", "moyen", { "-273,15 °C", "0 °C", "-100 °C", "-459,67 °C" }, 0, "", "Le zéro absolu est la température la plus basse possible (-273,15 °C ou 0 Kelvin).", { 3 } },

        // =====================================================================================================
        // SCIENCES - Difficile (20 Questions) - ID { 3 }
        // =====================================================================================================
        { 0, "Quel est le nom de l'effet par lequel le mouvement d'un objet en rotation est dévié par la rotation de la Terre ?", "text", "difficile", {}, -1, "Force de Coriolis", "La force de Coriolis est responsable de la déviation des vents et des courants océaniques.", { 3 } },
        { 0, "Quel est le nom du plus petit os du corps humain ?", "qcm", "difficile", { "Étrier", "Marteau", "Enclume", "Sternum" }, 0, "", "L'étrier est situé dans l'oreille moyenne.", { 3 } },
        { 0, "La loi d'Ohm stipule que U = R/I", "boolean", "difficile", {}, 1, "", "La loi d'Ohm est U = R * I (Tension = Résistance * Courant).", { 3 } },
        { 0, "Quel type de liaison chimique implique le partage d'électrons entre atomes ?", "qcm", "difficile", { "Liaison covalente", "Liaison ionique", "Liaison métallique", "Liaison hydrogène" }, 0, "", "La liaison covalente est la force qui unit les atomes au sein d'une molécule.", { 3 } },
        { 0, "Quel est le principal gaz à effet de serre dans l'atmosphère terrestre ?", "text", "difficile", {}, -1, "Vapeur d'eau", "Bien que le CO2 soit le plus médiatisé, la vapeur d'eau (H2O) contribue le plus à l'effet de serre naturel.", { 3 } },
        { 0, "Quel physicien a formulé les trois lois du mouvement et la loi de la gravitation universelle ?", "text", "difficile", {}, -1, "Isaac Newton", "Newton a publié ces lois dans son ouvrage 'Philosophiæ Naturalis Principia Mathematica'.", { 3 } },
        { 0, "Un photon est une particule élémentaire porteuse de la force gravitationnelle", "boolean", "difficile", {}, 1, "", "Le photon est le quantum de lumière et porte la force électromagnétique. Le graviton (hypothétique) porte la gravité.", { 3 } },
        { 0, "Quel processus cellulaire est responsable de la création de quatre cellules haploïdes à partir d'une cellule diploïde ?", "text", "difficile", {}, -1, "Méiose", "La méiose est essentielle pour la reproduction sexuée, car elle produit des gamètes.", { 3 } },
        { 0, "Quel est le nombre d'Avogadro ?", "qcm", "difficile", { "6.022 x 10^23", "6.626 x 10^-34", "3.00 x 10^8", "1.602 x 10^-19" }, 0, "", "C'est le nombre d'entités élémentaires dans une mole (unité de quantité de matière).", { 3 } },
        { 0, "Quelle est la plus grande glande du corps humain ?", "text", "difficile", {}, -1, "Foie", "Le foie est la plus grande glande et le plus grand organe après la peau.", { 3 } },
        { 0, "Quelle est la principale source d'énergie d'une étoile comme le Soleil ?", "qcm", "difficile", { "Fusion nucléaire", "Fission nucléaire", "Combustion chimique", "Radioactivité" }, 0, "", "Le Soleil fusionne des atomes d'hydrogène en hélium.", { 3 } },
        { 0, "L'effet Doppler-Fizeau ne s'applique qu'aux ondes sonores", "boolean", "difficile", {}, 1, "", "Il s'applique à toutes les ondes, y compris électromagnétiques (lumière).", { 3 } },
        { 0, "Quel type de roche se forme par le refroidissement et la solidification du magma ou de la lave ?", "text", "difficile", {}, -1, "Roches ignées (ou magmatiques)", "Les roches ignées sont le produit d'un refroidissement (ex : granite, basalte).", { 3 } },
        { 0, "Quel est l'élément qui a pour symbole chimique 'Au' ?", "text", "difficile", {}, -1, "Or", "Le symbole 'Au' vient du latin 'Aurum'.", { 3 } },
        { 0, "Quel est l'état d'énergie le plus bas et le plus stable d'un système quantique ou d'un atome ?", "qcm", "difficile", { "État fondamental", "État excité", "Niveau de Fermi", "Orbital" }, 0, "", "L'état fondamental est l'état de référence d'énergie minimale.", { 3 } },
        { 0, "La théorie de la Panspermie suggère que la vie est apparue sur Terre par des processus chimiques aléatoires", "boolean", "difficile", {}, 1, "", "La Panspermie est l'hypothèse que la vie est arrivée de l'espace sur des météorites.", { 3 } },
        { 0, "Quel est le nom de l'équation célèbre d'Einstein liant l'énergie et la masse ?", "text", "difficile", {}, -1, "E=mc²", "Cette formule montre que la masse et l'énergie sont interchangeables.", { 3 } },
        { 0, "Quelle est la formule chimique du sel de table (chlorure de sodium) ?", "qcm", "difficile", { "NaCl", "KCl", "CaCl2", "H2SO4" }, 0, "", "Le sel est une liaison ionique entre le sodium (Na) et le chlore (Cl).", { 3 } },
        { 0, "Les 'prions' sont des agents infectieux qui ne contiennent pas d'acide nucléique (ADN ou ARN)", "boolean", "difficile", {}, 0, "", "Les prions sont des protéines mal repliées responsables de maladies neurologiques.", { 3 } },
        { 0, "Quel est le nom de la principale enzyme responsable de la réplication de l'ADN ?", "text", "difficile", {}, -1, "ADN Polymérase", "L'ADN Polymérase catalyse l'assemblage des nucléotides.", { 3 } },
    };

    for (const auto& q : questions) {
        createQuestion(q);
    }

    std::cout << "[DB] " << questions.size() << " questions insérées" << std::endl;
    return true;
}

bool Database::createTheme(const std::string& name)
{
    const char* sql = "INSERT OR IGNORE INTO themes (name) VALUES (?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    bool success = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);

    return success;
}

bool Database::createQuestion(const Question& question)
{
    // Insérer la question
    const char* sql = "INSERT INTO questions (question, type, difficulty, correct_answer, correct_text, explanation) VALUES (?, ?, ?, ?, ?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, question.question.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, question.type.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, question.difficulty.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, question.correctAnswer);
    sqlite3_bind_text(stmt, 5, question.correctText.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, question.explanation.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) != SQLITE_DONE) {
        sqlite3_finalize(stmt);
        return false;
    }

    int questionId = sqlite3_last_insert_rowid(db);
    sqlite3_finalize(stmt);

    // Insérer les réponses (pour QCM)
    if (question.type == "qcm") {
        for (size_t i = 0; i < question.answers.size(); i++) {
            const char* sqlAns = "INSERT INTO answers (question_id, answer_text, answer_index) VALUES (?, ?, ?);";
            sqlite3_stmt* stmtAns;

            if (sqlite3_prepare_v2(db, sqlAns, -1, &stmtAns, nullptr) == SQLITE_OK) {
                sqlite3_bind_int(stmtAns, 1, questionId);
                sqlite3_bind_text(stmtAns, 2, question.answers[i].c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_int(stmtAns, 3, i);
                sqlite3_step(stmtAns);
                sqlite3_finalize(stmtAns);
            }
        }
    }

    // Lier aux thèmes
    for (int themeId : question.themeIds) {
        const char* sqlTheme = "INSERT INTO question_themes (question_id, theme_id) VALUES (?, ?);";
        sqlite3_stmt* stmtTheme;

        if (sqlite3_prepare_v2(db, sqlTheme, -1, &stmtTheme, nullptr) == SQLITE_OK) {
            sqlite3_bind_int(stmtTheme, 1, questionId);
            sqlite3_bind_int(stmtTheme, 2, themeId);
            sqlite3_step(stmtTheme);
            sqlite3_finalize(stmtTheme);
        }
    }

    return true;
}

std::vector<Theme> Database::getThemes()
{
    std::vector<Theme> themes;
    const char* sql = "SELECT id, name FROM themes ORDER BY id;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return themes;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Theme theme;
        theme.id = sqlite3_column_int(stmt, 0);
        theme.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        themes.push_back(theme);
    }

    sqlite3_finalize(stmt);
    return themes;
}

std::vector<Question> Database::getQuestionsByThemesAndDifficulty(
    const std::vector<int>& themeIds,
    const std::string& difficulty,
    int count)
{

    std::vector<Question> questions;

    // Construire la requête SQL avec placeholders
    std::stringstream ss;
    ss << "SELECT DISTINCT q.id, q.question, q.type, q.difficulty, q.correct_answer, q.correct_text, q.explanation "
       << "FROM questions q "
       << "JOIN question_themes qt ON q.id = qt.question_id "
       << "WHERE q.difficulty = ? AND qt.theme_id IN (";

    for (size_t i = 0; i < themeIds.size(); i++) {
        ss << "?";
        if (i < themeIds.size() - 1)
            ss << ",";
    }
    ss << ");";

    std::string sql = ss.str();
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) {
        return questions;
    }

    // Bind parameters
    sqlite3_bind_text(stmt, 1, difficulty.c_str(), -1, SQLITE_TRANSIENT);
    for (size_t i = 0; i < themeIds.size(); i++) {
        sqlite3_bind_int(stmt, i + 2, themeIds[i]);
    }

    // Récupérer toutes les questions
    std::vector<Question> allQuestions;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Question q;
        q.id = sqlite3_column_int(stmt, 0);
        q.question = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        q.type = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        q.difficulty = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        q.correctAnswer = sqlite3_column_int(stmt, 4);
        if (sqlite3_column_text(stmt, 5)) {
            q.correctText = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        }
        if (sqlite3_column_text(stmt, 6)) {
            q.explanation = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
        }

        // Récupérer les réponses si QCM
        if (q.type == "qcm") {
            const char* sqlAns = "SELECT answer_text FROM answers WHERE question_id = ? ORDER BY answer_index;";
            sqlite3_stmt* stmtAns;
            if (sqlite3_prepare_v2(db, sqlAns, -1, &stmtAns, nullptr) == SQLITE_OK) {
                sqlite3_bind_int(stmtAns, 1, q.id);
                while (sqlite3_step(stmtAns) == SQLITE_ROW) {
                    q.answers.push_back(reinterpret_cast<const char*>(sqlite3_column_text(stmtAns, 0)));
                }
                sqlite3_finalize(stmtAns);
            }
        }

        allQuestions.push_back(q);
    }

    sqlite3_finalize(stmt);

    // Mélanger et prendre 'count' questions
    if (!allQuestions.empty()) {
        std::random_device rd;
        std::mt19937 g(rd());
        std::shuffle(allQuestions.begin(), allQuestions.end(), g);

        int numToTake = std::min(count, static_cast<int>(allQuestions.size()));
        questions.assign(allQuestions.begin(), allQuestions.begin() + numToTake);
    }

    return questions;
}

bool Database::createPlayer(const std::string& pseudo, const std::string& password)
{
    if (playerExists(pseudo)) {
        return false;
    }

    std::string hash = hashPassword(password);
    const char* sql = "INSERT INTO players (pseudo, password_hash) VALUES (?, ?);";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, pseudo.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, hash.c_str(), -1, SQLITE_TRANSIENT);

    bool success = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);

    return success;
}

bool Database::checkPlayerCredentials(const std::string& pseudo, const std::string& password, int& playerId)
{
    const char* sql = "SELECT id, password_hash FROM players WHERE pseudo = ?;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, pseudo.c_str(), -1, SQLITE_TRANSIENT);

    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        playerId = sqlite3_column_int(stmt, 0);
        std::string storedHash = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        found = verifyPassword(password, storedHash);
    }

    sqlite3_finalize(stmt);
    return found;
}

bool Database::playerExists(const std::string& pseudo)
{
    const char* sql = "SELECT COUNT(*) FROM players WHERE pseudo = ?;";
    sqlite3_stmt* stmt;

    if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
        return false;
    }

    sqlite3_bind_text(stmt, 1, pseudo.c_str(), -1, SQLITE_TRANSIENT);

    bool exists = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        exists = sqlite3_column_int(stmt, 0) > 0;
    }

    sqlite3_finalize(stmt);
    return exists;
}

std::string Database::hashPassword(const std::string& password)
{
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(reinterpret_cast<const unsigned char*>(password.c_str()), password.length(), hash);

    std::stringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    return ss.str();
}

bool Database::verifyPassword(const std::string& password, const std::string& hash)
{
    return hashPassword(password) == hash;
}