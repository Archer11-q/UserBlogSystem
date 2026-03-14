#include "UserDB.h"
#include "ConnectionPool.h"
#include "../utils/Logger.h"
#include <sstream>
#include <iomanip>

bool UserDB::init() {
    return createTable();
}

bool UserDB::createTable() {
    const char* sql = "CREATE TABLE IF NOT EXISTS users ("
                      "id INT AUTO_INCREMENT PRIMARY KEY,"
                      "username VARCHAR(50) UNIQUE NOT NULL,"
                      "password VARCHAR(255) NOT NULL,"
                      "email VARCHAR(100),"
                      "created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
                      ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4";
    
    try {
        executeQuery(sql);
        LOG_INFO("Users table created or already exists");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR(std::string("Failed to create users table: ") + e.what());
        return false;
    }
}

std::shared_ptr<MYSQL> UserDB::getConnection() {
    return ConnectionPool::getInstance().getConnection();
}

void UserDB::executeQuery(const std::string& query) {
    auto conn = getConnection();
    if (!conn) {
        throw std::runtime_error("Failed to get database connection");
    }

    if (mysql_query(conn.get(), query.c_str())) {
        throw std::runtime_error(std::string("Query failed: ") + mysql_error(conn.get()));
    }
}

bool UserDB::addUser(const std::string& username, const std::string& password, const std::string& email) {
    auto conn = getConnection();
    if (!conn) return false;

    std::stringstream ss;
    ss << "INSERT INTO users (username, password, email) VALUES ('"
       << username << "', '" << password << "', '" << email << "')";
    
    if (mysql_query(conn.get(), ss.str().c_str())) {
        LOG_ERROR(std::string("Failed to add user: ") + mysql_error(conn.get()));
        return false;
    }
    
    LOG_INFO("User added successfully: " + username);
    return true;
}

User* UserDB::getUserByUsername(const std::string& username) {
    auto conn = getConnection();
    if (!conn) return nullptr;

    std::stringstream ss;
    ss << "SELECT id, username, password, email, created_at FROM users WHERE username = '" << username << "'";
    
    if (mysql_query(conn.get(), ss.str().c_str())) {
        LOG_ERROR(std::string("Failed to get user: ") + mysql_error(conn.get()));
        return nullptr;
    }

    MYSQL_RES* result = mysql_store_result(conn.get());
    if (!result) return nullptr;

    User* user = nullptr;
    if (MYSQL_ROW row = mysql_fetch_row(result)) {
        user = new User();
        user->id = std::stoi(row[0]);
        user->username = row[1];
        user->password = row[2];
        user->email = row[3] ? row[3] : "";
        user->createdAt = row[4] ? row[4] : "";
    }

    mysql_free_result(result);
    return user;
}

bool UserDB::authenticateUser(const std::string& username, const std::string& password) {
    auto user = getUserByUsername(username);
    if (!user) return false;
    
    bool authenticated = (user->password == password);
    delete user;
    return authenticated;
}

bool UserDB::updateUser(int id, const std::string& email) {
    auto conn = getConnection();
    if (!conn) return false;

    std::stringstream ss;
    ss << "UPDATE users SET email = '" << email << "' WHERE id = " << id;
    
    if (mysql_query(conn.get(), ss.str().c_str())) {
        LOG_ERROR(std::string("Failed to update user: ") + mysql_error(conn.get()));
        return false;
    }
    
    LOG_INFO("User updated successfully: id=" + std::to_string(id));
    return true;
}

User* UserDB::getUserById(int id) {
    auto conn = getConnection();
    if (!conn) return nullptr;

    std::stringstream ss;
    ss << "SELECT id, username, password, email, created_at FROM users WHERE id = " << id;
    
    if (mysql_query(conn.get(), ss.str().c_str())) {
        LOG_ERROR(std::string("Failed to get user by id: ") + mysql_error(conn.get()));
        return nullptr;
    }

    MYSQL_RES* result = mysql_store_result(conn.get());
    if (!result) return nullptr;

    User* user = nullptr;
    if (MYSQL_ROW row = mysql_fetch_row(result)) {
        user = new User();
        user->id = std::stoi(row[0]);
        user->username = row[1];
        user->password = row[2];
        user->email = row[3] ? row[3] : "";
        user->createdAt = row[4] ? row[4] : "";
    }

    mysql_free_result(result);
    return user;
}
