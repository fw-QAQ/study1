#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <algorithm>
#include <utility>
#include <cstdint>
#include <cerrno>
#include <stdexcept>
#include <system_error>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/epoll.h>
#include <fcntl.h>
#include <unistd.h>

#include "Epoller.hpp"
#include "InetAddr.hpp"
#include "Log.hpp"
#include "nocopy.hpp"

using Handler = std::function<
    void(const std::string&, std::string*)>;

struct Connection
{
    std::string inbuf;
    std::string outbuf;
    std::size_t send_offset = 0;
    bool read_eof = false;
};

class TcpEpollServer : public nocopy
{
public:
    TcpEpollServer(
        uint16_t port,
        Handler handler)
        : _port(port),
        _listenfd(-1),
        _handler(std::move(handler))
    {
    }

    void Init()
    {

        _listenfd = ::socket(AF_INET, SOCK_STREAM, 0);
        if (_listenfd == -1)
        {
            int saved_errno = errno;

            throw std::system_error(saved_errno, std::generic_category(), "socket failed");
        }
        int opt = 1;
        if (::setsockopt(_listenfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) != 0)
        {
            int saved_errno = errno;
            LOG(LogModule::LogLevel::ERROR) << "setsockopt 调用失败";
            throw std::system_error(saved_errno, std::generic_category(), "setsockopt failed");
        }

        sockaddr_in local{};
        local.sin_family = AF_INET;
        local.sin_port = htons(_port);
        local.sin_addr.s_addr = htonl(INADDR_ANY);
        InetAddr addr(local);

        LOG(LogModule::LogLevel::INFO)
            << "服务器监听地址：" << addr.PrintDebug();
        if (::bind(
            _listenfd,
            reinterpret_cast<const sockaddr*>(&local),
            sizeof(local)) < 0)
        {
            int saved_errno = errno;
            LOG(LogModule::LogLevel::ERROR) << "bind 调用失败";
            throw std::system_error(saved_errno, std::generic_category(), "bind failed");
        }

        LOG(LogModule::LogLevel::INFO) << "Socket 绑定成功";

        if (listen(_listenfd, 6) == -1)
        {
            throw std::system_error(
                errno,
                std::generic_category(),
                "listen failed");
        }
        LOG(LogModule::LogLevel::INFO) << "TCP服务器监听成功";

        SetNonBlocking(_listenfd);

        LOG(LogModule::LogLevel::INFO) << "TCP服务器初始化成功日志";
    }

    void Start()
    {
        _epoller.Init();

        if (!_epoller.Add(_listenfd, EPOLLIN | EPOLLET))
        {
            int saved_errno = errno;

            throw std::system_error(
                saved_errno,
                std::generic_category(),
                "epoll add listenfd failed");
        }

        while (true)
        {
            std::vector<epoll_event> ready;
            _epoller.Wait(&ready);

            for (const auto& event : ready)
            {
                int fd = event.data.fd;
                uint32_t events = event.events;

                if (fd == _listenfd)
                {
                    // 只有监听Socket的致命事件才使服务器退出
                    if (events & (EPOLLERR | EPOLLHUP))
                    {
                        throw std::runtime_error(
                            "监听Socket出现异常事件");
                    }

                    if (events & EPOLLIN)
                    {
                        AcceptReady();
                    }
                }
                else
                {
                    // 所有客户端事件统一交给HandleEvent()
                    HandleEvent(fd, events);
                }
            }
        }
    }
    ~TcpEpollServer()
    {
        for (const auto& [fd, conn] : _connections)
        {
            ::close(fd);
        }

        _connections.clear();

        if (_listenfd != -1)
        {
            ::close(_listenfd);
            _listenfd = -1;
        }
    }

private:
    void SetNonBlocking(int fd)
    {

        int flags = fcntl(fd, F_GETFL, 0);
        if (flags == -1)
        {
            int saved_errno = errno;
            LOG(LogModule::LogLevel::ERROR) << "fcntl F_GETFL 失败";
            throw std::system_error(saved_errno, std::generic_category(), "ftcnl F_GETFL fail");
        }
        int new_flags = flags | O_NONBLOCK;

        if (fcntl(fd, F_SETFL, new_flags))
        {
            int saved_errno = errno;
            LOG(LogModule::LogLevel::ERROR) << "ftcnl F_SETFL 失败";
            throw std::system_error(saved_errno, std::generic_category(), "ftcnl F_SETFL fail");
        }
    }

