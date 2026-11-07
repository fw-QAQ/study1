#pragma once

#include <iostream>
#include <string>
#include <cstdint>
#include <cerrno>
#include <stdexcept>
#include <system_error>
#include <functional>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <pthread.h>

#include "ThreadPool.hpp"
#include "Log.hpp"
#include "nocopy.hpp"
#include "InetAddr.hpp"

class TcpPoolServer : public nocopy
{
public:
    explicit TcpPoolServer(uint16_t port)
        : _port(port),
        _listenfd(-1),
        _isrunning(false),
        _pool(4)
    {
    }


    void Init()
    {
        // 1. 创建监听 Socket
        _listenfd = ::socket(AF_INET, SOCK_STREAM, 0);
        _pool.Start();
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

    // =========================
    // 2. TCP 回显业务
    // 直接复用原 TcpServer::Service()
    // =========================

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

    // =========================
    // 3. TCP 服务主循环
    // 复用原 Start() 的 accept 部分
    // =========================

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

    // =========================
    // 4. 析构函数
    // 复用监听 Socket 资源管理
    // =========================

    ~TcpPoolServer()
    {
        if (_listenfd >= 0)
        {
            ::close(_listenfd);
            _listenfd = -1;
        }
    }

private:
    void PoolService(int sockfd, InetAddr addr)
    {
        try
        {
            LOG(LogModule::LogLevel::INFO)
                << "服务线程ID：" << pthread_self()
                << "，客户端：" << addr.PrintDebug();
            Service(sockfd);
        }
        catch (const std::exception& e)
        {
            LOG(LogModule::LogLevel::ERROR)
                << "工作线程处理客户端异常："
                << e.what();
        }
        catch (...)
        {
            LOG(LogModule::LogLevel::ERROR)
                << "工作线程发生未知异常";
        }

        close(sockfd);
    }

    void ProcessConnection(
        int sockfd,
        const sockaddr_in& peer)
    {


        using func_t = std::function<void()>;

        InetAddr addr(peer);

        func_t func = std::bind(
            &TcpPoolServer::PoolService,
            this,
            sockfd,
            addr);
        _pool.Submit(std::move(func));
    }

    // =========================
    // 8. 初始化失败时清理监听 Socket
    // =========================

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
    ThreadPool _pool;
};