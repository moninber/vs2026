#include<iostream>
#include"ThreadPool.h"
#include<vector>
#include<chrono>
#include<thread>
using namespace std;
int main()
{
	ThreadPool pool;

	//测试异常
	auto err_future = pool.enqueue([]() {
		this_thread::sleep_for(chrono::milliseconds(10));
		throw runtime_error("Thread test error");
		});
	this_thread::sleep_for(chrono::milliseconds(50));
	//测试多任务执行
	vector<future<int>> results;
	for (int i = 0; i < 1000; i++)
	{
		results.emplace_back(
			pool.enqueue([i]() {
				this_thread::sleep_for(chrono::milliseconds(100));
				lock_guard<mutex> lock(cout_mtx);
				cout << "Task " << i << " executed by Thread" << this_thread::get_id() << endl;
				cout.flush();
				return i * i;
				})
		);
	}
	cout << "Test wait..." << endl;
	for (auto& res : results)
	{
		res.wait();
	}
	try {
		cout << "Test results: " << endl;
		for (auto& res : results)
		{
			cout << res.get() << " ";
		}
		cout << endl;
		err_future.get();
	}
	catch (const exception& e)
	{
		lock_guard<mutex> lock(cout_mtx);
		cout << "[Thread_error] runtime_exception: " << e.what() << endl;
	}
	catch (...)
	{
		lock_guard<mutex> lock(cout_mtx);
		cout << "[Thread_error] unknown_exception!!!" << endl;
	}
	
	
	this_thread::sleep_for(chrono::seconds(3));
	
	//测试析构的自动清理
	cout << "All tasks completed,ThreadPool will be destroyed" << endl;

	return 0;
}