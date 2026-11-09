#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <cstdint>
#include <cerrno>
#include <system_error>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "Selector.hpp"
#include "InetAddr.hpp"
#include "Log.hpp"
#include "nocopy.hpp"
constexpr int DEFAULT_BACKLOG = 6;
constexpr int DEFAULT_FD = -1;


using Handler = std::function<
    void(const std::string&, std::string*)>;

class TcpSelectServer : public nocopy
{
public:
    explicit TcpSelectServer(
        uint16_t port,
        Handler handler)
        : _port(port),
        _listenfd(-1),
        _handler(std::move(handler))
    {
    }

    void Init()
    {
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

    void Start()
    {

        _selector.Add(_listenfd);
        while (true)
        {
            std::vector<int> ready;

            if (!_selector.Wait(&ready))
            {
                throw std::runtime_error(
                    "监听Socket加入Selector失败");
            }
            for (auto fd : ready)
            {
                if (fd == _listenfd)
                {
                    AcceptReady();
                }
                else
                {
                    HandleReadReady(fd);
                }
            }
        }
    }

private:
    void AcceptReady()
    {

        sockaddr_in peer{};
        socklen_t len = sizeof(peer);
        int sockfd = accept(
            _listenfd,
            reinterpret_cast<sockaddr*>(&peer),
            &len);

        if (sockfd < 0)
        {
            int saved_errno = errno;
            if (saved_errno == EINTR)
            {
                return;
            }
            LOG(LogModule::LogLevel::ERROR)
                << "accept 失败,错误码:" << saved_errno;
            return;
        }
        InetAddr client(peer);
        LOG(LogModule::LogLevel::INFO)
            << "TCP客户端连接成功，客户端："
            << client.PrintDebug();
        if (!_selector.Add(sockfd))
        {
            LOG(LogModule::LogLevel::ERROR)
                << "客户端fd=" << sockfd
                << "加入Selector失败";

            close(sockfd);
            return;
        }
    }

    void HandleReadReady(int fd)
    {
        constexpr std::size_t BUFFER_SIZE = 1024;

        char buffer[BUFFER_SIZE];

        ssize_t n = recv(fd, buffer, sizeof(buffer), 0);

        if (n > 0)
        {
            std::string request(buffer, n);
            std::string response;

            try
            {
                _handler(request, &response);
                SendAll(fd, response);
            }
            catch (const std::exception& e)
            {
                LOG(LogModule::LogLevel::ERROR)
                    << "发送失败：" << e.what();

                RemoveClient(fd);
                return;
            }
        }
        else if (n == 0)
        {
            RemoveClient(fd);
            return;
        }
        else
        {
            int saved_errno = errno;

            if (saved_errno == EINTR)
            {
                return;
            }
            RemoveClient(fd);
            LOG(LogModule::LogLevel::ERROR)
                << "客户端fd=" << fd
                << "读取失败："
                << std::error_code(
                    saved_errno,
                    std::generic_category())
                .message();
            RemoveClient(fd);
            return;
        }

        return;
    }

    void RemoveClient(int fd)
    {

        _selector.Del(fd);
        close(fd);
        LOG(LogModule::LogLevel::INFO)
            << "客户端断开连接";
    }
    void SendAll(int sockfd, const std::string& response)
    {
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
                sent += static_cast<std::size_t>(m);
            }
            else if (m == 0)
            {
                throw std::runtime_error(
                    "send returned 0: no progress");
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
                    "send failed");
            }
        }
    }

private:
    uint16_t _port;
    int _listenfd;

    Selector _selector;
    Handler _handler;
};