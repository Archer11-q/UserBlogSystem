#ifndef USERDB_H
#define USERDB_H

#include <string>
#include <memory>
#include <mysql/mysql.h>

struct User {
    int id;
    std::string username;
    std::string password;
    std::string email;
    std::string createdAt;
};

class UserDB {
public:
    bool init();
    bool createTable();
    
    bool addUser(const std::string& username, const std::string& password, const std::string& email);
    User* getUserById(int id);
    User* getUserByUsername(const std::string& username);
    bool authenticateUser(const std::string& username, const std::string& password);
    bool updateUser(int id, const std::string& email);
    
private:
    std::shared_ptr<MYSQL> getConnection();
    void executeQuery(const std::string& query);
};

#endif