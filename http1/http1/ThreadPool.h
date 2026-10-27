#pragma once
#include <thread>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <functional>
#include <vector>

class ThreadPool
{
private:
	std::vector<std::thread> workers;			//一个装满线程的列表
	std::queue<std::function<void()>> tasks;	//一个装满任务的队列，任务是返回值为void的函数
	std::mutex mtx;								//一个互斥锁
	std::condition_variable cv;					//一个条件变量
	bool stop = false;							//是否终止任务的布尔值
public:
	ThreadPool(size_t numThreads);				//这里用size_t,一是因为size_t可以容纳的最大数大，且永远不是负数，二是因为vector返回值一般也是size_t
	~ThreadPool();								//析构函数
	void enqueue(std::function<void()> task);	//添加任务，任务是返回值为空的函数

};

