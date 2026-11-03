#pragma once
#include <sqlite3.h>
#include <queue>
#include <mutex>
#include <condition_variable>

class SQlitePool											//线程池
{
private:
	std::queue<sqlite3*> connections;
	std::mutex mtx;
	std::condition_variable cv;
	std::string dbPath;
	int maxsize;
public:
	SQlitePool(const std::string &path, int size);
	~SQlitePool();
	sqlite3* acquire();
	void release(sqlite3 * db);
};

class ConnectionGuard										//智能管理
{
private:
	SQlitePool& pool;
	sqlite3* db;
public:
	ConnectionGuard(SQlitePool& p);
	~ConnectionGuard();
	ConnectionGuard(const ConnectionGuard&) = delete;					//禁用拷贝构造
	ConnectionGuard& operator=(const ConnectionGuard&) = delete;		
	sqlite3* get() const;
};