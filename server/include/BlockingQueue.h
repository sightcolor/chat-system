// 避免在单个编译单元重复声明
#ifndef M_BLOCKING_QUEUE_H
#define M_BLOCKING_QUEUE_H
#include "Common.h"
#include <optional>

// 模板的定义一般放在头文件里面
template<typename T>
class BlockingQueue
{
private:
	std::queue<T> m_queue;
	std::size_t m_capacity;
	bool is_working;
	//定义锁和条件变量
	std::mutex mtx_queue;
	std::condition_variable cv_not_full;
	std::condition_variable cv_not_empty;
public:
	BlockingQueue():m_capacity(5){};
	BlockingQueue(size_t capacity) : m_capacity(capacity), is_working(true) {};
	~BlockingQueue() {
		shutDown();
	};
	bool empty() {
		return m_queue.empty();
	}
	void shutDown() {
		{
			std::unique_lock<std::mutex> lock(mtx_queue);
			is_working = false;
		}
		cv_not_empty.notify_all();
		cv_not_full.notify_all();
	}

	void openUp() {
		{
			std::unique_lock<std::mutex> lock(mtx_queue);
			is_working = true;
		}
		cv_not_empty.notify_all();
		cv_not_full.notify_all();
	}
	// 非阻塞的尝试拿一个元素
	std::optional<T> try_take() {
		// 获取锁
		std::unique_lock<std::mutex> lock(mtx_queue);
		if (m_queue.empty())
			return std::nullopt;
		T out = std::move(m_queue.front());
		m_queue.pop();
		cv_not_full.notify_one();
		return out;
	}

	bool put(T item) {
		std::unique_lock<std::mutex> lock(mtx_queue);
		cv_not_full.wait(lock, [this]()->bool {
			return m_queue.size() < m_capacity || !is_working;
			});
		if (!is_working) {
			return false;
		}
		// 开始生产任务
		m_queue.push(item);
		// 通知一个消费者
		cv_not_empty.notify_one();
		return true;
	}

	T take() {
		std::unique_lock<std::mutex> lock(mtx_queue);
		cv_not_empty.wait(lock, [this]()->bool {
			return !m_queue.empty() || !is_working;
			});
		if (!is_working && m_queue.empty()) {
			// 抛出一个异常 外部执行消费任务的时候捕获到异常就知道该停止了
			throw std::runtime_error("Queue is shut down and empty");
		}
		T item = m_queue.front();
		m_queue.pop();
		cv_not_full.notify_one();
		return item;
	}
};

#endif 
