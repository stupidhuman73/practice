#pragma once
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <mutex>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <filesystem>


class Logger
{
private:
	std::ofstream file;			                                        //存储文件
	std::mutex mtx;                                                     //锁
	Logger()                                                            //构造函数放到private里，防止外界直接生成实例
	{
        std::string logPath = "data/server.log";                        //路径是这个
        
        bool needBOM = false;                                           
        std::ifstream checkFile(logPath, std::ios::binary | std::ios::ate);// 检查文件是否存在或为空
        if (!checkFile.is_open() || checkFile.tellg() == 0) {
            needBOM = true;                                             // 文件打不开（不存在）或者大小为 0，说明是新文件
        }
        checkFile.close();

        //以追加模式打开
        file.open(logPath, std::ios::app);

        //如果是新文件，立刻塞入三个字节的 BOM 头以防止乱码
        if (needBOM && file.is_open()) {
            file << "\xEF\xBB\xBF";
            file.flush(); // 强制立即写入
        }
	}

    std::string getCurrentTime() {                                      //获取时间的函数
        auto now = std::chrono::system_clock::now();                    //获取过了多长时间
        std::time_t time = std::chrono::system_clock::to_time_t(now);   //将时间转化为秒，输出一个Unix时间戳
        std::tm localTime;                                              //准备一个时间结构体等待填充

        // Windows 下使用 localtime_s 保证线程安全
#ifdef _WIN32                                                           //如果是WIN系统
        localtime_s(&localTime, &time);                                 /*则用win系统的语法，s是安全模式，VS特有，返回状态码，将time中的内容转化并放进
                                                                          localtime这个结构体里*/
#else                                                                   //如果不是win系统（linux等）
        localtime_r(&time, &localTime);                                 //用其他系统的语法，r是安全版，返回一个指针
#endif

        std::ostringstream oss;                                         //建一个oss用于存储时间
        oss << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S");          //按照年-月-日-时-分-秒的格式存储时间
        return oss.str();                                               //返回string格式的时间
    }

public:
    Logger(const Logger&) = delete;                                     //禁用拷贝
    Logger& operator=(const Logger&) = delete;

    static Logger& getLogger()                                          //此处需是引用，因为拷贝已经被禁用
    {
        static Logger log;                                              //传出单例唯一Logger——log
        return log;                                                     //返回log
    }

    void log(const std::string& level, const std::string& msg)          //写日志函数
    {
        std::lock_guard<std::mutex> lock(mtx);                          //上lock_guard锁防止同时写入日志

        std::string time = getCurrentTime();                            //获取时间
        std::string logline = "[" + time + "] [" + level + "] " + msg;   //写好日志信息，先时间再类别最后是信息

        std::cout << logline << std::endl;                              //在控制台打印

        if (file.is_open())                                             //如果文件成功打开了
        {
            file << logline << std::endl;                               //写入文件
            file.flush();
        }
    }
};

#define LOG_INFO(msg)  Logger::getLogger().log("INFO",  msg)          //定义一些宏，让代码简洁一些
#define LOG_WARN(msg)  Logger::getLogger().log("WARN",  msg)
#define LOG_ERROR(msg) Logger::getLogger().log("ERROR", msg)