#include <iostream>
#include <string>
#include "httplib.h"

int main()
{
    // 1. 创建 HTTP Server
    httplib::Server svr;


    svr.Get("/hello", [](const httplib::Request &req,
                         httplib::Response &res) {

        // 获取 URL 查询参数 name
        if (!req.has_param("name"))
        {
            res.status = 400;
            res.set_content("Missing parameter: name",
                            "text/plain");
            return;
        }

        std::string name = req.get_param_value("name");

        std::cout << "[Server] GET /hello"
                  << ", name = " << name << std::endl;

        // 构造 HTTP 响应
        res.status = 200;
        res.set_content("Hello, " + name + "!",
                        "text/plain");
    });

    // 3. 注册 POST 路由
    svr.Post("/echo", [](const httplib::Request &req,
                         httplib::Response &res) {

        // 获取 HTTP 请求体
        std::string body = req.body;

        std::cout << "[Server] POST /echo" << std::endl;
        std::cout << "[Server] body: "
                  << body << std::endl;

        // 原样返回客户端发送的数据
        res.status = 200;
        res.set_content(body, "application/json");
    });

    // 4. 启动服务端
    std::cout << "[Server] Starting on 127.0.0.1:8080"
              << std::endl;

    if (!svr.listen("127.0.0.1", 8080))
    {
        std::cerr << "[Server] Listen failed!"
                  << std::endl;
        return -1;
    }

    return 0;
}