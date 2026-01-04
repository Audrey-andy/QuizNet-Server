#ifndef DATABASE_H
#define DATABASE_H

#include <memory>
#include <sqlite3.h>
#include <string>
#include <vector>

// Structures de données

// structure représentant un thème
struct Theme {
    int id;
    std::string name;
};

// structure représentant une question
struct Question {
    int id;
    std::string question;
    std::string type; // "qcm", "boolean", "text"
    std::string difficulty; // "facile", "moyen", "difficile"
    std::vector<std::string> answers; // Pour QCM
    int correctAnswer; // Index pour QCM/boolean
    std::string correctText; // Pour texte libre
    std::string explanation;
    std::vector<int> themeIds;
};

// structure représentant un compte joueur
struct PlayerAccount {
    int id;
    std::string pseudo;
    std::string passwordHash;
};

// Classe de gestion de la base de données
class Database {
public:
    Database(const std::string& dbPath);
    ~Database();

    bool initialize();

    // gestion des comptes
    bool createPlayer(const std::string& pseudo, const std::string& password);
    bool checkPlayerCredentials(const std::string& pseudo, const std::string& password, int& playerId);
    bool playerExists(const std::string& pseudo);

    // gestion des thèmes
    std::vector<Theme> getThemes();
    bool createTheme(const std::string& name);

    // gestion des questions
    std::vector<Question> getQuestionsByThemesAndDifficulty(
        const std::vector<int>& themeIds,
        const std::string& difficulty,
        int count);
    bool createQuestion(const Question& question);

    /*
     * vérifie si un mot de passe correspond à un hash
     * @param password : mot de passe en clair
     * @param hash : hash à vérifier
     * @return true si le mot de passe correspond au hash, false sinon
     */
private:
    sqlite3* db;
    std::string dbPath;

    bool createTables();
    bool insertDefaultData();
    std::string hashPassword(const std::string& password);
    bool verifyPassword(const std::string& password, const std::string& hash);
};

#endif // DATABASE_H