    void AcceptReady()
    {
        while (true)
        {
            sockaddr_in peer{};
            socklen_t len = sizeof(peer);
            int sockfd = accept(_listenfd, reinterpret_cast<sockaddr*>(&peer), &len);

            if (sockfd < 0)
            {
                int saved_errno = errno;
                if (saved_errno == EINTR)
                {
                    continue;
                }
                else if (saved_errno == EAGAIN || saved_errno == EWOULDBLOCK)
                {
                    return;
                }
                LOG(LogModule::LogLevel::ERROR)
                    << "accept 失败,错误码:" << saved_errno;
                return;
            }
            try
            {
                SetNonBlocking(sockfd);
            }
            catch (const std::exception& e)
            {
                LOG(LogModule::LogLevel::ERROR)
                    << "设置客户端Socket非阻塞失败："
                    << e.what();

                close(sockfd);

                continue;
            }
            InetAddr client(peer);
            LOG(LogModule::LogLevel::INFO)
                << "TCP客户端连接成功，客户端："
                << client.PrintDebug();
            _connections[sockfd] = Connection{};
            if (!_epoller.Add(sockfd, EPOLLIN | EPOLLET | EPOLLRDHUP))
            {
                LOG(LogModule::LogLevel::ERROR)
                    << "客户端fd=" << sockfd
                    << "加入epoller失败";
                _connections.erase(sockfd);
                close(sockfd);
                continue;
            }
        }
    }

    void HandleEvent(int fd, uint32_t events)
    {

        if (_connections.find(fd) == _connections.end())
        {
            LOG(LogModule::LogLevel::ERROR) << "当前fd不存在";
            return;
        }
        if (events & EPOLLERR)
        {
            int socket_error = 0;
            socklen_t len = sizeof(socket_error);

            int ret = getsockopt(
                fd,
                SOL_SOCKET,
                SO_ERROR,
                &socket_error,
                &len);

            if (ret == 0)
            {
                LOG(LogModule::LogLevel::ERROR)
                    << "客户端fd=" << fd
                    << "发生Socket错误："
                    << std::error_code(
                        socket_error,
                        std::generic_category())
                    .message();
            }
            else
            {
                int saved_errno = errno;

                LOG(LogModule::LogLevel::ERROR)
                    << "getsockopt失败："
                    << std::error_code(
                        saved_errno,
                        std::generic_category())
                    .message();
            }

            RemoveClient(fd);
            return;
        }
        if (events & (EPOLLIN | EPOLLRDHUP | EPOLLHUP))
        {
            HandleReadReady(fd);
        }
        if (_connections.find(fd) == _connections.end())
        {
            LOG(LogModule::LogLevel::ERROR) << "当前fd不存在";
            return;
        }
        if (events & EPOLLOUT)
        {
            HandleWriteReady(fd);
        }
        auto it = _connections.find(fd);

        if (it == _connections.end())
        {
            return;
        }

        // TODO 3：判断是否能够关闭连接
        Connection& conn = it->second;

        if (conn.read_eof &&
            conn.send_offset == conn.outbuf.size())
        {
            RemoveClient(fd);
            return;
        }
    }

    void HandleReadReady(int fd)
    {

        while (true)
        {
            char buffer[1024];
            ssize_t n = recv(fd, buffer, sizeof(buffer), 0);
            if (n > 0)
            {
                _connections.at(fd).inbuf.append(
                    buffer,
                    static_cast<std::size_t>(n));
            }
            else if (n == 0)
            {
                _connections.at(fd).read_eof = true;
                break;
            }
            else
            {
                int saved_errno = errno;
                if (saved_errno == EINTR)
                {
                    continue;
                }
                if (saved_errno == EAGAIN || saved_errno == EWOULDBLOCK)
                {
                    break;
                }
                RemoveClient(fd);
                LOG(LogModule::LogLevel::ERROR)
                    << "客户端fd=" << fd
                    << "读取失败："
                    << std::error_code(
                        saved_errno,
                        std::generic_category())
                    .message();
                return;
            }
        }
        try
        {
            // 解析完整请求，生成响应
            ProcessInput(fd);

            auto it = _connections.find(fd);

            if (it == _connections.end())
            {
                return;
            }

            Connection& conn = it->second;

            if (conn.send_offset < conn.outbuf.size())
            {
                // 优先立即尝试非阻塞发送
                // 如果遇到EAGAIN，内部会启用EPOLLOUT
                HandleWriteReady(fd);
                return;
            }

            if (conn.read_eof)
            {
                // 已经收到EOF，也没有待发送数据
                RemoveClient(fd);
                return;
            }

            // 没有新响应时，继续保留原有EPOLLIN监视
        }
        catch (const std::exception& e)
        {
            LOG(LogModule::LogLevel::ERROR)
                << "客户端fd=" << fd
                << " 请求处理失败：" << e.what();

            if (_connections.find(fd) != _connections.end())
            {
                RemoveClient(fd);
            }

            return;
        }
    }

