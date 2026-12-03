#include <iostream>
#include <string>

#include "httplib.h"
#include "json_util.h"

int main()
{
    httplib::Client cli("127.0.0.1", 8081);

    // 1. 测试健康检查
    auto health = cli.Get("/health");

    if (!health)
    {
        std::cerr << "GET /health failed: "
                  << httplib::to_string(health.error())
                  << std::endl;
        return -1;
    }

    std::cout << "[GET] status: "
              << health->status << std::endl;

    std::cout << "[GET] body: "
              << health->body << std::endl;

    // 2. 构造 JSON 请求
    Json::Value request_json;

    request_json["name"] = "Jack";
    request_json["age"] = 20;

    std::string request_body;

    if (!bitejson::serialize(
            request_json, &request_body))
    {
        std::cerr << "Serialize failed!" << std::endl;
        return -1;
    }

    // 3. 发送 POST 请求
    auto response = cli.Post(
        "/api/user",
        request_body,
        "application/json");

    if (!response)
    {
        std::cerr << "POST failed: "
                  << httplib::to_string(response.error())
                  << std::endl;
        return -1;
    }

    std::cout << "[POST] status: "
              << response->status << std::endl;

    std::cout << "[POST] body: "
              << response->body << std::endl;

    // 4. 解析服务端返回的 JSON
    Json::Value result;
    std::string err;

    if (!bitejson::unserialize(
            response->body, &result, &err))
    {
        std::cerr << "Parse response failed: "
                  << err << std::endl;
        return -1;
    }

    // 5. 读取服务端返回的数据
    if (response->status != 200 ||
        result["code"].asInt() != 0)
    {
        std::cerr << "Create user failed!" << std::endl;
        return -1;
    }

    std::cout << "user_id: "
              << result["data"]["id"].asInt()
              << std::endl;

    std::cout << "name: "
              << result["data"]["name"].asString()
              << std::endl;

    std::cout << "age: "
              << result["data"]["age"].asInt()
              << std::endl;

    return 0;
}