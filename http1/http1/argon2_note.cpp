#include "httplib.h"
#include <iostream>
#include <fstream>
#include <windows.h>
#include "sqlite3.h"
#include <sstream>
#include <argon2.h>
#include <random>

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
    3,                                          // 迭代次数
    32768,                                      // 内存使用量 (KB)
    1,                                          // 并行度 (用几个线程算)
    password.c_str(), password.length(),        //密码与密码长度
    salt, sizeof(salt),                         // 传入生成的盐
    32,                                         //原始哈希长度
    hashed, sizeof(hashed)                      //用于接收生成的密文
);
//若未能成功生成则报错
if (result != ARGON2_OK) {
    res.set_content("密码哈希生成失败", "text/plain;charset=utf-8");
    return;
};
//将char转为string
std::string hashed_password(hashed);