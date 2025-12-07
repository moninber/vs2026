#include "ThreadPool.h"
#include<iostream>
ThreadPool::ThreadPool(size_t thread_num) :is_running_(true)
{
	if (thread_num == 0)thread_num = 1;
	for (size_t i = 0; i < thread_num; i++)
	{
		workers_.emplace_back([this]()
			{
				while (true)
				{
					std::function<void()> task;
					{
						std::unique_lock<std::mutex> lock(mtx_);
						cv_.wait(lock, [this]()
							{
								return !is_running_ || !tasks_.empty();
							});
						if (!is_running_ && tasks_.empty())
						{
							return;
						}
						task = std::move(tasks_.front());
						tasks_.pop();
					}
						task();
				}
			});
	}
}
ThreadPool::~ThreadPool()
{
	std::unique_lock<std::mutex> lock(mtx_);
	is_running_ = false;
	lock.unlock();
	cv_.notify_all();
	for (std::thread& worker : workers_)
	{
		if (worker.joinable())
		{
			worker.join();
		}
	}
}