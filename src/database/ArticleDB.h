#ifndef ARTICLEDB_H
#define ARTICLEDB_H

#include <string>
#include <vector>
#include <memory>
#include <mysql/mysql.h>

struct Article {
    int id;
    int userId;
    std::string title;
    std::string content;
    std::string createdAt;
    std::string updatedAt;
    std::string authorName;
};

class ArticleDB {
public:
    bool init();
    bool createTable();
    
    bool addArticle(int userId, const std::string& title, const std::string& content);
    bool updateArticle(int id, const std::string& title, const std::string& content);
    bool deleteArticle(int id);
    Article* getArticleById(int id);
    std::vector<Article> getArticlesByUser(int userId, int limit = 10, int offset = 0);
    std::vector<Article> getAllArticles(int limit = 20, int offset = 0);
    
private:
    std::shared_ptr<MYSQL> getConnection();
    void executeQuery(const std::string& query);
    Article* rowToArticle(MYSQL_ROW row);
};

#endif