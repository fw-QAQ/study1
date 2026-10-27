#pragma once

#include <iostream>
#include <vector>
#include <queue>
#include <memory>
#include <functional>
#include <cstddef>
#include <stdexcept>

#include "Thread.hpp"
#include "Lock.hpp"
#include "Cond.hpp"
#include "Log.hpp"
class ThreadPool
{
public:
    explicit ThreadPool(std::size_t thread_count)
        : _thread_count(thread_count),
        _started(false),
        _stopping(false)
    {
        if (thread_count == 0)
        {
            throw std::invalid_argument("不能创建线程数量为0的线程池子");
        }
    }

    void Start()
    {

        if (_started || _stopping)
        {
            return;
        }

        for (std::size_t i = 0; i < _thread_count; i++)
        {
            auto ptr = std::make_unique<ThreadModule::Thread>(
                [this]()
                {
                    Worker();
                });
            _workers.emplace_back(std::move(ptr));
        }
        for (auto& worker : _workers)
        {
            if (!worker->Start())
            {
                throw std::invalid_argument("线程创建失败");
            }
        }
        LockModule::LockGuard guard(_mutex);
        _started = true;
        LOG(LogModule::LogLevel::INFO)
            << "线程池启动成功,工作线程数" << _thread_count;
    }

    void Submit(std::function<void()> task)
    {
        {
            LockModule::LockGuard guard(_mutex);
            if (!_started || _stopping)
            {
                throw std::runtime_error("线程池尚未启动或正在停止");
            }
            _tasks.push(std::move(task));
        }
        _cond.Notify();
        LOG(LogModule::LogLevel::DEBUG) << "任务成功提交";
    }

    void Worker()
    {

        while (true)
        {
            std::function<void()> task;
            {
                LockModule::LockGuard guard(_mutex);
                while (_tasks.empty() && !_stopping)
                {
                    _cond.Wait(_mutex);
                }
                if (_tasks.empty() && _stopping)
                {
                    break;
                }
                task = std::move(_tasks.front());

                _tasks.pop();
            }
            LOG(LogModule::LogLevel::DEBUG) << "工作线程成功获得任务";
            task();
            LOG(LogModule::LogLevel::DEBUG) << "工作线程完成获得任务";
        }
    }

    void Stop()
    {
        {
            LockModule::LockGuard guard(_mutex);
            if (_stopping || !_started)
            {
                return;
            }
            _stopping = true;
        }
        _cond.NotifyAll();
        for (auto& worker : _workers)
        {
            worker->Join();
        }

        {
            LockModule::LockGuard guard(_mutex);
            _started = false;
        }
        LOG(LogModule::LogLevel::INFO) << "线程池成功停止";
    }

    ~ThreadPool()
    {
        Stop();
    }

    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

private:
    std::size_t _thread_count;

    std::vector<std::unique_ptr<ThreadModule::Thread>> _workers;

    std::queue<std::function<void()>> _tasks;

    LockModule::Mutex _mutex;
    CondModule::Cond _cond;

    bool _started;
    bool _stopping;
};