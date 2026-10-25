
#pragma once

#include <pthread.h>
#include <functional>

namespace ThreadModule
{
    class Thread
    {
    private:
        pthread_t _id{};
        // 保存线程要执行的函数
        std::function<void()> _func;
        // 是否成功创建线程
        bool _started = false;

        // 是否已经被join回收
        bool _joined = false;

    private:
        static void* run(void* arg)
        {
            // TODO 1：
            // 将void* arg转换为Thread*指针
            Thread* self = static_cast<Thread*>(arg);
            // TODO 2：
            // 通过指针访问_func
            // 执行保存的线程任务
            self->_func();
            return nullptr;
        }

    public:
        explicit Thread(std::function<void()> func)
            :_func(func)
        {

        }

        bool Start()
        {
            if (_started)
            {
                return false;
            }
            if (pthread_create(&_id, nullptr, run, this) == 0)
            {
                _started = true;
                return true;
            }
            return false;

        }

        bool Join()
        {

            if (!_started || _joined)
            {
                return false;
            }

            int ret = pthread_join(_id, nullptr);
            if (ret != 0)
            {
                return false;
            }
            _joined = true;
            return true;
        }

        Thread(const Thread&) = delete;
        Thread& operator=(const Thread&) = delete;

        ~Thread()
        {

        }
    };
}