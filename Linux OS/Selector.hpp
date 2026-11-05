#pragma once

#include <iostream>
#include <vector>
#include <unordered_set>
#include <cerrno>
#include <sys/select.h>
#include <algorithm>

#include "Log.hpp"

class Selector
{
public:
    Selector()
        : _maxfd(-1)
    {
        FD_ZERO(&_readfds);
    }

    // 将文件描述符加入监视集合
    bool Add(int fd)
    {

        if (fd < 0 || fd >= FD_SETSIZE)
        {
            LOG(LogModule::LogLevel::ERROR)
                << "非法fd：" << fd
                << "，有效范围为[0, "
                << FD_SETSIZE - 1 << "]";
            return false;
        }

        if (_fds.find(fd) == _fds.end())
        {
            FD_SET(fd, &_readfds);
            _fds.emplace(fd);
            _maxfd = std::max(_maxfd, fd);
            return true;
        }

        return false;
    }

    // 删除不再需要监视的文件描述符
    bool Del(int fd)
    {

        auto pos = _fds.find(fd);
        if (pos == _fds.end())
        {
            return false;
        }

        FD_CLR(fd, &_readfds);
        _fds.erase(fd);

        if (_maxfd == fd)
        {
            _maxfd = -1;
            for (auto tmp : _fds)
            {
                _maxfd = std::max(tmp, _maxfd);
            }
        }
        return true;
    }

    // 等待并收集读就绪的文件描述符
    bool Wait(std::vector<int>* ready)
    {

        ready->clear();

        if (_maxfd == -1)
        {
            LOG(LogModule::LogLevel::ERROR)
                << "当前没有需要监视的文件描述符";
            return false;
        }

        while (true)
        {
            fd_set tmp = _readfds;
            int ret = select(_maxfd + 1, &tmp, nullptr, nullptr, nullptr);
            if (ret == -1)
            {
                int saved_errno = errno;
                if (saved_errno == EINTR)
                {
                    continue;
                }

                LOG(LogModule::LogLevel::ERROR)
                    << "select失败："
                    << std::error_code(
                        saved_errno,
                        std::generic_category())
                    .message();
                return false;
            }
            else if (ret == 0)
            {
                LOG(LogModule::LogLevel::ERROR)
                    << "超时";
                return false;
            }
            for (auto fd : _fds)
            {
                if (FD_ISSET(fd, &tmp))
                {
                    ready->push_back(fd);
                }
            }
            return true;
        }
    }

private:
    fd_set _readfds;

    int _maxfd;

    // 保存全部正在监视的描述符
    std::unordered_set<int> _fds;
};