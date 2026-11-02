#pragma once

#include <iostream>
#include <string>
#include <cstdint>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

class InetAddr
{
public:
    explicit InetAddr(const sockaddr_in& addr)
        : _addr(addr),
        _port(ntohs(addr.sin_port))
    {
        char ipbuf[INET_ADDRSTRLEN] = {};

        const char* result = inet_ntop(
            AF_INET,
            &_addr.sin_addr,
            ipbuf,
            sizeof(ipbuf));
        if (result == nullptr)
        {
            throw std::system_error(
                errno,
                std::generic_category(),
                "inet_ntop failed");
        }
        _ip = result;
    }

    std::string Ip() const
    {
        return _ip;
    }

    uint16_t Port() const
    {
        return _port;
    }

    std::string PrintDebug() const
    {
        return _ip + ":" + std::to_string(_port);
    }

    const sockaddr_in& GetAddr() const
    {
        return _addr;
    }

    bool operator==(const InetAddr& other) const
    {
        return _ip == other._ip && _port == other._port;
    }

private:
    sockaddr_in _addr{};
    uint16_t _port{};
    std::string _ip;
};