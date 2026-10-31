#pragma once

#include <iostream>
#include <string>
#include <cstdint>
#include <cerrno>
#include <cstring>
#include <stdexcept>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "Log.hpp"

constexpr uint16_t DEFAULT_PORT = 8888;
constexpr int DEFAULT_FD = -1;
constexpr int DEFAULT_SIZE = 1024;

class UdpServer
{
public:
    explicit UdpServer(uint16_t port = DEFAULT_PORT)
        : _port(port), _sockfd(DEFAULT_FD)
    {
    }

    void Init()
    {

        if ((_sockfd = socket(AF_INET, SOCK_DGRAM, 0)) == -1)
        {
            throw std::system_error(
                errno,
                std::generic_category(),
                "socket failed");
        }

        LOG(LogModule::LogLevel::INFO) << "Socket 创建成功";

        struct sockaddr_in local {};
        local.sin_family = AF_INET;
        local.sin_port = htons(_port);
        local.sin_addr.s_addr = INADDR_ANY;
        int ret = ::bind(
            _sockfd,
            reinterpret_cast<const sockaddr*>(&local),
            sizeof(local));
        if (ret == -1)
        {
            throw std::system_error(
                errno,
                std::generic_category(),
                "bind failed");
        }
        LOG(LogModule::LogLevel::INFO) << "Socket 绑定成功";
    }

    void Start()
    {
        constexpr std::size_t BUFFER_SIZE = 1024;

        char buffer[BUFFER_SIZE];

        while (true)
        {

            struct sockaddr_in peer {};
            socklen_t len = sizeof(peer);

            ssize_t n = recvfrom(_sockfd, buffer, sizeof(buffer) - 1, 0, reinterpret_cast<struct sockaddr*>(&peer), &len);
            if (n == -1)
            {
                throw std::system_error(
                    errno,
                    std::generic_category(),
                    "recvfrom failed");
            }

            buffer[n] = '\0';

            char ip[INET_ADDRSTRLEN];
            if (inet_ntop(
                AF_INET,
                &peer.sin_addr,
                ip,
                sizeof(ip)) == nullptr)
            {
                throw std::system_error(
                    errno,
                    std::generic_category(),
                    "inet_ntop failed");
            }
            uint16_t client_port = ntohs(peer.sin_port);
            LOG(LogModule::LogLevel::INFO)
                << "收到UDP数据报,客户端:"
                << ip << ":" << client_port
                << "，消息：" << buffer;

            // TODO 1：
            // 使用sendto()将收到的数据发送回客户端
            if (sendto(_sockfd, buffer, n,
                0, reinterpret_cast<struct sockaddr*>(&peer), len) == -1)
            {
                int saved_errno = errno;

                LOG(LogModule::LogLevel::ERROR)
                    << "UDP发送失败,errno=" << saved_errno;

                throw std::system_error(
                    saved_errno,
                    std::generic_category(),
                    "sendto failed");
            }
        }
    }

    ~UdpServer()
    {

        if (_sockfd != DEFAULT_FD)
        {
            close(_sockfd);
        }
    }

    UdpServer(const UdpServer&) = delete;
    UdpServer& operator=(const UdpServer&) = delete;

private:
    uint16_t _port;
    int _sockfd;
};