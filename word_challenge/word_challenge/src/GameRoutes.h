#pragma once
//服务器所用库
#include "httplib.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <windows.h>
#include <string>
//哈希加密所用库
#include <argon2.h>
#include <random>
//导入连接池与线程池
#include "SQlitePool.h"
#include "ThreadPool.h"
//导入使用线程池必须的future
#include <future>
//导入log
#include"logger.h"
//导入read_file
#include"utils.h"

class GameRoutes
{
public:
    static void GameFunc(httplib::Server& svr, SQlitePool& dbpool, ThreadPool& hashpool)
    {
        svr.Get("/api/get_tasks", [&dbpool](const httplib::Request& req, httplib::Response& res) {      //获取用户答题进度的函数
            //————————先获得用户ID———————
            //获取名字
            std::string name = req.get_param_value("name");
            //如果用户名称为空，则返回空
            if (name.empty()) {
                LOG_INFO("返回ID失败");
                res.set_content("[]", "application/json;charset=utf-8");
                return;
            }

            //从连接池那里获取数据库的指针
            ConnectionGuard cg(dbpool);     //创建guard
            sqlite3* db = cg.get();         //从guard获取数据库指针
            //——————读出部分——————
            //编写sql语句，明确是读出
            std::string sql = "SELECT id FROM users WHERE name = ?";
            // 把 SQL 字符串编译成可执行的指令，存入 stmt
            sqlite3_stmt* stmt;
            int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
            if (rc != SQLITE_OK) {                                              //如果失败了则报错
                LOG_ERROR("SQL 编译失败: " + std::string(sqlite3_errmsg(db)));
                res.status = 500;
                res.set_content("[]", "application/json;charset=utf-8");
                return;                                                         //return让Guard归还链接
            }
            //将查询操作编入sql指令中，填充问号的部分
            sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);


            int userId = -1;
            bool found = false;
            //从数据库提取用户ID
            if (sqlite3_step(stmt) == SQLITE_ROW) //执行查询语句，并检测是否成功
            {
                userId = sqlite3_column_int(stmt, 0);   //查询到的ID存在userId
                found = true;
            }

            //销毁预编译语句
            sqlite3_finalize(stmt);
            if (found)
            {
                LOG_INFO(name + "在获取游戏进度时返回ID成功,ID为" + std::to_string(userId));
            }
            else
            {
                LOG_INFO(name + "未找到ID");
                res.set_content("[]", "application/json;charset=utf-8");
                return;
            }
            //————————再根据ID查询没背过的单词————————
            sql = R"(SELECT id, word, syllables, image_url, audio_url 
                     FROM words 
                     WHERE id NOT IN (
                        SELECT word_id FROM user_progress WHERE user_id = ?
                     ) LIMIT 5)";
            rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);       //编译sql，结果存到rc
            if (rc != SQLITE_OK) {                                              //如果失败了则报错
                LOG_ERROR("SQL 编译失败: " + std::string(sqlite3_errmsg(db)));
                res.status = 500;
                res.set_content("[]", "application/json;charset=utf-8");
                return;                                                         //return让Guard归还链接
            }
            //将查询操作编入sql指令中，填充问号的部分
            sqlite3_bind_int(stmt, 1, userId);