    void ProcessInput(int fd)
    {
        auto it = _connections.find(fd);

        if (it == _connections.end())
        {
            return;
        }

        Connection& conn = it->second;

        constexpr std::size_t MAX_REQUEST_SIZE = 4096;
        constexpr std::size_t MAX_OUTPUT_SIZE = 1024 * 1024;

        // 清理outbuf中已经发送过的前缀
        if (conn.send_offset > 0)
        {
            conn.outbuf.erase(0, conn.send_offset);
            conn.send_offset = 0;
        }

        while (true)
        {
            // 1. 查找完整请求的结束标记
            std::size_t pos = conn.inbuf.find('\n');

            if (pos == std::string::npos)
            {
                // 没有完整请求，检查未完成请求是否过长
                if (conn.inbuf.size() > MAX_REQUEST_SIZE)
                {
                    throw std::runtime_error(
                        "HTTP以外的字典请求过长");
                }

                break;
            }

            if (pos > MAX_REQUEST_SIZE)
            {
                throw std::runtime_error(
                    "字典请求超过最大长度");
            }

            // 2. 提取完整请求
            std::string request = conn.inbuf.substr(0, pos);

            // 3. 兼容\r\n
            if (!request.empty() && request.back() == '\r')
            {
                request.pop_back();
            }

            // 4. 删除已经提取的请求，包括换行符
            conn.inbuf.erase(0, pos + 1);

            // 5. 执行业务回调
            std::string response;
            _handler(request, &response);

            // 6. 限制待发送数据量
            // 需要为结尾的'\n'预留一个字节
            if (conn.outbuf.size() >= MAX_OUTPUT_SIZE ||
                response.size() >=
                MAX_OUTPUT_SIZE - conn.outbuf.size())
            {
                throw std::runtime_error(
                    "客户端发送缓冲区超过限制");
            }

            // 7. 将响应追加到用户态输出缓冲区
            conn.outbuf.append(response);
            conn.outbuf.push_back('\n');

            LOG(LogModule::LogLevel::INFO)
                << "客户端fd=" << fd
                << " 请求：" << request
                << " 翻译结果：" << response;
        }

        // EOF时丢弃不以换行符结束的残缺请求
        if (conn.read_eof && !conn.inbuf.empty())
        {
            conn.inbuf.clear();
        }
    }

    void HandleWriteReady(int fd)
    {
        auto it = _connections.find(fd);

        if (it == _connections.end())
        {
            return;
        }

        Connection& conn = it->second;

        while (conn.send_offset < conn.outbuf.size())
        {
            ssize_t n = send(
                fd,
                conn.outbuf.data() + conn.send_offset,
                conn.outbuf.size() - conn.send_offset,
                MSG_NOSIGNAL);

            if (n > 0)
            {
                // 更新已发送字节数
                conn.send_offset +=
                    static_cast<std::size_t>(n);
            }
            else if (n == 0)
            {
                LOG(LogModule::LogLevel::ERROR)
                    << "客户端fd=" << fd
                    << " send没有取得进展";

                RemoveClient(fd);
                return;
            }
            else
            {
                int saved_errno = errno;

                if (saved_errno == EINTR)
                {
                    continue;
                }

                if (saved_errno == EAGAIN ||
                    saved_errno == EWOULDBLOCK)
                {
                    // 暂时无法继续发送
                    // 保留outbuf与send_offset
                    break;
                }

                LOG(LogModule::LogLevel::ERROR)
                    << "客户端fd=" << fd
                    << " 发送失败："
                    << std::error_code(
                        saved_errno,
                        std::generic_category())
                    .message();

                RemoveClient(fd);
                return;
            }
        }

        // 判断所有待发送数据是否已经发送完成
        if (conn.send_offset == conn.outbuf.size())
        {
            conn.outbuf.clear();
            conn.send_offset = 0;
        }

        // 如果对端已经关闭发送方向，
        // 且服务器已经发送完所有响应，则关闭连接
        if (conn.read_eof && conn.outbuf.empty())
        {
            RemoveClient(fd);
            return;
        }

        // 根据剩余待发送数据动态更新监听事件
        try
        {
            UpdateEvents(fd);
        }
        catch (const std::exception& e)
        {
            LOG(LogModule::LogLevel::ERROR)
                << "更新epoll事件失败，fd=" << fd
                << "，原因：" << e.what();

            RemoveClient(fd);
            return;
        }
    }
    void UpdateEvents(int fd)
    {
        auto it = _connections.find(fd);

        if (it == _connections.end())
        {
            return;
        }

        const Connection& conn = it->second;

        // ET模式与对端半关闭检测
        uint32_t events = EPOLLET | EPOLLRDHUP;

        // 只要读方向没有EOF，继续监视读事件
        if (!conn.read_eof)
        {
            events |= EPOLLIN;
        }

        // 只有存在未发送数据时才监视写事件
        if (conn.send_offset < conn.outbuf.size())
        {
            events |= EPOLLOUT;
        }

        // 读方向已关闭，并且没有待发送数据
        // 无需继续保留该连接
        if (conn.read_eof &&
            conn.send_offset == conn.outbuf.size())
        {
            RemoveClient(fd);
            return;
        }

        if (!_epoller.Mod(fd, events))
        {
            int saved_errno = errno;

            throw std::system_error(
                saved_errno,
                std::generic_category(),
                "epoll_ctl MOD failed");
        }
    }

    void RemoveClient(int fd)
    {

        _epoller.Del(fd);
        _connections.erase(fd);
        close(fd);
        LOG(LogModule::LogLevel::INFO)
            << "客户端断开连接";
    }

private:
    uint16_t _port;
    int _listenfd;

    Epoller _epoller;
    Handler _handler;

    std::unordered_map<int, Connection> _connections;
};