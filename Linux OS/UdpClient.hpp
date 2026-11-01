#include <iostream>
#include <string>
#include <cstdint>
#include <cerrno>
#include <cstring>

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#include "Log.hpp"

// 启动方式：
// ./udp_client 127.0.0.1 8888

int main(int argc, char* argv[])
{

    if (argc != 3)
    {
        LOG(LogModule::LogLevel::ERROR)
            << "Usage: " << argv[0]
            << " <server_ip> <server_port>";

        return 1;
    }
    std::string server_ip = argv[1];

    int port = std::stoi(argv[2]);
    if (port < 1024 || port > 65535)
    {
        LOG(LogModule::LogLevel::DEBUG) << "请选择合法的端口";
        return 1;
    }

    int sockfd;
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) == -1)
    {
        throw std::system_error(
            errno,
            std::generic_category(),
            "socket failed");
    }

    struct sockaddr_in server {};
    server.sin_family = AF_INET;
    server.sin_port = htons(port);

    int ret = inet_pton(
        AF_INET,
        server_ip.c_str(),
        &server.sin_addr);
    if (ret == 0)
    {
        LOG(LogModule::LogLevel::ERROR) << "输入字符串不是合法的指定地址族地址";
    }
    else if (ret == -1)
    {

        LOG(LogModule::LogLevel::ERROR)
            << "转换失败";

        throw std::invalid_argument("inet_pton  failed");
    }

    while (true)
    {

        std::string message;
        std::cout << "Please Enter# ";
        if (!std::getline(std::cin, message))
        {
            break;
        }

        if (sendto(sockfd, message.data(), message.size(),
            0, reinterpret_cast<const sockaddr*>(&server), sizeof(server)) == -1)
        {
            int saved_errno = errno;

            LOG(LogModule::LogLevel::ERROR)
                << "UDP发送失败,errno=" << saved_errno;

            throw std::system_error(
                saved_errno,
                std::generic_category(),
                "sendto failed");
        }
        // TODO 10：
        // 声明接收缓冲区
        constexpr std::size_t BUFFER_SIZE = 1024;
        char buffer[BUFFER_SIZE];

        // TODO 11：创建peer和地址长度变量
        struct sockaddr_in peer {};
        socklen_t len = sizeof(peer);
        ssize_t n = recvfrom(sockfd, buffer, sizeof(buffer) - 1, 0, reinterpret_cast<sockaddr*>(&peer), &len);
        if (n == -1)
        {
            throw std::system_error(
                errno,
                std::generic_category(),
                "recvfrom failed");
        }

        std::string response(
            buffer,
            static_cast<std::size_t>(n));
        std::cout << "server echo#" << response << std::endl;
    }

    close(sockfd);
    return 0;
}