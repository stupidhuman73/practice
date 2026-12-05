#pragma once
//服务器所用库
#include "httplib.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <windows.h>
#include <string>
//导入连接池与线程池
#include "SQlitePool.h"
#include "ThreadPool.h"
//导入使用线程池必须的future
#include <future>
//利用python获取图片的库
#include <cstdlib> 
#include <filesystem>
//导入log
#include"logger.h"
//导入工具函数
#include"utils.h"

enum class AdminStatus
{
    IS_ADMIN,
    NOT_ADMIN,
    DB_ERROR
};

AdminStatus checkAdminStatus(sqlite3* db, const std::string name)
{
    //——————读出部分——————
            //编写sql语句，明确是读出
    std::string sql = R"(SELECT 1 FROM users u 
                                JOIN admins a ON u.id = a.user_id 
                                WHERE u.name = ?)";
    // 把 SQL 字符串编译成可执行的指令，存入 stmt
    sqlite3_stmt* stmt;
    int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
    if (rc != SQLITE_OK) {                                              //如果失败了则报错
        LOG_ERROR("SQL 编译失败: " + std::string(sqlite3_errmsg(db)));
        return AdminStatus::DB_ERROR;                                                         //return让Guard归还链接
    }
    //将查询操作编入sql指令中，填充问号的部分
    sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    
    //储存结果的变量
    int stepRC = sqlite3_step(stmt);
    //销毁预编译语句
    sqlite3_finalize(stmt);

    //查询是不是管理员
    if (stepRC == SQLITE_ROW)
    {
        LOG_INFO(name + "是管理员");
        return AdminStatus::IS_ADMIN;
    }
    else if(stepRC == SQLITE_DONE)
    {
        LOG_INFO(name + "不是管理员");
        return AdminStatus::NOT_ADMIN;
    }
    else
    {
        LOG_ERROR("SQL执行失败");
        return AdminStatus::DB_ERROR;
    }

    
    
}

