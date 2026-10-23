
#include <iostream>
#include <functional>
#include <thread>
#include <chrono>

#include "Lock.hpp"
#include "Cond.hpp"
#include "Thread.hpp"
#include "BlockQueue.hpp"

// ==================== 实验参数 ====================

// 生产者数量
constexpr int PRODUCER_NUM = 2;

// 消费者数量
constexpr int CONSUMER_NUM = 2;

// 每个生产者生产的任务数
constexpr int TASK_PER_PRODUCER = 10;

// 队列容量
constexpr int QUEUE_CAPACITY = 5;

// 结束标记
constexpr int STOP_TASK = -1;

struct Statistics
{
    int produced = 0;
    int consumed = 0;

    // 保护统计变量
    LockModule::Mutex mutex;
};

// 保护多线程控制台输出
LockModule::Mutex cout_mutex;



void Producer(
    int producer_id,
    BlockQueue<int>& queue,
    Statistics& stats)
{

    for (int i = 0; i < TASK_PER_PRODUCER; i++)
    {
        int task_id = (producer_id - 1) * TASK_PER_PRODUCER + i + 1;
        queue.Enqueue(task_id);
        {
            LockModule::LockGuard Lock(stats.mutex);
            stats.produced++;
        }

        {
            LockModule::LockGuard guard(cout_mutex);
            std::cout << "[" << producer_id << "]" << "制造了一个任务: 任务id是 " << task_id << std::endl;
        }
        std::this_thread::sleep_for(
            std::chrono::milliseconds(100));
    }


    std::cout << "生产完成" << std::endl;
}

// ==================== 消费者 ====================

void Consumer(
    int consumer_id,
    BlockQueue<int>& queue,
    Statistics& stats)
{
    // TODO 8：
    // 使用循环持续消费
    while (true)
    {
        int task_id;
        queue.Pop(&task_id);
        if (task_id == STOP_TASK)
        {
            break;
        }
        {
            LockModule::LockGuard guard(stats.mutex);
            stats.consumed++;
        }

        {
            LockModule::LockGuard guard(cout_mutex);
            std::cout << "[" << consumer_id << "]" << "获得了一个任务: 任务id是 " << task_id << std::endl;
        }
        std::this_thread::sleep_for(
            std::chrono::milliseconds(100));
    }


    std::cout << "消费完成" << std::endl;
}

// ==================== 主函数 ====================

int main()
{
    // TODO 16：
    // 创建容量为QUEUE_CAPACITY的BlockQueue<int>
    BlockQueue<int> queue(QUEUE_CAPACITY);
    Statistics stats;
    auto task1 = std::bind(Producer, 1, std::ref(queue), std::ref(stats));
    auto task2 = std::bind(Producer, 2, std::ref(queue), std::ref(stats));
    ThreadModule::Thread producer1(task1);
    ThreadModule::Thread producer2(task2);

    ThreadModule::Thread consumer1([&]()
        { Consumer(0, queue, stats); });
    ThreadModule::Thread consumer2([&]()
        { Consumer(1, queue, stats); });

    if (!consumer1.Start())
    {
        std::cerr << "消费者1启动失败" << std::endl;
    }
    if (!consumer2.Start())
    {
        std::cerr << "消费者2启动失败" << std::endl;
    }

    if (!producer1.Start())
    {
        std::cerr << "生产者1启动失败" << std::endl;
    }
    if (!producer2.Start())
    {
        std::cerr << "生产者2启动失败" << std::endl;
    }

    producer1.Join();
    producer2.Join();

    for (int i = 0; i < CONSUMER_NUM; i++)
    {
        queue.Enqueue(STOP_TASK);
    }

    consumer1.Join();
    consumer2.Join();

    std::cout << stats.produced << std::endl;
    std::cout << stats.consumed << std::endl;

    return (stats.produced == 20 && stats.consumed == 20) ? 0 : 1;
}