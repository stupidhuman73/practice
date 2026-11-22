//服务器所用库
#include "httplib.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <windows.h>
#include <string>
//数据库所用库
#include "sqlite3.h"
//哈希加密所用库
#include <argon2.h>
#include <random>
//连接池所用库
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>
#include <vector>
//导入连接池与线程池
#include "SQlitePool.h"
#include "ThreadPool.h"
//导入使用线程池必须的future
#include <future>
//导入log
#include"logger.h"
//导入和用户操作有关的头文件
#include"userRoutes.h"
//导入和游戏有关的头文件
#include"GameRoutes.h"
//导入和管理员有关的头文件
#include"AdminRoutes.h"


//创建数据库
bool initDatabase();
//读取文件为字符串的函数
std::string read_file(const std::string& path);

//————————main函数————————
int main() {
    //创建数据库
    SetConsoleOutputCP(CP_UTF8);
    initDatabase();
    //创建连接池
    SQlitePool dbpool("data/users.db", 5);
    //创建线程池
    ThreadPool hashpool(2);

    //创建server对象
    httplib::Server svr;

    //和游戏有关的功能
    GameRoutes::GameFunc(svr, dbpool, hashpool);
    //与管理员有关的功能
    AdminRoutes::AdminFunc(svr, dbpool, hashpool);
    //与用户有关的所有功能
    UserRoutes::setup(svr, dbpool, hashpool);
    

    

    //启动服务器
    LOG_INFO("服务器启动，请访问 http://127.0.0.1:8090");
    svr.listen("0.0.0.0", 8090);  // 阻塞在这里，等顾客上门
    return 0;
}

//——————自建代码区——————
//创建数据库
bool initDatabase() 
{
    sqlite3* db;
    // 1. 打开（或创建）数据库文件 users.db 
    int rc = sqlite3_open("data/users.db", &db);
    //如果失败，则报错
    if (rc != SQLITE_OK) {
        LOG_ERROR("数据库打开失败");
        return false;
    }
    //2.预备建表用的sql语句
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            name TEXT UNIQUE NOT NULL,
            password_hash TEXT NOT NULL,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP
        );

        CREATE TABLE IF NOT EXISTS words (
             id INTEGER PRIMARY KEY AUTOINCREMENT,
             word TEXT NOT NULL,
             syllables TEXT NOT NULL,    
             image_url TEXT,             
             audio_url TEXT              
        );

        CREATE TABLE IF NOT EXISTS user_progress (
            user_id INTEGER NOT NULL,
            word_id INTEGER NOT NULL,
            is_completed INTEGER DEFAULT 1, 
            PRIMARY KEY (user_id, word_id)   
        );
        
        CREATE TABLE IF NOT EXISTS admins (
            user_id INTEGER PRIMARY KEY,
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP
        );
    )";
    

    // 2.. 执行 SQL
    char* errMsg = nullptr;
    //建表
    rc = sqlite3_exec(db, sql, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        LOG_ERROR("建表失败");
        sqlite3_free(errMsg);   // 释放错误信息内存
        sqlite3_close(db);
        return false;
    }

    //3.初始化单词表
    const char* insert_sql = R"(
        INSERT INTO words (word, syllables, image_url) 
        SELECT 'cat', 'c,a,t', 'https://cdn-icons-png.flaticon.com/512/616/616430.png'
        WHERE NOT EXISTS (SELECT 1 FROM words WHERE word = 'cat');

        INSERT INTO words (word, syllables, image_url) 
        SELECT 'apple', 'ap,ple', 'https://cdn-icons-png.flaticon.com/512/415/415733.png'
        WHERE NOT EXISTS (SELECT 1 FROM words WHERE word = 'apple');

        INSERT INTO words (word, syllables, image_url) 
        SELECT 'banana', 'ba,na,na', 'https://cdn-icons-png.flaticon.com/512/2909/2909808.png'
        WHERE NOT EXISTS (SELECT 1 FROM words WHERE word = 'banana');

        INSERT INTO words (word, syllables, image_url) 
        SELECT 'dog', 'd,o,g', 'https://cdn-icons-png.flaticon.com/512/616/616408.png'
        WHERE NOT EXISTS (SELECT 1 FROM words WHERE word = 'dog');

        INSERT INTO words (word, syllables, image_url) 
        SELECT 'water', 'wa,ter', 'https://cdn-icons-png.flaticon.com/512/3105/3105807.png'
        WHERE NOT EXISTS (SELECT 1 FROM words WHERE word = 'water');

        INSERT INTO words (word, syllables, image_url) 
        SELECT 'rabbit', 'rab,bit', 'https://cdn-icons-png.flaticon.com/512/1998/1998623.png'
        WHERE NOT EXISTS (SELECT 1 FROM words WHERE word = 'rabbit');

        INSERT INTO words (word, syllables, image_url) 
        SELECT 'school', 'sch,ool', 'https://cdn-icons-png.flaticon.com/512/167/167707.png'
        WHERE NOT EXISTS (SELECT 1 FROM words WHERE word = 'school');
    )";

    rc = sqlite3_exec(db, insert_sql, nullptr, nullptr, &errMsg);
    if (rc != SQLITE_OK) {
        LOG_ERROR("插入初始单词失败: " + std::string(errMsg));
        sqlite3_free(errMsg);
    }

    // 4.. 关闭数据库
    sqlite3_close(db);
    LOG_INFO("数据库初始化以及单词表初始化成功");
    return true;
}

//读取文件为字符串
std::string read_file(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return "";
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}