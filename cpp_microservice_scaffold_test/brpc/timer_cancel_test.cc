#include <iostream>
#include <thread>
#include <chrono>
#include <cerrno>

#include <butil/time.h>
#include <bthread/unstable.h>

static void timer_func(void* arg)
{
    std::cout << "[Timer] 定时任务执行" << std::endl;
}

int main()
{
    bthread_timer_t timer_id;

    // 1. 注册 3 秒后执行的任务
    auto abstime = butil::seconds_from_now(3);

    int ret = bthread_timer_add(
        &timer_id,
        abstime,
        timer_func,
        nullptr
    );

    if (ret != 0)
    {
        std::cerr << "注册失败: " << ret << std::endl;
        return -1;
    }

    std::cout << "[Main] 定时任务注册成功" << std::endl;

    // 2. 只等待 1 秒
    std::this_thread::sleep_for(
        std::chrono::seconds(1)
    );

    // 3. 在任务执行前尝试取消
    ret = bthread_timer_del(timer_id);

    if (ret == 0)
    {
        std::cout << "[Main] 定时任务取消成功"
                  << std::endl;
    }
    else if (ret == 1)
    {
        std::cout << "[Main] 回调已开始执行"
                  << std::endl;
    }
    else if (ret == EINVAL)
    {
        std::cout << "[Main] 定时任务不存在或已完成"
                  << std::endl;
    }
    else
    {
        std::cout << "[Main] 取消失败: "
                  << ret << std::endl;
    }

    // 4. 等待足够长的时间，观察回调是否执行
    std::this_thread::sleep_for(
        std::chrono::seconds(4)
    );

    std::cout << "[Main] 程序结束" << std::endl;

    return 0;
}