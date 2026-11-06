#pragma once

#include <iostream>
#include <string>
#include <cstdint>
#include <cerrno>
#include <cstring>
#include <system_error>

#include <sys/types.h>
#include <sys/wait.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <signal.h>

#include "Log.hpp"
#include "nocopy.hpp"
#include "InetAddr.hpp"
constexpr int DEFAULT_BACKLOG = 6;
constexpr int DEFAULT_FD = -1;

class TcpServer : public nocopy
{
public:
    explicit TcpServer(uint16_t port)
        : _port(port),
        _listenfd(DEFAULT_FD),
        _isrunning(false)
    {
    }


    void Init()
    {
        InitSignal();
        _listenfd = socket(AF_INET, SOCK_STREAM, 0);
        if (_listenfd == -1)
        {

            throw std::system_error(
                errno,
                std::generic_category(),
                "socket failed");
        }
        LOG(LogModule::LogLevel::INFO) << "socket 创建成功";

        struct sockaddr_in local {};
        local.sin_family = AF_INET;
        local.sin_port = htons(_port);
        local.sin_addr.s_addr = INADDR_ANY;

        int ret = ::bind(_listenfd, reinterpret_cast<const sockaddr*>(&local), sizeof(local));

        if (ret == -1)
        {
            throw std::system_error(
                errno,
                std::generic_category(),
                "bind failed");
        }

        LOG(LogModule::LogLevel::INFO) << "Socket 绑定成功";

        if (listen(_listenfd, DEFAULT_BACKLOG) == -1)
        {
            throw std::system_error(
                errno,
                std::generic_category(),
                "listen failed");
        }
        LOG(LogModule::LogLevel::INFO) << "TCP服务器监听成功";
    }

    void Service(int sockfd)
    {
        constexpr std::size_t BUFFER_SIZE = 1024;

        char buffer[BUFFER_SIZE];

        while (true)
        {

            ssize_t n = read(sockfd, buffer, sizeof(buffer));

            if (n > 0)
            {
                std::string request(
                    buffer,
                    static_cast<std::size_t>(n));

                LOG(LogModule::LogLevel::INFO)
                    << "客户端发送：" << request;

                std::string response = "server echo# " + request;

                std::size_t sent = 0;

                while (sent < response.size())
                {
                    ssize_t m = send(
                        sockfd,
                        response.data() + sent,
                        response.size() - sent,
                        MSG_NOSIGNAL);

                    if (m > 0)
                    {
                        sent += m;
                    }
                    else if (m == 0)
                    {
                        LOG(LogModule::LogLevel::ERROR) << "发送失败";
                        return;
                    }
                    else
                    {
                        int saved_errno = errno;

                        if (saved_errno == EINTR)
                        {
                            continue;
                        }
                        LOG(LogModule::LogLevel::ERROR)
                            << "TCP通信失败："
                            << std::error_code(
                                saved_errno,
                                std::generic_category())
                            .message();
                        throw std::system_error(
                            saved_errno,
                            std::generic_category(),
                            "write failed");
                    }
                }
            }
            else if (n == 0)
            {
                LOG(LogModule::LogLevel::INFO) << "端发送方向已经正常关闭";
                break;
            }
            else
            {
                int saved_errno = errno;
                if (saved_errno == EINTR)
                {
                    continue;
                }
                LOG(LogModule::LogLevel::ERROR) << errno;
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

            struct sockaddr_in peer {};
            socklen_t len = sizeof(peer);

            int sockfd = accept(_listenfd, reinterpret_cast<sockaddr*>(&peer), &len);

            if (sockfd == -1)
            {
                int saved_errno = errno;

                if (saved_errno == EINTR)
                {
                    continue;
                }

                throw std::system_error(
                    saved_errno,
                    std::generic_category(),
                    "accept failed");
            }
            InetAddr client(peer);

            LOG(LogModule::LogLevel::INFO)
                << "TCP客户端连接成功，客户端："
                << client.PrintDebug();

            ProcessConnection(sockfd, peer);
            ::close(sockfd);
        }
    }

    ~TcpServer()
    {
        if (_listenfd != -1)
        {
            close(_listenfd);
        }
    }
    void InitSignal()
    {
        struct sigaction sa {};
        sa.sa_handler = SigchldHandler;

        sigemptyset(&sa.sa_mask);

        sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;

        if (sigaction(SIGCHLD, &sa, nullptr) < 0)
        {
            int saved_errno = errno;

            throw std::system_error(
                saved_errno,
                std::generic_category(),
                "sigaction failed");
        }
    }
    void ProcessConnection(
        int sockfd,
        const sockaddr_in& peer)
    {

        pid_t pid = fork();
        if (pid < 0)
        {
            int saved_errno = errno;
            LOG(LogModule::LogLevel::ERROR)
                << "fork失败："
                << std::error_code(
                    saved_errno,
                    std::generic_category())
                .message();
            close(sockfd);
            throw std::system_error(
                saved_errno,
                std::generic_category(),
                "fork failed");
        }
        else if (pid == 0)
        {
            int exit_code = 0;
            try
            {
                close(_listenfd);
                InetAddr addr(peer);
                LOG(LogModule::LogLevel::INFO)
                    << "服务子进程PID：" << getpid()
                    << "，客户端：" << addr.PrintDebug();
                Service(sockfd);
            }
            catch (const std::exception& e)
            {
                LOG(LogModule::LogLevel::ERROR)
                    << "子进程处理客户端异常："
                    << e.what();
                exit_code = 1;
            }
            catch (...)
            {
                LOG(LogModule::LogLevel::ERROR)
                    << "子进程发生未知异常";
                exit_code = 1;
            }
            close(sockfd);
            _exit(exit_code);
        }
        else
        {
            close(sockfd);

            return;
        }
    }
private:
    static void SigchldHandler(int signo)
    {
        int saved_errno = errno;
        (void)signo;
        while (true)
        {
            int ret = waitpid(-1, nullptr, WNOHANG);
            if (ret == 0)
            {
                break;
            }
            else if (ret == -1)
            {
                if (errno == EINTR)
                {
                    continue;
                }
                break;
            }
        }

        errno = saved_errno;
    }

private:
    uint16_t _port;

    // 监听Socket
    int _listenfd;

    bool _isrunning;
};