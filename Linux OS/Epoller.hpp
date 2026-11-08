#pragma once

#include <sys/epoll.h>
#include <unistd.h>
#include <cerrno>
#include <cstdint>
#include <array>
#include <vector>
#include <system_error>
#include <stdexcept>

#include "nocopy.hpp"
#include "Log.hpp"

class Epoller : public nocopy
{
public:
    static constexpr int MAX_EVENTS = 128;

    Epoller()
        : _epfd(-1)
    {
    }

    void Init()
    {

        _epfd = epoll_create1(EPOLL_CLOEXEC);
        if (_epfd == -1)
        {
            int saved_errno = errno;
            LOG(LogModule::LogLevel::FATAL) << "epoll 创建失败";
            throw std::system_error(saved_errno, std::generic_category(), "epoll fail");
        }
    }

    bool Add(int fd, uint32_t events)
    {

        if (Control(EPOLL_CTL_ADD, fd, events))
        {
            return true;
        }
        return false;
    }

    bool Mod(int fd, uint32_t events)
    {

        if (Control(EPOLL_CTL_MOD, fd, events))
        {
            return true;
        }

        return false;
    }

    bool Del(int fd)
    {

        if (!epoll_ctl(_epfd, EPOLL_CTL_DEL, fd, nullptr))
        {
            return true;
        }

        return false;
    }

    void Wait(std::vector<epoll_event>* ready)
    {

        ready->clear();
        std::array<epoll_event, MAX_EVENTS> events{};
        while (true)
        {
            int ret = epoll_wait(_epfd, events.data(), MAX_EVENTS, -1);
            if (ret < 0)
            {

                int saved_errno = errno;
                if (saved_errno == EINTR)
                {
                    continue;
                }
                else
                {
                    LOG(LogModule::LogLevel::FATAL) << "epoll wait失败";
                    throw std::system_error(saved_errno, std::generic_category(), "epoll wait fail");
                }

            }

            for (int i = 0; i < ret; i++)
            {
                ready->push_back(events[i]);
            }
            return;
        }
    }

    ~Epoller()
    {
        if (_epfd > -1)
        {
            close(_epfd);
        }
    }

private:
    bool Control(
        int op,
        int fd,
        uint32_t events)
    {
        epoll_event ev{};

        ev.events = events;

        ev.data.fd = fd;

        if (!epoll_ctl(_epfd, op, fd, &ev))
        {
            return true;
        }

        return false;
    }

private:
    int _epfd;
};