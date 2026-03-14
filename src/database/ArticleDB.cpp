#include "ArticleDB.h"
#include "ConnectionPool.h"
#include "../utils/Logger.h"
#include <sstream>

bool ArticleDB::init() {
    return createTable();
}

bool ArticleDB::createTable() {
    const char* sql = "CREATE TABLE IF NOT EXISTS articles ("
                      "id INT AUTO_INCREMENT PRIMARY KEY,"
                      "user_id INT NOT NULL,"
                      "title VARCHAR(255) NOT NULL,"
                      "content TEXT,"
                      "created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
                      "updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP,"
                      "FOREIGN KEY (user_id) REFERENCES users(id) ON DELETE CASCADE"
                      ") ENGINE=InnoDB DEFAULT CHARSET=utf8mb4";
    
    try {
        executeQuery(sql);
        LOG_INFO("Articles table created or already exists");
        return true;
    } catch (const std::exception& e) {
        LOG_ERROR(std::string("Failed to create articles table: ") + e.what());
        return false;
    }
}

std::shared_ptr<MYSQL> ArticleDB::getConnection() {
    return ConnectionPool::getInstance().getConnection();
}

void ArticleDB::executeQuery(const std::string& query) {
    auto conn = getConnection();
    if (!conn) {
        throw std::runtime_error("Failed to get database connection");
    }

    if (mysql_query(conn.get(), query.c_str())) {
        throw std::runtime_error(std::string("Query failed: ") + mysql_error(conn.get()));
    }
}

bool ArticleDB::addArticle(int userId, const std::string& title, const std::string& content) {
    auto conn = getConnection();
    if (!conn) return false;

    std::stringstream ss;
    ss << "INSERT INTO articles (user_id, title, content) VALUES ("
       << userId << ", '" << title << "', '" << content << "')";
    
    if (mysql_query(conn.get(), ss.str().c_str())) {
        LOG_ERROR(std::string("Failed to add article: ") + mysql_error(conn.get()));
        return false;
    }
    
    LOG_INFO("Article added successfully by user: " + std::to_string(userId));
    return true;
}

bool ArticleDB::updateArticle(int id, const std::string& title, const std::string& content) {
    auto conn = getConnection();
    if (!conn) return false;

    std::stringstream ss;
    ss << "UPDATE articles SET title = '" << title << "', content = '" << content 
       << "' WHERE id = " << id;
    
    if (mysql_query(conn.get(), ss.str().c_str())) {
        LOG_ERROR(std::string("Failed to update article: ") + mysql_error(conn.get()));
        return false;
    }
    
    LOG_INFO("Article updated successfully: id=" + std::to_string(id));
    return true;
}

bool ArticleDB::deleteArticle(int id) {
    auto conn = getConnection();
    if (!conn) return false;

    std::stringstream ss;
    ss << "DELETE FROM articles WHERE id = " << id;
    
    if (mysql_query(conn.get(), ss.str().c_str())) {
        LOG_ERROR(std::string("Failed to delete article: ") + mysql_error(conn.get()));
        return false;
    }
    
    LOG_INFO("Article deleted successfully: id=" + std::to_string(id));
    return true;
}

Article* ArticleDB::getArticleById(int id) {
    auto conn = getConnection();
    if (!conn) return nullptr;

    std::stringstream ss;
    ss << "SELECT a.*, u.username FROM articles a "
       << "LEFT JOIN users u ON a.user_id = u.id "
       << "WHERE a.id = " << id;
    
    if (mysql_query(conn.get(), ss.str().c_str())) {
        LOG_ERROR(std::string("Failed to get article: ") + mysql_error(conn.get()));
        return nullptr;
    }

    MYSQL_RES* result = mysql_store_result(conn.get());
    if (!result) return nullptr;

    Article* article = nullptr;
    if (MYSQL_ROW row = mysql_fetch_row(result)) {
        article = rowToArticle(row);
    }

    mysql_free_result(result);
    return article;
}

std::vector<Article> ArticleDB::getArticlesByUser(int userId, int limit, int offset) {
    std::vector<Article> articles;
    auto conn = getConnection();
    if (!conn) return articles;

    std::stringstream ss;
    ss << "SELECT a.*, u.username FROM articles a "
       << "LEFT JOIN users u ON a.user_id = u.id "
       << "WHERE a.user_id = " << userId
       << " ORDER BY a.created_at DESC LIMIT " << limit << " OFFSET " << offset;
    
    if (mysql_query(conn.get(), ss.str().c_str())) {
        LOG_ERROR(std::string("Failed to get user articles: ") + mysql_error(conn.get()));
        return articles;
    }

    MYSQL_RES* result = mysql_store_result(conn.get());
    if (!result) return articles;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result))) {
        articles.push_back(*rowToArticle(row));
    }

    mysql_free_result(result);
    return articles;
}

std::vector<Article> ArticleDB::getAllArticles(int limit, int offset) {
    std::vector<Article> articles;
    auto conn = getConnection();
    if (!conn) return articles;

    std::stringstream ss;
    ss << "SELECT a.*, u.username FROM articles a "
       << "LEFT JOIN users u ON a.user_id = u.id "
       << "ORDER BY a.created_at DESC LIMIT " << limit << " OFFSET " << offset;
    
    if (mysql_query(conn.get(), ss.str().c_str())) {
        LOG_ERROR(std::string("Failed to get all articles: ") + mysql_error(conn.get()));
        return articles;
    }

    MYSQL_RES* result = mysql_store_result(conn.get());
    if (!result) return articles;

    MYSQL_ROW row;
    while ((row = mysql_fetch_row(result))) {
        articles.push_back(*rowToArticle(row));
    }

    mysql_free_result(result);
    return articles;
}

Article* ArticleDB::rowToArticle(MYSQL_ROW row) {
    Article* article = new Article();
    article->id = std::stoi(row[0]);
    article->userId = std::stoi(row[1]);
    article->title = row[2];
    article->content = row[3] ? row[3] : "";
    article->createdAt = row[4] ? row[4] : "";
    article->updatedAt = row[5] ? row[5] : "";
    article->authorName = row[6] ? row[6] : "";
    return article;
}