class AdminRoutes
{
public:
	static void AdminFunc(httplib::Server& svr, SQlitePool& dbpool, ThreadPool& hashpool)
	{
		svr.Get("/api/check_admin", [&dbpool](const httplib::Request& req, httplib::Response& res) {
           //——————获得用户名字并查询是否是管理员——————
           //获取名字
            std::string name = get_request_param(req,"name");
            //如果用户名称为空，则返回空
            if (name.empty()) {
                LOG_INFO("返回ID失败");
                res.status = 400;
                res.set_content("请填写用户名", "text/plain;charset=utf-8");
                return;
            }

            //从连接池那里获取数据库的指针
            ConnectionGuard cg(dbpool);     //创建guard
            sqlite3* db = cg.get();         //从guard获取数据库指针
            
            AdminStatus result = checkAdminStatus(db, name);   //调用查询是否是管理员的语句并获取结果

            //根据结果不同走向不同支线
            if (result == AdminStatus::DB_ERROR)
            {
                res.status = 500;
                res.set_content("服务器内部错误", "text/plain;charset=utf-8");
                return;
            }
            else if (result == AdminStatus::NOT_ADMIN)
            {
                res.status = 403;
                res.set_content("403 Forbidden", "text/plain;charset=utf-8");
                return; 
            }

            //如果能走到这，就是管理员，直接返回是
            res.status = 200;
            res.set_content("IS Admin", "text/plain;charset=utf-8");
			});

        svr.Get("/api/get_all_words", [&dbpool](const httplib::Request& req, httplib::Response& res) {
            //——————获得用户名字并查询是否是管理员——————
           //获取名字
            std::string name = get_request_param(req,"name");
            //如果用户名称为空，则返回空
            if (name.empty()) {
                LOG_INFO("返回ID失败");
                res.status = 400;
                res.set_content("请填写用户名", "text/plain;charset=utf-8");
                return;
            }

            //从连接池那里获取数据库的指针
            ConnectionGuard cg(dbpool);     //创建guard
            sqlite3* db = cg.get();         //从guard获取数据库指针

            AdminStatus admin_result = checkAdminStatus(db, name);   //调用查询是否是管理员的语句并获取结果

            //根据结果不同走向不同支线
            if (admin_result == AdminStatus::DB_ERROR)
            {
                res.status = 500;
                res.set_content("服务器内部错误", "text/plain;charset=utf-8");
                return;
            }
            else if (admin_result == AdminStatus::NOT_ADMIN)
            {
                res.status = 403;
                res.set_content("403 Forbidden", "text/plain;charset=utf-8");
                return;
            }
            //如果能走到这，肯定就是管理员，进行下一步
            //————————————————查询所有单词——————————————
            // 把 SQL 字符串编译成可执行的指令，存入 stmt
            sqlite3_stmt* stmt;
            std::string sql = R"(SELECT id, word, syllables, image_url,audio_url FROM words ORDER BY id DESC)";
            int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);       //编译sql，结果存到rc
            if (rc != SQLITE_OK) {                                              //如果失败了则报错
                LOG_ERROR("SQL 编译失败: " + std::string(sqlite3_errmsg(db)));
                res.status = 500;
                res.set_content("[]", "application/json;charset=utf-8");
                return;                                                         //return让Guard归还链接
            }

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

        svr.Post("/api/add_word", [&dbpool](const httplib::Request& req, httplib::Response& res) {
            //——————获得用户名字并查询是否是管理员——————
           //获取名字
            std::string name = get_request_param(req,"name");
            //如果用户名称为空，则返回空
            if (name.empty()) {
                LOG_INFO("返回ID失败");
                res.status = 400;
                res.set_content("请填写用户名", "text/plain;charset=utf-8");
                return;
            }

            //从连接池那里获取数据库的指针
            ConnectionGuard cg(dbpool);     //创建guard
            sqlite3* db = cg.get();         //从guard获取数据库指针

            AdminStatus admin_result = checkAdminStatus(db, name);   //调用查询是否是管理员的语句并获取结果

            //根据结果不同走向不同支线
            if (admin_result == AdminStatus::DB_ERROR)
            {
                res.status = 500;
                res.set_content("服务器内部错误", "text/plain;charset=utf-8");
                return;
            }
            else if (admin_result == AdminStatus::NOT_ADMIN)
            {
                res.status = 403;
                res.set_content("403 Forbidden", "text/plain;charset=utf-8");
                return;
            }
            //如果能走到这，肯定就是管理员，进行下一步
            //——————————向数据库中写入单词——————————
            //获取单词碎片
            std::string word = get_request_param(req,"word");
            std::string syllables = get_request_param(req,"syllables");
            //image和audio先存成空字符串，稍后再拼接为完整的
            std::string image_url = "";
            std::string audio_url = ""; 
            //选中的临时图片的url
            std::string selected_image_url = get_request_param(req,"old_image_url");

            //判空，如果音节和单词是空的就直接返回
            if (word.empty() || syllables.empty()) {
                res.status = 400;
                res.set_content("单词和音节不能为空", "text/plain;charset=utf-8");
                return;
            }

            //创建这两个目录用于存放图片和音频
            std::filesystem::create_directories("www/images");
            std::filesystem::create_directories("www/audio");

            //处理上传的文件
            //图片文件
            if (req.form.has_file("image_file"))    //如果有这个文件
            {
                auto file = req.form.get_file("image_file");    //获取这个文件并自动填写类型
                
                std::string ext = ".png";   //默认类型是.png
                if (file.filename.find(".jpg") != std::string::npos)    //如果文件名里发现了其他后缀
                {
                    ext = ".jpg";           //改成这个后缀
                }
                else if (file.filename.find(".jpeg") != std::string::npos)
                {
                    ext = ".jpeg";
                }

                std::string save_path = "www/images/" + word + ext; //拼接出存储路径

                std::ofstream ofs(save_path, std::ios::binary);     //用二进制打开路径
                if (ofs.is_open())      //如果已经打开了
                {
                    ofs << file.content;    //用数据流写入数据
                    ofs.close();            //关闭
                    image_url = "/images/" + word + ext;    //合成写入数据库内的地址
                    LOG_INFO("图片已保存：" + save_path);
                }
                else
                {
                    LOG_ERROR("图片保存失败，请检查数据库");
                }

            }
            else if (!selected_image_url.empty() && selected_image_url.find("/temp_images") == 0)   //如果有传临时图片的路径
            {
                std::string file_name = selected_image_url.substr(13);      //忽略前缀，直接获取文件名
                std::string temp_path = "www" + selected_image_url;         //拼接为完整的路径
                std::string formal_path = "www/images/" + file_name;         //应当移动去的路径

                //移动图片
                try
                {
                    if (std::filesystem::exists(formal_path))   //如果之前有，就先移除
                    {
                        std::filesystem::remove(formal_path);
                    }
                    std::filesystem::rename(temp_path, formal_path);
                    image_url = "/images/" + file_name;     //将路径更新为转正图片的路径
                    //LOG_INFO(temp_path);
                    //LOG_INFO(formal_path);
                    LOG_INFO("在添加的时候成功转正图片");
                }
                catch (const std::exception& e)
                {
                    LOG_ERROR("在添加的时候转正图片失败"+std::string(e.what()));
                }
            }

            //音频文件
            if (req.form.has_file("audio_file")) {
                auto file = req.form.get_file("audio_file");

                std::string ext = ".mp3"; // 默认后缀
                if (file.filename.find(".wav") != std::string::npos)
                {
                    ext = ".wav";
                }

                std::string save_path = "www/audio/" + word + ext;

                std::ofstream ofs(save_path, std::ios::binary);
                if (ofs.is_open()) {
                    ofs << file.content;
                    ofs.close();
                    audio_url = "/audio/" + word + ext;
                    LOG_INFO("音频已保存: " + save_path);
                }
                else {
                    LOG_ERROR("音频保存失败，请检查文件夹权限");
                }
            }

            //SQL预编译
            sqlite3_stmt* stmt;
            std::string sql = "INSERT INTO words (word, syllables, image_url, audio_url) VALUES (?, ?, ?, ?)";
            int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);       //编译sql，结果存到rc
            if (rc != SQLITE_OK) {                                              //如果失败了则报错
                LOG_ERROR("SQL 编译失败: " + std::string(sqlite3_errmsg(db)));
                res.status = 500;
                res.set_content("[]", "application/json;charset=utf-8");
                return;                                                         //return让Guard归还链接
            }

            //填充问号部分
            sqlite3_bind_text(stmt, 1, word.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, syllables.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, image_url.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 4, audio_url.c_str(), -1, SQLITE_TRANSIENT);

            //执行sql语句，将结果写入rc中
            rc = sqlite3_step(stmt);
            //销毁预编译语句
            sqlite3_finalize(stmt);

            //根据结果返回值
            if (rc == SQLITE_DONE)
            {
                LOG_INFO("管理员" + name + "添加词汇" + word + "成功");
                res.set_content("添加词汇成功！", "text/plain;charset=utf-8");
            }
            else
            {
                LOG_INFO("管理员" + name + "添加词汇" + word + "失败");
                res.status = 500;
                res.set_content("添加词汇失败", "text/plain;charset=utf-8");
            }

            });
            svr.Post("/api/update_word", [&dbpool](const httplib::Request& req, httplib::Response& res) {
                //——————获得用户名字并查询是否是管理员——————
           //获取名字
                std::string name = get_request_param(req, "name");
                //如果用户名称为空，则返回空
                if (name.empty()) {
                    LOG_INFO("返回ID失败");
                    res.status = 400;
                    res.set_content("请填写用户名", "text/plain;charset=utf-8");
                    return;
                }

                //从连接池那里获取数据库的指针
                ConnectionGuard cg(dbpool);     //创建guard
                sqlite3* db = cg.get();         //从guard获取数据库指针

                AdminStatus admin_result = checkAdminStatus(db, name);   //调用查询是否是管理员的语句并获取结果

                //根据结果不同走向不同支线
                if (admin_result == AdminStatus::DB_ERROR)
                {
                    res.status = 500;
                    res.set_content("服务器内部错误", "text/plain;charset=utf-8");
                    return;
                }
                else if (admin_result == AdminStatus::NOT_ADMIN)
                {
                    res.status = 403;
                    res.set_content("403 Forbidden", "text/plain;charset=utf-8");
                    return;
                }
                //如果能走到这，肯定就是管理员，进行下一步
                //——————获取单词信息——————
                std::string word_id = get_request_param(req, "word_id");
                std::string word = get_request_param(req, "word");
                std::string syllables = get_request_param(req, "syllables");
                std::string image_url = get_request_param(req, "old_image_url");
                std::string audio_url = get_request_param(req, "old_audio_url");

                //判空，如果音节和单词是空的就直接返回
                if (word.empty() || syllables.empty()||word_id.empty()) {
                    res.status = 400;
                    res.set_content("上传信息不完整", "text/plain;charset=utf-8");
                    return;
                }
                //转换id为数字，如果不对则直接返回
                int id_int = 0;
                try {
                    id_int = std::stoi(word_id);
                }
                catch (std::invalid_argument) {
                    res.status = 400;
                    res.set_content("参数格式错误", "text/plain;charset=utf-8");
                    return;
                }

                //创建这两个目录用于存放图片和音频
                std::filesystem::create_directories("www/images");
                std::filesystem::create_directories("www/audio");

                //处理上传的文件
                //图片文件
                if (req.form.has_file("image_file"))    //如果有这个文件
                {
                    auto file = req.form.get_file("image_file");    //获取这个文件并自动填写类型

                    std::string ext = ".png";   //默认类型是.png
                    if (file.filename.find(".jpg") != std::string::npos)    //如果文件名里发现了其他后缀
                    {
                        ext = ".jpg";           //改成这个后缀
                    }
                    else if (file.filename.find(".jpeg") != std::string::npos)
                    {
                        ext = ".jpeg";
                    }

                    std::string save_path = "www/images/" + word + ext; //拼接出存储路径

                    std::ofstream ofs(save_path, std::ios::binary);     //用二进制打开路径
                    if (ofs.is_open())      //如果已经打开了
                    {
                        ofs << file.content;    //用数据流写入数据
                        ofs.close();            //关闭
                        image_url = "/images/" + word + ext;    //合成写入数据库内的地址
                        LOG_INFO("图片已保存：" + save_path);
                    }
                    else
                    {
                        LOG_ERROR("图片保存失败，请检查数据库");
                    }

                }
                else if (image_url.find("/temp_images/") == 0)   //如果有传临时图片的路径
                {
                    std::string file_name = image_url.substr(13);      //忽略前缀，直接获取文件名
                    std::string temp_path = "www" + image_url;         //拼接为完整的路径
                    std::string formal_path = "www/images/" + file_name;         //应当移动去的路径

                    //移动图片
                    try
                    {
                        if (std::filesystem::exists(formal_path))   //如果有，就先把之前的删了
                        {
                            std::filesystem::remove(formal_path);
                        }
                        std::filesystem::rename(temp_path, formal_path);
                        image_url = "/images/" + file_name;     //将路径更新为转正图片的路径
                        //LOG_INFO(temp_path);
                        //LOG_INFO(formal_path);
                        LOG_INFO("在编辑的时候成功转正图片");
                    }
                    catch (const std::exception& e)
                    {
                        LOG_ERROR("在编辑的时候转正图片失败");
                    }
                }

                //音频文件
                if (req.form.has_file("audio_file")) {
                    auto file = req.form.get_file("audio_file");

                    std::string ext = ".mp3"; // 默认后缀
                    if (file.filename.find(".wav") != std::string::npos)
                    {
                        ext = ".wav";
                    }

                    std::string save_path = "www/audio/" + word + ext;

                    std::ofstream ofs(save_path, std::ios::binary);
                    if (ofs.is_open()) {
                        ofs << file.content;
                        ofs.close();
                        audio_url = "/audio/" + word + ext;
                        LOG_INFO("音频已保存: " + save_path);
                    }
                    else {
                        LOG_ERROR("音频保存失败，请检查文件夹权限");
                    }
                }

                //SQL预编译
                sqlite3_stmt* stmt;
                std::string sql = "UPDATE words SET word = ?, syllables = ?, image_url = ?, audio_url = ? WHERE id = ?";
                int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);       //编译sql，结果存到rc
                if (rc != SQLITE_OK) {                                              //如果失败了则报错
                    LOG_ERROR("SQL 编译失败: " + std::string(sqlite3_errmsg(db)));
                    res.status = 500;
                    res.set_content("[]", "application/json;charset=utf-8");
                    return;                                                         //return让Guard归还链接
                }

                //填充问号部分
                sqlite3_bind_text(stmt, 1, word.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_text(stmt, 2, syllables.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_text(stmt, 3, image_url.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_text(stmt, 4, audio_url.c_str(), -1, SQLITE_TRANSIENT);
                sqlite3_bind_int(stmt, 5, std::stoi(word_id));

                //执行sql语句，将结果写入rc中
                rc = sqlite3_step(stmt);
                //销毁预编译语句
                sqlite3_finalize(stmt);

                //根据结果返回值
                if (rc == SQLITE_DONE)
                {
                    LOG_INFO("管理员" + name + "修改词汇" + word + "成功");
                    res.set_content("修改词汇成功！", "text/plain;charset=utf-8");
                }
                else
                {
                    LOG_INFO("管理员" + name + "修改词汇" + word + "失败");
                    res.status = 500;
                    res.set_content("修改词汇失败", "text/plain;charset=utf-8");
                }
                });

            svr.Post("/api/fetch_images", [&dbpool](const httplib::Request& req, httplib::Response& res) {
                std::string word = get_request_param(req, "word");      //获取与判空
                if (word.empty())
                {
                    res.status = 400;
                    res.set_content("单词不能为空", "text/plain;charset=utf-8");
                    return;
                }

                std::string command = "\"E:\\Users\\dell\\miniconda3\\python.exe\" E:\\c++\\word_challenge\\word_challenge\\scripts\\spider.py " + word; //这是命令
                LOG_INFO("正在执行python爬虫" + command);
                
                int result = std::system(command.c_str());  //执行这个命令，结果存result

                std::ifstream json_file("www/temp_images/latest_result.json");  //打开结果
                if (!json_file.is_open()) {         //没找到就返回
                    res.status = 500;
                    res.set_content("未找到抓取结果", "text/plain;charset=utf-8");
                    return;
                }

                std::stringstream buffer;   //用于存储读取的文件
                buffer << json_file.rdbuf();    //输入
                json_file.close();              //关闭

                // 返回给前端 (比如 ["/temp_images/apple_0.jpg", "/temp_images/apple_1.jpg", ...])
                res.set_content(buffer.str(), "application/json;charset=utf-8");
                });

            svr.Post("/api/delete_word", [&dbpool](const httplib::Request& req, httplib::Response& res) {
                //——————获得用户名字并查询是否是管理员——————
                //获取名字
                std::string name = get_request_param(req, "name");
                //如果用户名称为空，则返回空
                if (name.empty()) {
                    LOG_INFO("返回ID失败");
                    res.status = 400;
                    res.set_content("请填写用户名", "text/plain;charset=utf-8");
                    return;
                }

                //从连接池那里获取数据库的指针
                ConnectionGuard cg(dbpool);     //创建guard
                sqlite3* db = cg.get();         //从guard获取数据库指针

                AdminStatus admin_result = checkAdminStatus(db, name);   //调用查询是否是管理员的语句并获取结果

                //根据结果不同走向不同支线
                if (admin_result == AdminStatus::DB_ERROR)
                {
                    res.status = 500;
                    res.set_content("服务器内部错误", "text/plain;charset=utf-8");
                    return;
                }
                else if (admin_result == AdminStatus::NOT_ADMIN)
                {
                    res.status = 403;
                    res.set_content("403 Forbidden", "text/plain;charset=utf-8");
                    return;
                }
                //如果能走到这，肯定就是管理员，进行下一步
                std::string word_id = get_request_param(req, "word_id");

                //转换id为数字，如果不对则直接返回
                int id_int = 0;
                try 
                {
                    id_int = std::stoi(word_id);
                }
                catch (std::invalid_argument) 
                {
                    res.status = 400;
                    res.set_content("参数格式错误", "text/plain;charset=utf-8");
                    return;
                }

                //先把音频和图片路径挑出来
                //sql预编译
                sqlite3_stmt* stmt; 
                std::string sql = "SELECT image_url, audio_url FROM words WHERE id = ?";
                std::string image_url, audio_url;
                int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
                bool done = false;
                if (rc == SQLITE_OK)
                {
                    sqlite3_bind_int(stmt, 1, id_int);
                    if (sqlite3_step(stmt) == SQLITE_ROW)
                    {
                        const unsigned char* img = sqlite3_column_text(stmt, 0);
                        const unsigned char* aud = sqlite3_column_text(stmt, 1);
                        if(img) image_url = reinterpret_cast<const char*>(img);
                        if(aud) audio_url = reinterpret_cast<const char*>(aud);
                        done = true;
                    }
                    sqlite3_finalize(stmt);
                }
                if(!done)
                {
                    LOG_INFO("获取图片与链接失败，但继续尝试删除词汇");
                }



                sql = "DELETE FROM words WHERE id = ?";
                rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
                if (rc != SQLITE_OK)
                {
                    LOG_ERROR("SQL编译失败！");
                    res.set_content("SQL编译失败", "text/plain;charset=utf-8");
                    return;
                }

                //填充问号
                sqlite3_bind_int(stmt, 1, id_int);
                //执行语句
                rc = sqlite3_step(stmt);
                //销毁预编译语句
                sqlite3_finalize(stmt);

                if (rc == SQLITE_DONE)
                {
                    LOG_INFO("管理员" + name + "删除id为" + word_id + "的词汇成功！");
                    res.set_content("删除成功", "text/plain;charset=utf-8");
                    if (done)
                    {
                        try
                        {
                            if (!image_url.empty() && image_url.find("/images/") == 0)
                            {
                                std::filesystem::remove("www"+image_url);
                            }
                            if (!audio_url.empty() && audio_url.find("/audio/") == 0)
                            {
                                std::filesystem::remove("www"+audio_url);
                            }
                            LOG_INFO("删除id为" + word_id + "的单词图片、音频成功!");
                        }
                        catch (const std::exception& e)
                        {
                            LOG_ERROR("删除id为"+word_id+"的单词图片、音频失败");
                        }
                    }
                }
                else
                {
                    LOG_INFO("管理员" + name + "删除id为" + word_id + "的词汇失败");
                    res.set_content("删除失败", "text/plain;charset=utf-8");
                }
                });

                svr.Post("/api/get_users", [&dbpool](const httplib::Request& req, httplib::Response& res) {
                    //——————获得用户名字并查询是否是管理员——————
                //获取名字
                    std::string name = get_request_param(req, "name");
                    //如果用户名称为空，则返回空
                    if (name.empty()) {
                        LOG_INFO("返回ID失败");
                        res.status = 400;
                        res.set_content("请填写用户名", "text/plain;charset=utf-8");
                        return;
                    }

                    //从连接池那里获取数据库的指针
                    ConnectionGuard cg(dbpool);     //创建guard
                    sqlite3* db = cg.get();         //从guard获取数据库指针

                    AdminStatus admin_result = checkAdminStatus(db, name);   //调用查询是否是管理员的语句并获取结果

                    //根据结果不同走向不同支线
                    if (admin_result == AdminStatus::DB_ERROR)
                    {
                        res.status = 500;
                        res.set_content("服务器内部错误", "text/plain;charset=utf-8");
                        return;
                    }
                    else if (admin_result == AdminStatus::NOT_ADMIN)
                    {
                        res.status = 403;
                        res.set_content("403 Forbidden", "text/plain;charset=utf-8");
                        return;
                    }
                    //如果能到这里，肯定是管理员，进行下一步
                    sqlite3_stmt * stmt;
                    std::string sql = "SELECT name,id FROM users ORDER BY id";
                    int rc = sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
                    if (rc != SQLITE_OK)
                    {
                        LOG_ERROR("SQL编译失败！");
                        res.set_content("SQL编译失败", "text/plain;charset=utf-8");
                        return;
                    }

                    //前置工作
                    int user_id = -1;
                    bool first_user = true;
                    std::string user_name = "";
                    std::string result = "[";
                    while (sqlite3_step(stmt) == SQLITE_ROW)
                    {
                        if (!first_user) result += ",";     //不是第一行就加逗号
                        else first_user = false;
                        result += "{";

                        const unsigned char* name = sqlite3_column_text(stmt, 0);      //第0行获取名字
                        user_name = name ? reinterpret_cast<const char*>(name) : "";    //判空强转
                        result += "\"user_name\":\"" + user_name + "\",";

                        user_id = sqlite3_column_int(stmt, 1);      //第一行获取id
                        result += "\"user_id\":\"" + std::to_string(user_id) + "\"}";

                    }
                    result += "]";

                    //销毁并返回
                    sqlite3_finalize(stmt);
                    res.set_content(result, "application/json;charset=utf-8");

                    });
                svr.Post("/api/add_tasks", [&dbpool](const httplib::Request& req, httplib::Response& res) {
                    //——————获得用户名字并查询是否是管理员——————
                //获取名字
                    std::string name = get_request_param(req, "name");
                    //如果用户名称为空，则返回空
                    if (name.empty()) {
                        LOG_INFO("返回ID失败");
                        res.status = 400;
                        res.set_content("请填写用户名", "text/plain;charset=utf-8");
                        return;
                    }

                    //从连接池那里获取数据库的指针
                    ConnectionGuard cg(dbpool);     //创建guard
                    sqlite3* db = cg.get();         //从guard获取数据库指针

                    AdminStatus admin_result = checkAdminStatus(db, name);   //调用查询是否是管理员的语句并获取结果

                    //根据结果不同走向不同支线
                    if (admin_result == AdminStatus::DB_ERROR)
                    {
                        res.status = 500;
                        res.set_content("服务器内部错误", "text/plain;charset=utf-8");
                        return;
                    }
                    else if (admin_result == AdminStatus::NOT_ADMIN)
                    {
                        res.status = 403;
                        res.set_content("403 Forbidden", "text/plain;charset=utf-8");
                        return;
                    }
                    //如果能到这里，肯定是管理员，进行下一步
                    //获取id序列
                    std::string user_ids_str = get_request_param(req, "user_ids");
                    std::string word_ids_str = get_request_param(req, "word_ids");

                    //创建容器
                    std::vector<int> user_ids, word_ids;

                    //切分并放入容器中
                    std::stringstream ss_user_ids(user_ids_str);
                    std::string temp;
                    while (getline(ss_user_ids, temp, ','))
                    {
                        if (!temp.empty())  //判空
                        {
                            user_ids.push_back(std::stoi(temp));
                        }
                    }

                    std::stringstream ss_word_ids(word_ids_str);
                    while (getline(ss_word_ids, temp, ','))
                    {
                        if (!temp.empty())  //判空
                        {
                            word_ids.push_back(std::stoi(temp));
                        }
                    }

                    //用事务模式写入大量数据，提升效率
                    //切换为事务模式，开始写入
                    sqlite3_exec(db, "BEGIN TRANSACTION", nullptr, nullptr, nullptr);
                    
                    //SQL语句，并用IGNORE忽略重复的任务,预编译
                    std::string sql = "INSERT OR IGNORE INTO user_progress (user_id, word_id, is_completed) VALUES (?, ?, 0)";
                    sqlite3_stmt* stmt;
                    sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);

                    bool has_error = false;
                    for (int u_id : user_ids)
                    {
                        for (int w_id : word_ids)
                        {
                            //填写问号
                            sqlite3_bind_int(stmt, 1, u_id);
                            sqlite3_bind_int(stmt, 2, w_id);

                            //将任务插入队列
                            int rc = sqlite3_step(stmt);
                            if (rc != SQLITE_DONE)
                            {
                                has_error = true;
                            }

                            //重置预编译语句
                            sqlite3_reset(stmt);

                            //有错误直接退出
                            if (has_error) break;
                        }
                        if (has_error) break;
                    }

                    //销毁预编译语句
                    sqlite3_finalize(stmt);

                    if (!has_error) //如果没出错
                    {
                        //提交任务
                        sqlite3_exec(db, "COMMIT", nullptr, nullptr, nullptr);
                        LOG_INFO("发布任务成功");
                        res.set_content("发布任务成功", "text/plain;charset=utf-8");
                    }
                    else   //如果出错了
                    {
                        //回滚任务
                        sqlite3_exec(db, "ROLLBACK", nullptr, nullptr, nullptr);
                        LOG_INFO("发布任务失败！");
                        res.status = 500;
                        res.set_content("发布任务失败！", "text/plain;charset=utf-8");
                    }
                    });
	}
};