            int word_id = -1;
            std::string word, syllables, image_url, audio_url;
            std::string result = "[";
            bool first_row = true;
            while (sqlite3_step(stmt) == SQLITE_ROW)
            {
                if (!first_row) result += ",";                      //如果不是第一行，加个逗号
                else first_row = false;
                result += "{";

                int word_id = sqlite3_column_int(stmt, 0);          //从第0行获取ID
                result += "\"word_id\":";
                result += std::to_string(word_id);
                result += ",";

                const unsigned char* word = sqlite3_column_text(stmt, 1);       //从第一行获取单词
                std::string res_word = word ? reinterpret_cast<const char*>(word) : "";     //如果是空的，返回空字符串，否则强行转换类型
                result += "\"word\":\"" + res_word + "\",";

                const unsigned char* syllables = sqlite3_column_text(stmt, 2);          //从第二行获取音节
                std::string res_syllables = syllables ? reinterpret_cast<const char*>(syllables) : "";      //判空

                result += "\"syllables\":[";
                std::stringstream ss(res_syllables);            //用stringstream处理字符串
                std::string item;                               //存放音节的变量
                bool first_syl = true;                          //判断是否是首行
                while (std::getline(ss, item, ','))             //按照逗号为标识符切分
                {
                    if (!first_syl) result += ",";
                    else first_syl = false;
                    result += "\"" + item + "\"";               //添加进去
                }
                result += "],";                                 
                
                const unsigned char* image_url = sqlite3_column_text(stmt, 3);  //从第三行获取链接
                std::string res_image_url = image_url ? reinterpret_cast<const char*>(image_url) : "";  //判空
                result += "\"image_url\":\"" + res_image_url + "\",";

                const unsigned char* audio_url = sqlite3_column_text(stmt, 4);  //从第四行获取连接
                std::string res_audio_url = audio_url ? reinterpret_cast<const char*>(audio_url) : ""; //判空
                result += "\"audio_url\":\"" + res_audio_url + "\"}";
            }
            result += "]";
            //销毁预编译语句
            sqlite3_finalize(stmt);
            res.set_content(result, "application/json;charset=utf-8");           //返回result
        });

        svr.Post("/api/submit_task", [&dbpool](const httplib::Request& req, httplib::Response& res) {   //将弄好的单词写入数据库的函数
            //获取名字
            std::string name = req.get_param_value("name");
            std::string word_id = req.get_param_value("word_id");
            //如果用户名称为空，则返回空
            if (name.empty()) {
                LOG_INFO("返回ID失败");
                res.set_content("未查询到用户名，请重新登录！", "text/plain;charset=utf-8");
                return;
            }

            //从连接池那里获取数据库的指针
            ConnectionGuard cg(dbpool);     //创建guard
            sqlite3* db = cg.get();         //从guard获取数据库指针
            //——————读出部分——————
            //编写sql语句，明确是读出
            std::string sql = "SELECT id FROM users WHERE name = ?";
            // 把 SQL 字符串编译成可执行的指令，存入 stmt
            sqlite3_stmt* stmt;
            int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
            if (rc != SQLITE_OK) {                                              //如果失败了则报错
                LOG_ERROR("SQL 编译失败: " + std::string(sqlite3_errmsg(db)));
                res.status = 500;
                res.set_content("服务器内部错误，请稍后再试", "text/plain;charset=utf-8");
                return;                                                         //return让Guard归还链接
            }
            //将查询操作编入sql指令中，填充问号的部分
            sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);


            int userId = -1;
            bool found = false;
            //从数据库提取用户ID
            if (sqlite3_step(stmt) == SQLITE_ROW) //执行查询语句，并检测是否成功
            {
                userId = sqlite3_column_int(stmt, 0);
                found = true;
            }

            //销毁预编译语句
            sqlite3_finalize(stmt);

            //找到了，则返回ID，没找到返回未找到
            if (!found)
            {
                LOG_INFO(name + "未找到ID");
                res.set_content("未找到对应的用户ID，请重新登录！", "text/plain;charset=utf-8");
                return;
            }
            //————————写入部分————————
            sql = R"(INSERT OR REPLACE INTO user_progress (user_id, word_id, is_completed) 
                     VALUES (?, ?, 1);)";
            rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);       //预编译
            if (rc != SQLITE_OK) {                                              //如果失败了则报错
                LOG_ERROR("SQL 编译失败: " + std::string(sqlite3_errmsg(db)));
                res.status = 500;
                res.set_content("服务器内部错误，请稍后再试", "text/plain;charset=utf-8");
                return;                                                         //return让Guard归还链接
            }
            int wordId = !word_id.empty() ? std::stoi(word_id) : -1;
            if (wordId < 0)
            {
                LOG_INFO(name + "上传成绩时参数格式错误");
                res.status = 400;
                res.set_content("参数格式错误", "text/plain;charset=utf-8");
                return;
            }
            //将查询操作编入sql指令中，填充问号的部分
            sqlite3_bind_int(stmt,1,userId);
            sqlite3_bind_int(stmt, 2, wordId);
            //执行sql，结果写入rc
            rc = sqlite3_step(stmt);
            //销毁预编译语句
            sqlite3_finalize(stmt);
            
            if (rc == SQLITE_DONE)         //如果记录成功，返回记录成功
            {
                LOG_INFO(name + "记录单词" + word_id + "成功");
                res.set_content("记录成功", "text/plain;charset=utf-8");
            }
            else            //记录失败返回失败，设状态码为500
            {
                LOG_INFO(name + "记录单词" + word_id + "失败");
                res.status = 500;
                res.set_content("记录失败！", "text/plain;charset=utf-8");
            }

        });
    };
};