#pragma once
//服务器所用库
#include "httplib.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <windows.h>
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
//导入工具函数
#include"utils.h"

class UserRoutes
{
public:
	static void setup(httplib::Server& svr,SQlitePool& dbpool,ThreadPool& hashpool)
	{
        // ---- GET：处理任何静态页面 ----
        svr.Get(".*", [](const httplib::Request& req, httplib::Response& res) {
            //防入侵，屏蔽带有..的路径
            if (req.path.find("..") != std::string::npos)
            {
                res.status = 403;
                res.set_content("403 Forbidden", "text/plain");
                return;
            }
            //打开文件
            std::string path = "www" + req.path;
            if (req.path == "/") {
                path = "www/index.html";
            }
            std::string content = read_file(path);

            //如果不存在，自动加上.html
            if (content.empty() && req.path.find('.') == std::string::npos) {
                path += ".html";
                content = read_file(path);
            }

            // 404不存在页面处理
            if (content.empty()) {
                res.status = 404;
                res.set_content("404 Not Found", "text/plain;charset=utf-8");
            }
            else
            {
                //告知文件类型
                std::string mime = "text/plain";
                if (path.find(".html") != std::string::npos) mime = "text/html";
                else if (path.find(".css") != std::string::npos) mime = "text/css";
                else if (path.find(".js") != std::string::npos) mime = "application/javascript";
                else if (path.find(".png") != std::string::npos) mime = "image/png";
                else if (path.find(".jpg") != std::string::npos) mime = "image/jpeg";
                else if (path.find(".mp3") != std::string::npos) mime = "audio/mpeg";
                else if (path.find(".wav") != std::string::npos) mime = "audio/wav";


                // 对于 HTML，js，css，加上 charset=utf-8 防乱码
                if (mime == "text/html" || mime == "application/javascript" || mime == "text/css")
                {
                    mime += ";charset=utf-8";
                }

                res.set_content(content, mime);
            }
            });

        // ---- POST：接收表单数据 ----
        svr.Post("/greet", [](const httplib::Request& req, httplib::Response& res) {
            std::string name = get_request_param(req,"name");
            if (name.empty()) name = "陌生人";
            res.set_content("你好，" + name + "！这是 POST 响应。", "text/plain;charset=utf-8");
            });

        // ---- POST：注册 ----
        svr.Post("/register", [&dbpool, &hashpool](const httplib::Request& req, httplib::Response& res) {
            //获取名字和密码
            std::string name = get_request_param(req,"name");
            std::string password = get_request_param(req,"password");

            //使用promise，以方便后面阻塞
            auto promise = std::make_shared<std::promise<std::string>>();//生成一个promise
            std::future<std::string> future = promise->get_future();  //从promise那搞一个future，用于传递结果

            hashpool.enqueue([password, promise] {  //通过连接池执行这个哈希加密线程
                //——————哈希加密——————
                // 生成随机盐 
                unsigned char salt[16];   // 16 字节的盐
                std::random_device rd;    // 系统熵源，比 rand() 安全得多
                for (int i = 0; i < 16; i++) {
                    //填充盐
                    salt[i] = static_cast<unsigned char>(rd());
                }
                //字符串hashed用于哈希缓冲区
                char hashed[128];
                //生成密码哈希并将结果存储至result中
                int result = argon2id_hash_encoded(
                    3,              // 迭代次数
                    32768,          // 内存使用量 (KB)
                    1,              // 并行度 (用几个线程算)
                    password.c_str(), password.length(),//密码与密码长度
                    salt, sizeof(salt),    // 传入生成的盐
                    32,//原始哈希长度
                    hashed, sizeof(hashed)
                );

                if (result == ARGON2_OK) {
                    LOG_INFO("密码哈希成功！");
                    promise->set_value(std::string(hashed));    // 告诉主线程算完了
                }
                else {
                    LOG_ERROR("密码哈希失败！");
                    promise->set_value("");                     // 出错了
                }
                });

            //阻塞于此，防止继续运行，直到拿到结果
            std::string hashed_password = future.get();

            if (hashed_password.empty()) {
                res.set_content("密码哈希生成失败", "text/plain;charset=utf-8");    //如果失败了，则返回生成失败

                return;
            }

            //————————写入部分————————
            //从连接池那里获取数据库的指针
            ConnectionGuard cg(dbpool);     //创建guard
            sqlite3* db = cg.get();         //从guard获取数据库指针

            //编写sql，明确是写入
            std::string sql = "INSERT INTO users (name, password_hash) VALUES (?, ?);";
            //将写好的sql语句编辑为可执行的sql指令，存入stmt中
            sqlite3_stmt* stmt;
            int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);    //状态码存入rc
            if (rc != SQLITE_OK) {                                              //如果失败了则报错
                LOG_ERROR("SQL 编译失败: " + std::string(sqlite3_errmsg(db)));
                res.status = 500;
                res.set_content("服务器内部错误", "text/plain;charset=utf-8");
                return;                                                         //return让Guard归还链接
            }
            //将写入操作编入sql指令中
            sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, hashed_password.c_str(), -1, SQLITE_TRANSIENT);

            //执行sql语句，将结果写入rc中
            rc = sqlite3_step(stmt);
            //销毁预编译语句
            sqlite3_finalize(stmt);

            //根据写入返回结果
            if (rc == SQLITE_DONE) {
                LOG_INFO(name + " 注册成功");
                res.set_content("注册成功！", "text/plain;charset=utf-8");
            }
            else {
                LOG_INFO(name + " 注册失败");
                res.status = 401;
                res.set_content("注册失败，用户名可能已存在。", "text/plain;charset=utf-8");
            }
            });

        // ---- POST：登录 ----
        svr.Post("/login", [&dbpool](const httplib::Request& req, httplib::Response& res) {
            //获取名字和密码
            std::string name = get_request_param(req,"name");
            std::string password = get_request_param(req,"password");

            //从连接池那里获取数据库的指针
            ConnectionGuard cg(dbpool);     //创建guard
            sqlite3* db = cg.get();         //从guard获取数据库指针

            //——————查询部分——————
            //编写sql，明确是读取,根据用户名查询哈希值
            std::string sql = "SELECT password_hash FROM users WHERE name = ?;";
            // 把 SQL 字符串编译成可执行的指令，存入 stmt
            sqlite3_stmt* stmt;
            int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);   //将状态码存入rc中
            if (rc != SQLITE_OK) {                                              //如果失败了则报错
                LOG_ERROR("SQL 编译失败: " + std::string(sqlite3_errmsg(db)));
                res.status = 500;
                res.set_content("服务器内部错误", "text/plain;charset=utf-8");
                return;                                                         //return让Guard归还链接
            }
            //将查询操作编入sql指令中，填充问号的部分
            sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);


            //stored_hash 用于存储哈希值
            std::string stored_hash;
            //found用于存储结果
            bool found = false;
            //从数据库提取哈希值
            if (sqlite3_step(stmt) == SQLITE_ROW) //执行查询语句，并检测是否成功
            {
                //获取哈希密码
                const unsigned char* text = sqlite3_column_text(stmt, 0);
                if (text)//检测文本是否为空
                {
                    //将结果存储在stored_string中
                    stored_hash = reinterpret_cast<const char*>(text);
                    found = true;
                }
            }
            //销毁预编译语句
            sqlite3_finalize(stmt);

            //用哈希验证密码
            if (found && argon2id_verify(stored_hash.c_str(), password.c_str(), password.length()) == ARGON2_OK) {
                LOG_INFO(name + " 登录成功");
                res.set_content("登录成功！", "text/plain;charset=utf-8");
            }
            else {
                LOG_INFO(name + " 登录失败");
                res.status = 401; //设置状态码为401(失败)
                res.set_content("用户名或密码错误。", "text/plain;charset=utf-8");
            }
            });

        //————————POST:返回用户ID————————
        svr.Post("/getID", [&dbpool](const httplib::Request& req, httplib::Response& res) {
            //获取名字
            std::string name = get_request_param(req,"name");
            //如果用户名称为空，则返回空
            if (name.empty()) {
                LOG_INFO("返回ID失败");
                res.set_content("请提供用户名", "text/plain;charset=utf-8");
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
                res.set_content("服务器内部错误", "text/plain;charset=utf-8");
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
            if (found)
            {
                LOG_INFO(name + "在登录时返回ID成功,ID为" + std::to_string(userId));
                res.set_content(std::to_string(userId), "text/plain;charset=utf-8");
            }
            else
            {
                LOG_INFO(name + "未找到ID");
                res.set_content("未找到对应的用户ID！", "text/plain;charset=utf-8");
            }

        });
	}
};