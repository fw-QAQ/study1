#pragma once

#include <iostream>
#include <string>
#include <cstdint>
#include <cerrno>
#include <stdexcept>
#include <system_error>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>

#include "Log.hpp"
#include "nocopy.hpp"
#include "InetAddr.hpp"

class TcpThreadServer : public nocopy
{
public:
    explicit TcpThreadServer(uint16_t port)
        : _port(port),
        _listenfd(-1),
        _isrunning(false)
    {
    }



    void Init()
    {
        // 1. 创建监听 Socket
        _listenfd = ::socket(AF_INET, SOCK_STREAM, 0);

        if (_listenfd < 0)
        {
            throw std::system_error(
                errno,
                std::generic_category(),
                "socket failed");
        }

        LOG(LogModule::LogLevel::INFO)
            << "Socket 创建成功，fd：" << _listenfd;

        // 2. 设置地址重用
        int opt = 1;

        if (::setsockopt(
            _listenfd,
            SOL_SOCKET,
            SO_REUSEADDR,
            &opt,
            sizeof(opt)) < 0)
        {
            ThrowInitError("setsockopt failed");
        }

        // 3. 初始化服务器地址
        sockaddr_in local{};

        local.sin_family = AF_INET;
        local.sin_port = htons(_port);
        local.sin_addr.s_addr = htonl(INADDR_ANY);

        // 4. 绑定 Socket
        if (::bind(
            _listenfd,
            reinterpret_cast<const sockaddr*>(&local),
            sizeof(local)) < 0)
        {
            ThrowInitError("bind failed");
        }

        LOG(LogModule::LogLevel::INFO)
            << "Socket 绑定成功，端口：" << _port;

        // 5. 启动监听
        if (::listen(_listenfd, 6) < 0)
        {
            ThrowInitError("listen failed");
        }

        LOG(LogModule::LogLevel::INFO)
            << "TCP 多线程服务器监听成功";
    }



    void Service(int sockfd)
    {
        char buffer[1024];

        while (true)
        {
            ssize_t n = ::read(
                sockfd,
                buffer,
                sizeof(buffer));

            if (n > 0)
            {
                std::string request(
                    buffer,
                    static_cast<std::size_t>(n));

                LOG(LogModule::LogLevel::INFO)
                    << "客户端发送：" << request;

                std::string response =
                    "server echo# " + request;

                std::size_t sent = 0;

                // 处理部分发送
                while (sent < response.size())
                {
                    ssize_t m = ::send(
                        sockfd,
                        response.data() + sent,
                        response.size() - sent,
                        MSG_NOSIGNAL);

                    if (m > 0)
                    {
                        sent += static_cast<std::size_t>(m);
                    }
                    else if (m == 0)
                    {
                        throw std::runtime_error(
                            "send returned 0");
                    }
                    else
                    {
                        int saved_errno = errno;

                        if (saved_errno == EINTR)
                        {
                            continue;
                        }

                        throw std::system_error(
                            saved_errno,
                            std::generic_category(),
                            "send failed");
                    }
                }
            }
            else if (n == 0)
            {
                LOG(LogModule::LogLevel::INFO)
                    << "对端发送方向已经正常关闭";

                break;
            }
            else
            {
                int saved_errno = errno;

                if (saved_errno == EINTR)
                {
                    continue;
                }

                throw std::system_error(
                    saved_errno,
                    std::generic_category(),
                    "read failed");
            }
        }
    }



    void Start()
    {
        _isrunning = true;

        while (_isrunning)
        {
            sockaddr_in peer{};
            socklen_t len = sizeof(peer);

            int sockfd = ::accept(
                _listenfd,
                reinterpret_cast<sockaddr*>(&peer),
                &len);

            if (sockfd < 0)
            {
                int saved_errno = errno;

                if (saved_errno == EINTR)
                {
                    continue;
                }

                LOG(LogModule::LogLevel::ERROR)
                    << "accept 失败："
                    << std::error_code(
                        saved_errno,
                        std::generic_category())
                    .message();

                continue;
            }

            // 复用 InetAddr 打印客户端地址
            // 如果日志准备阶段失败，关闭尚未交给工作线程的 Socket
            try
            {
                InetAddr addr(peer);

                LOG(LogModule::LogLevel::INFO)
                    << "TCP 客户端连接成功："
                    << addr.PrintDebug();
            }
            catch (...)
            {
                ::close(sockfd);
                throw;
            }

            ProcessConnection(sockfd, peer);
        }
    }


    ~TcpThreadServer()
    {
        if (_listenfd >= 0)
        {
            ::close(_listenfd);
            _listenfd = -1;
        }
    }

private:


    struct ThreadData
    {
        TcpThreadServer* server;
        int sockfd;
        sockaddr_in peer;
    };


    static void* ThreadRoutine(void* arg)
    {

        ThreadData* content = static_cast<ThreadData*>(arg);

        TcpThreadServer* server = content->server;
        int sockfd = content->sockfd;
        struct sockaddr_in peer = content->peer;
        try
        {
            InetAddr addr(peer);
            LOG(LogModule::LogLevel::INFO)
                << "服务线程ID：" << pthread_self()
                << "，客户端：" << addr.PrintDebug();
            server->Service(sockfd);
        }
        catch (const std::exception& e)
        {
            LOG(LogModule::LogLevel::ERROR)
                << "线程处理客户端异常："
                << e.what();
        }
        catch (...)
        {
            LOG(LogModule::LogLevel::ERROR)
                << "子进程发生未知异常";
        }

        close(sockfd);

        delete content;
        return nullptr;
    }


    void ProcessConnection(
        int sockfd,
        const sockaddr_in& peer)
    {
        ThreadData* arg = new ThreadData;
        arg->peer = peer;
        arg->server = this;
        arg->sockfd = sockfd;

        pthread_t tid;
        int ret = pthread_create(&tid, nullptr, ThreadRoutine, arg);
        if (ret != 0)
        {
            LOG(LogModule::LogLevel::ERROR)
                << "pthread_create failed: "
                << std::error_code(
                    ret,
                    std::generic_category())
                .message();

            delete arg;
            close(sockfd);
            return;
        }
        int detach_ret = pthread_detach(tid);
        if (detach_ret != 0)
        {
            LOG(LogModule::LogLevel::ERROR) << "错误码: " << detach_ret;
            pthread_join(tid, nullptr);
        }
    }



    [[noreturn]]
    void ThrowInitError(const char* operation)
    {
        int saved_errno = errno;

        if (_listenfd >= 0)
        {
            ::close(_listenfd);
            _listenfd = -1;
        }

        throw std::system_error(
            saved_errno,
            std::generic_category(),
            operation);
    }

private:
    uint16_t _port;
    int _listenfd;
    bool _isrunning;
};