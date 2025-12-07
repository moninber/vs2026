#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include<thread>
#include<vector>
#include<queue>
#include<functional>
#include<mutex>
#include<atomic>
#include<future>
#include<shared_mutex>
#include<iostream>
static std::mutex cout_mtx;
class ThreadPool
{
public:
	//禁止拷贝和移动
	explicit ThreadPool(size_t thread_num = std::thread::hardware_concurrency());
	ThreadPool(const ThreadPool&) = delete;
	ThreadPool& operator=(const ThreadPool&) = delete;
	ThreadPool(ThreadPool&&) = delete;
	ThreadPool& operator=(ThreadPool&&) = delete;

	//提交任务
	template<typename F,typename...Args>
	auto enqueue(F&& f, Args&&...args) -> std::future<decltype(f(args...))> {
		using ReturnType = decltype(f(args...));
		auto task = std::make_shared<std::packaged_task<ReturnType()>>(
			std::bind(std::forward<F>(f), std::forward<Args>(args)...)
		);
		std::future<ReturnType> res = task->get_future();
		{
			std::unique_lock<std::mutex> lock(mtx_);
			if (!is_running_)
			{
				throw std::runtime_error("enqueue on stopped ThreadPool");
			}
			tasks_.emplace([task]() {
				try {
					(*task)();
				}
				catch (const std::exception& e)
				{
					std::lock_guard<std::mutex> lock(cout_mtx);
					std::cerr << "[Thread error] runtime_exception: " << e.what() << std::endl;
					std::cerr.flush();
				}
				catch (...)
				{
					std::lock_guard<std::mutex> lock(cout_mtx);
					std::cerr << "[Thread error] unknown_exception: " << std::endl;
					std::cerr.flush();
				}
				});
		}
		cv_.notify_one();
		return res;
	}

	//析构
	~ThreadPool();
private:
	std::vector<std::thread> workers_;//工作线程集合
	std::queue<std::function<void()>> tasks_;//任务队列
	std::mutex mtx_;//互斥锁
	std::condition_variable cv_;//线程等待/唤醒条件变量
	std::atomic<bool> is_running_;//线程运行状态（原子变量）
};
#endif