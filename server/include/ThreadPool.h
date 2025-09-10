#ifndef M_THREAD_POOL_H
#define M_THREAD_POOL_H

#include "BlockingQueue.h"
#include <functional>
#include <future>
#include <memory>
class ThreadPool
{
private:
	std::vector<std::thread> threads;
	BlockingQueue<std::function<void()>> tasks;
	size_t threads_capacity;
	// 执行任务 循环的从阻塞队列里面取
	void worker_task() {
		while (true) {
			try {
				auto it = tasks.take();
				it();
			}
			catch (const std::runtime_error& e) {
				//std::cout << e.what() << std::endl;
				break;
			}
		}
	};

	// 释放线程
	void shutDown() {
		tasks.shutDown();
		for (int i = 0; i < threads_capacity; i++) {
			if (threads[i].joinable())
				threads[i].join();
		}
	};
public:
	signed getCapacity() {
		return this->threads_capacity;
	}
	ThreadPool() : ThreadPool(std::thread::hardware_concurrency()){	};
	// 指定线程数量
	ThreadPool(size_t cpcity) : threads_capacity(cpcity), tasks(256){
		if (threads_capacity == 0) {
			threads_capacity = std::thread::hardware_concurrency();
			if (threads_capacity == 0) threads_capacity = 1; // 备用方案
		}
		threads.reserve(threads_capacity);
		for (int i = 0; i < threads_capacity; i++) {
			threads.emplace_back(&ThreadPool::worker_task, this);
		}
	};

	// 删除拷贝和赋值
	ThreadPool(const ThreadPool&) = delete;
	ThreadPool& operator=(const ThreadPool&) = delete;

	~ThreadPool() {
		shutDown();
	};

	// 提交任务入口 也就是放入阻塞队列的入口
	template<typename F, typename... Args>
	auto submit(F&& f, Args&&... args) -> std::future<decltype(f(args...))> {
		using return_type = decltype(f(args...));

		// 包装为无参数的lambda
		auto a = [
			f_capture = std::forward<F>(f),
			arguments = std::make_tuple(std::forward<Args>(args)...)
		]() mutable -> return_type{
			return std::apply(f_capture, std::move(arguments));
		};

		// 包装成无返回值的package_task
		auto b = std::make_shared<std::packaged_task<return_type()>>(std::move(a));
		auto res = b->get_future();
		// 包装为可传入function<void()>类型
		tasks.put([b]() {
			(*b)();
			});
		return res;
	};
};

#endif // !M_THREAD_POOL_H
