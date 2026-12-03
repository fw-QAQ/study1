#include <iostream>
#include <string>
#include "httplib.h"

int main()
{
    // 1. 创建 HTTP 客户端
    httplib::Client cli("127.0.0.1", 8080);

    // 2. 发送 GET 请求
    std::cout << "========== GET =========="
              << std::endl;

    auto get_res = cli.Get("/hello?name=Jack");

    if (!get_res)
    {
        std::cerr << "[Client] GET failed: "
                  << httplib::to_string(get_res.error())
                  << std::endl;
        return -1;
    }

    std::cout << "[Client] GET status: "
              << get_res->status << std::endl;

    std::cout << "[Client] GET body: "
              << get_res->body << std::endl;

    // 3. 准备 POST 请求体
    std::string json_str =
        R"({"name":"Jack","language":"C++"})";

    // 4. 发送 POST 请求
    std::cout << "========== POST =========="
              << std::endl;

    auto post_res = cli.Post(
        "/echo",
        json_str,
        "application/json"
    );

    if (!post_res)
    {
        std::cerr << "[Client] POST failed: "
                  << httplib::to_string(post_res.error())
                  << std::endl;
        return -1;
    }

    std::cout << "[Client] POST status: "
              << post_res->status << std::endl;

    std::cout << "[Client] POST body: "
              << post_res->body << std::endl;

    return 0;
}