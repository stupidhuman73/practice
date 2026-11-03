#include"ThreadPool.h"

ThreadPool::ThreadPool(size_t numThread)						//构造函数
{
	for (size_t i = 0; i < numThread; i++)						//填入numThread个线程
	{
		workers.emplace_back([this] {							//向列表中填入线程，其工作流程为一个lambda表达式，可以调用的外部对象是this
			while (true)										//一直工作直到return
			{
				std::function<void()> task;						//先创建一个task用于存储任务
				{
					std::unique_lock<std::mutex> lock(mtx);		//创建一个unique_lock用于自动管理上锁
					cv.wait(lock, [this] {
						return stop || !tasks.empty();			//等待，直到停止了或者task不为空了
						});

					if (stop && tasks.empty())					//被唤醒之后，如果已经停止且没有待执行的任务了，结束线程
					{
						return;
					}
					task = std::move(tasks.front());			//使用移动语义从队伍前端取出一个任务，避免了拷贝
					tasks.pop();								//消除这个任务
				}
				task();											//在锁外面执行任务，避免阻塞其他任务
			}
			});
	}
}

void ThreadPool::enqueue(std::function<void()> task)
{
	{
		std::lock_guard<std::mutex> lock(mtx);					//创建一个lock_guard，作用域结束自动解锁
		tasks.push(std::move(task));							//输送一个任务进任务队列
	}
	cv.notify_one();											//唤醒一个等待的线程
}

ThreadPool::~ThreadPool()
{
	{
		std::lock_guard<std::mutex> lock(mtx);					//上锁
		stop = true;											//停止工作
	}
	cv.notify_all();											//通知所有线程开始工作，如果没工作了就结束
	for (auto& w : workers)										//范围for循环，遍历线程列表，把每一个线程返回为w，传回引用是因为线程的拷贝构造被禁用
	{
		w.join();												//等待所有线程结束工作
	}

}