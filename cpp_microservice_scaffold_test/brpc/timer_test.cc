#include <iostream>
#include <string>
#include <thread>
#include <chrono>

#include <butil/logging.h>
#include <butil/time.h>
#include <bthread/unstable.h>

// 1. 定时器回调函数
static void timer_func(void* arg)
{
    std::cout << "[Timer] timer callback" << std::endl;
}

int main()
{
    // 2. 定义定时器 ID
    bthread_timer_t timer_id;

    // 3. 计算 3 秒后的绝对时间
    auto abstime = butil::seconds_from_now(3);

    // 4. 注册定时任务
    int ret = bthread_timer_add(
        &timer_id,
        abstime,
        timer_func,
        nullptr
    );

    // 5. 判断注册是否成功
    if (ret != 0)
    {
        std::cout << "bthread_timer_add failed: "
                  << ret << std::endl;
        return -1;
    }

    std::cout << "[Main] 定时任务注册成功" << std::endl;

    std::cout << "[Main] 主线程开始等待 10 秒"
              << std::endl;

    // 6. 保持主线程运行，观察定时任务
    std::this_thread::sleep_for(
        std::chrono::seconds(10)
    );

    std::cout << "[Main] 主线程结束" << std::endl;

    return 0;
}