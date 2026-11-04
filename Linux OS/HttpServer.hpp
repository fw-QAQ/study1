#pragma once

#include <iostream>
#include <string>
#include <cstdint>
#include <cerrno>
#include <stdexcept>
#include <system_error>
#include <sstream>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "Log.hpp"
#include "nocopy.hpp"
#include "InetAddr.hpp"

class HttpServer : public nocopy
{
public:
    explicit HttpServer(uint16_t port = 8080)
        : _port(port),
        _listenfd(-1)
    {
    }

    // 复用之前 TcpServer 的监听初始化
    void Init()
    {
        _listenfd = ::socket(AF_INET, SOCK_STREAM, 0);

        if (_listenfd < 0)
        {
            throw std::system_error(
                errno,
                std::generic_category(),
                "socket failed");
        }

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

        sockaddr_in local{};

        local.sin_family = AF_INET;
        local.sin_port = htons(_port);

        // 本地实验：只监听远程 Ubuntu 的回环地址
        local.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

        if (::bind(
            _listenfd,
            reinterpret_cast<const sockaddr*>(&local),
            sizeof(local)) < 0)
        {
            ThrowInitError("bind failed");
        }

        if (::listen(_listenfd, 6) < 0)
        {
            ThrowInitError("listen failed");
        }

        LOG(LogModule::LogLevel::INFO)
            << "HTTP服务器监听成功，端口："
            << _port;
    }

    // 复用之前 TcpServer 的 accept 主循环
    void Start()
    {
        while (true)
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
                    << "accept failed: "
                    << std::error_code(
                        saved_errno,
                        std::generic_category())
                    .message();

                continue;
            }

            try
            {
                InetAddr addr(peer);

                LOG(LogModule::LogLevel::INFO)
                    << "浏览器连接："
                    << addr.PrintDebug();

                Service(sockfd);
            }
            catch (const std::exception& e)
            {
                LOG(LogModule::LogLevel::ERROR)
                    << "HTTP请求处理异常："
                    << e.what();
            }
            catch (...)
            {
                LOG(LogModule::LogLevel::ERROR)
                    << "HTTP请求处理发生未知异常";
            }

            // 每个连接处理一次HTTP请求后关闭
            ::close(sockfd);
        }
    }

    ~HttpServer()
    {
        if (_listenfd >= 0)
        {
            ::close(_listenfd);
        }
    }

private:


    std::string ReadHttpRequest(int sockfd)
    {

        std::string request;

        char buffer[1024];

        constexpr std::size_t MAX_HEADER_SIZE = 16 * 1024;
        while (true)
        {
            ssize_t n = recv(sockfd, buffer, sizeof(buffer), 0);
            if (n == -1)
            {
                int saved_errno = errno;

                if (saved_errno == EINTR)
                {
                    continue;
                }

                throw std::system_error(
                    saved_errno,
                    std::generic_category(),
                    "recv failed");
            }
            else if (n == 0)
            {
                if (request.empty())
                {
                    return {};
                }
                throw std::runtime_error("传输时对端关闭连接");
            }
            else
            {
                request.append(buffer, n);
                std::size_t pos = request.find("\r\n\r\n");
                if (pos != std::string::npos)
                {
                    if (pos + 4 > MAX_HEADER_SIZE)
                    {
                        throw std::runtime_error("超过最大长度限制");
                    }
                    return request;
                }
                else if (request.size() > MAX_HEADER_SIZE)
                {
                    throw std::runtime_error("超过最大长度限制");
                }
                continue;
            }
        }

        return {};
    }



    std::string BuildHttpResponse(
        const std::string& request)
    {
        // TODO 1：
        // 从request提取请求行
        std::size_t pos = request.find("\r\n");
        std::string request_line = request.substr(0, pos);
        std::istringstream iss(request_line);

        std::string method;
        std::string path;
        std::string version;

        iss >> method >> path >> version;

        if (method != "GET")
        {
            throw std::runtime_error("本次只支持GET操作");
        }
        if (version != "HTTP/1.1")
        {
            throw std::runtime_error("本次实验只支持v1.1版本的http");
        }

        std::string body =
            "<html><body><h1>Hello World</h1>"
            "<h2>hello world</h2></body></html>";

        std::string response = "HTTP/1.1 200 OK\r\n";

        response += "Content-Type: text/html; charset=utf-8\r\n";
        response += "Content-Length: " + std::to_string(body.size()) + "\r\n";

        response += "Connection: close\r\n";
        response += "\r\n";

        response += body;
        return response;
    }



    void SendAll(
        int sockfd,
        const std::string& response)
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
                sent += m;
            }
            else if (m == 0)
            {
                LOG(LogModule::LogLevel::ERROR) << "发送失败";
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



    void Service(int sockfd)
    {

        std::string request = ReadHttpRequest(sockfd);

        LOG(LogModule::LogLevel::INFO) << "服务端收到一个HTTP请求: "
            << request;

        std::string response = BuildHttpResponse(request);
        if (response.empty())
        {
            throw std::runtime_error("构建空字符串");
            return;
        }
        SendAll(sockfd, response);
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
};