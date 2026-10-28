
#pragma once

#include <semaphore.h>
#include <cerrno>
#include <system_error>

class Sem
{
public:
    // 构造函数：传入信号量初始值
    explicit Sem(unsigned int value)
    {

        if (sem_init(&_sem, 0, value) < 0)
        {
            throw std::system_error(
                errno,
                std::generic_category(),
                "sem_init failed"
            );
        }
    }

    // P操作：申请资源
    void P()
    {
        int ret;

        do
        {
            ret = sem_wait(&_sem);
        } while (ret == -1 && errno == EINTR);

        if (ret == -1)
        {
            throw std::system_error(
                errno,
                std::generic_category(),
                "sem_wait failed");
        }
    }

    void V()
    {

        if (sem_post(&_sem) < 0)
        {
            throw std::system_error(
                errno,
                std::generic_category(),
                "sem_post fail"
            );
        }
    }

    ~Sem()
    {
        sem_destroy(&_sem);
    }

    Sem(const Sem&) = delete;
    Sem& operator=(const Sem&) = delete;

private:
    sem_t _sem;
};
