#include "httplib.h"
#include <iostream>
#include <fstream>
#include <windows.h>
#include "sqlite3.h"
#include <sstream>
#include <argon2.h>
#include <random>


//=====================创建一个数据库===================
bool initDatabase() {
    sqlite3* db;
    // 1. 打开（或创建）数据库文件 users.db
    int rc = sqlite3_open("users.db", &db);
    /*
        此处，sqlite3_open有两个参数
        第一个参数为string，是打开或创建库的名字
        第二个参数为sqlite3 *，用于接收打开的数据库句柄
        返回值为int值，若成功打开则返回SQLITE_OK
    */

    //如果失败，则报错
    if (rc != SQLITE_OK) {
        std::cerr << "数据库打开失败: " << sqlite3_errmsg(db) << std::endl;
        return false;
    }

    // 2. 准备建表的 SQL 语句
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS users (                  //如果这个表格不存在，创建一个表格，名字为users
            id INTEGER PRIMARY KEY AUTOINCREMENT,           //第一个值是id，INTEGER是说类型是数字
                                                               PRIMARY KEY说明是主键，不为空且每列唯一不重复，一张表只能有一个主键
                                                               AUTOINCREMENT说明是自增，每次+1
            name TEXT UNIQUE NOT NULL,                      //第二个值是name，TEXT是说类型是文本，UNIQUE是说不能重复，NOT NULL是说不为空
            password_hash TEXT NOT NULL,                    //第三个值是密码
            created_at DATETIME DEFAULT CURRENT_TIMESTAMP   //第四个值是创建时间，DATETIME是说类型是时间，DEFAULT CURRENT_TIMESTAMP是指会默认填写
                                                              当前时间
        );
    )";

    // 3. 执行 SQL
    char* errMsg = nullptr;
    //创建一个空char指针用于储存错误信息
    

    //建表
    rc = sqlite3_exec(db, sql, nullptr, nullptr, &errMsg);
    //sqlite3_exec有五个参数
    //1.数据库指针
    //2.要执行的sql
    //3、4.回调函数和其参数(执行一次就会调用一次，一般传nnullptr)
    //5.用于储存错误信息，是char指针
    //返回值为int值，若成功打开则返回SQLITE_OK

    if (rc != SQLITE_OK) {
        std::cerr << "建表失败: " << errMsg << std::endl;
        sqlite3_free(errMsg);   
        // 释放错误信息内存
        sqlite3_close(db);
        //关闭数据库
        return false;
    }

    // 4. 关闭数据库
    sqlite3_close(db);
    std::cout << "数据库初始化成功！" << std::endl;
    return true;
}

//总结：使用数据库的方法
//1.打开数据库
//2.准备sql语句
//3.使用sql语句
//4.关闭数据库


//=====================在数据库中查找内容的示例====================
//1.打开数据库，将db连接至数据库
sqlite3* db;
sqlite3_open("users.db", &db);
//——————读出部分——————
//2.编写sql语句，明确是读出
std::string sql = "SELECT id FROM users WHERE name = ?";
//从users的表中查找id，其标准是name = ？
//这句sql中，？是占位符，目的是为了防止sql注入攻击，这也是为什么要用stmt代替sql语句
// 而且用stmt替代sql语句，也可以只进行一次编译的过程，减少所需时间

// 把 SQL 字符串编译成可执行的指令，存入 stmt
sqlite3_stmt* stmt;
sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr);
//sqlite3_prepare_v2有五个参数
// 1.要打开的数据库
// 2.被转化为char *的sql语句
// 3.表达这个sql有多长，-1的意义是自己数直到最后一个为止
// 4.sqlite3_stmt * ,是可执行的指令存入的地点
// 5.char *，如果传入多条sql语句，剩下的会传入这个参数

//将查询操作编入sql指令中，填充问号的部分
sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
//sqlite3_bind_text用处是填充占位符，即上文中的？
//1.是可执行的指令
//2.占位符编号，是第几个？
//3.要填进去的值
//4.是字符串有多长，-1含义与上文相同
//5.是管理内存的方式，有以下两种
// SQLITE_STATIC	传个引用过去，要保证原来的值在运行完之前不变
// SQLITE_TRANSIENT	拷贝一份，原来的值变化也没关系


int userId = -1;
bool found = false;
//从数据库提取用户ID
if (sqlite3_step(stmt) == SQLITE_ROW) //执行查询语句，并检测是否成功
//此处sqlite3_step一次返回一个结果，若想查询多次则需多次调用
// 若返回值为SQLITE_ROW，则证明查到一个结果
// 若返回值为SQLITE_DONE，则证明语句执行完成
// 还有 SQLITE_BUSY、SQLITE_ERROR等报错值
{
    
    userId = sqlite3_column_int(stmt, 0);//从stmt的第0列取出一个int，这就是刚查询到的id
    found = true;
}

//销毁预编译语句，关闭数据库
sqlite3_finalize(stmt);//销毁预编译语句
sqlite3_close(db);


//====================写入时的sql语句示例====================
std::string sql = "INSERT INTO users (name, password_hash) VALUES (?, ?);";