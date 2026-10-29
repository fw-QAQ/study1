
#pragma once

#include <queue>
#include <cstddef>
#include <stdexcept>

#include "Lock.hpp"
#include "Cond.hpp"

template <typename T>
class BlockQueue
{
private:
    // 底层数据队列
    std::queue<T> _queue;

    // 队列容量
    std::size_t _capacity;

    // 保护共享队列的互斥锁
    LockModule::Mutex _mutex;

    // 生产者等待条件变量
    CondModule::Cond _producer_cond;

    // 消费者等待条件变量
    CondModule::Cond _consumer_cond;

private:
    // 判断队列是否已满
    // 约定：调用时必须已经持有_mutex
    bool IsFull() const
    {
        return _queue.size() >= _capacity;
    }

    // 判断队列是否为空
    // 约定：调用时必须已经持有_mutex
    bool IsEmpty() const
    {
        return _queue.empty();
    }

public:
    // 构造函数
    explicit BlockQueue(std::size_t capacity)
        : _capacity(capacity)
    {
        if (_capacity == 0)
        {
            throw std::invalid_argument("队列容量不能为0");
        }
    }

    // 生产者入队
    void Enqueue(const T& data)
    {
        LockModule::LockGuard Lock(_mutex);
        while (IsFull())
        {
            _producer_cond.Wait(_mutex);
        }
        _queue.push(data);
        _consumer_cond.Notify();
    }

    // 消费者出队
    void Pop(T* out)
    {
        if (out == nullptr)
        {
            throw std::invalid_argument("Pop: out cannot be nullptr");
        }

        LockModule::LockGuard Lock(_mutex);
        while (IsEmpty())
        {
            _consumer_cond.Wait(_mutex);
        }
        *out = _queue.front();
        _queue.pop();
        _producer_cond.Notify();
    }
};
