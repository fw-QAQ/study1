
#pragma once

#include <pthread.h>
#include<iostream>
#include <system_error>
namespace LockModule
{
    class Mutex
    {
    public:
        // 禁止复制互斥锁对象
        Mutex(const Mutex&) = delete;
        Mutex& operator=(const Mutex&) = delete;

        Mutex()
        {
            int ret = pthread_mutex_init(&_mutex, nullptr);

            if (ret != 0)
            {
                throw std::system_error(
                    ret,
                    std::generic_category(),
                    "pthread_mutex_init"
                );
            }
        }

        void Lock()
        {
            pthread_mutex_lock(&_mutex);
        }

        void Unlock()
        {
            pthread_mutex_unlock(&_mutex);
        }

        pthread_mutex_t* GetMutexOriginal()
        {
            return &_mutex;
        }

        ~Mutex()
        {
            pthread_mutex_destroy(&_mutex);
        }

    private:
        pthread_mutex_t _mutex;
    };


    class LockGuard
    {
    public:
        explicit LockGuard(Mutex& mutex)
            : _mutex(mutex)
        {
            _mutex.Lock();
        }

        ~LockGuard()
        {
            _mutex.Unlock();
        }

        // 禁止复制
        LockGuard(const LockGuard&) = delete;
        LockGuard& operator=(const LockGuard&) = delete;

    private:
        Mutex& _mutex;
    };
}
