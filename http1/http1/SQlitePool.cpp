#include"SQlitePool.h"
#include<iostream>

SQlitePool::SQlitePool(const std::string& dbFilepath, int size)						//构造函数
	:dbPath(dbFilepath),maxsize(size)
{
	for (int i = 0; i < size; i++)													//循环size次，放入size个链接
	{
		sqlite3* db;																//创建一个指向数据库的指针
		sqlite3_open(dbPath.c_str(), &db);											//依据链接打开数据库，存入db
		sqlite3_busy_timeout(db, 5000);												//忙暂停5s
		sqlite3_exec(db, "PRAGMA journal_mode=WAL;", nullptr, nullptr, nullptr);	//把数据库设为写入时不阻塞的模式
		connections.push(db);														//把db推入连接队列
	}
}

sqlite3* SQlitePool::acquire()														//请求借一个连接的函数
{
	std::unique_lock<std::mutex> lock(mtx);											//上把智能锁
	cv.wait(lock, [this] {return !connections.empty();});							//若连接池为空，则阻塞等待
	sqlite3* db = connections.front();												//从连接池前端借一个连接
	connections.pop();																//把借来的链接删掉
	return db;																		//返回这个数据库指针
}

void SQlitePool::release(sqlite3 * db)												//归还一个连接的函数
{
	{																				//创建一个作用域，让lockguard在合适的时候自己解锁
		std::lock_guard<std::mutex> lock(mtx);										//创建lockguard加锁
		connections.push(db);														//归还链接
	}
	cv.notify_one();																//通知一个正在等待的线程有数据用了
}

SQlitePool::~SQlitePool()															//析构函数
{
	while (!connections.empty())													//如果连接池没空就一直循环
	{
		sqlite3_close(connections.front());											//关闭列表最前面的数据库
		connections.pop();															//移除已经关闭的数据库
	}
}

ConnectionGuard::ConnectionGuard(SQlitePool& p):pool(p)								//构造函数，把p赋值给pool
{
	db = pool.acquire();															//借一个链接，存到db里
}

ConnectionGuard::~ConnectionGuard()													//析构函数
{
	pool.release(db);																//一旦离开作用域，直接归还db
}

sqlite3* ConnectionGuard::get() const												//获取连接，const修饰保证不修改
{
	std::cout<<"cg 生效了"<<std::endl;
	return db;																		//获取连接
}