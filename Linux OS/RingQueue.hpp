
#pragma once

#include <vector>
#include <cstddef>
#include <stdexcept>

#include "Lock.hpp"
#include "Sem.hpp"

template <typename T>
class RingQueue
{
private:
    // 固定容量的底层数组
    std::vector<T> _ring_queue;

    // 队列最大容量
    std::size_t _cap;

    // 空闲位置计数
    Sem _room_sem;

    // 已有数据计数
    Sem _data_sem;

    // 下一个生产位置
    std::size_t _producer_step;

    // 下一个消费位置
    std::size_t _consumer_step;

    // 生产者之间的互斥锁
    LockModule::Mutex _producer_mutex;

    // 消费者之间的互斥锁
    LockModule::Mutex _consumer_mutex;

public:
    explicit RingQueue(std::size_t capacity)
        : _ring_queue(capacity),
        _cap(capacity),
        _room_sem(static_cast<unsigned int>(capacity)),
        _data_sem(0),
        _producer_step(0),
        _consumer_step(0)
    {

        if (capacity <= 0)
        {
            throw std::invalid_argument("capacity不能初始为0");
        }
    }

    // 生产者入队
    void Enqueue(const T& data)
    {

        _room_sem.P();
        {
            LockModule::LockGuard guard(_producer_mutex);

            _ring_queue[_producer_step++] = data;
            _producer_step %= _cap;

        }
        _data_sem.V();

    }

    // 消费者出队
    void Pop(T* out)
    {
        // TODO 8：
        // 检查out是否为nullptr
        if (out == nullptr)
        {
            throw std::invalid_argument("out不能是空指针");
        }
        _data_sem.P();
        {
            LockModule::LockGuard guatd(_consumer_mutex);
            *out = _ring_queue[_consumer_step++];
            _consumer_step %= _cap;
        }
        _room_sem.V();

    }
};
