#include <iostream>
#include <string>

#include "httplib.h"
#include "json_util.h"

// 统一返回 JSON 响应
void SendJson(
    httplib::Response &res,
    int status,
    const Json::Value &value)
{
    std::string json_str;

    if (!bitejson::serialize(value, &json_str))
    {
        res.status = 500;
        res.set_content(
            "JSON serialization failed",
            "text/plain");
        return;
    }

    res.status = status;
    res.set_content(json_str, "application/json");
}

int main()
{
    httplib::Server svr;

    // 1. 健康检查接口
    svr.Get("/health",
        [](const httplib::Request &req,
           httplib::Response &res)
        {
            Json::Value result;

            result["code"] = 0;
            result["status"] = "ok";

            SendJson(res, 200, result);
        });

    // 2. 创建用户接口
    svr.Post("/api/user",
        [](const httplib::Request &req,
           httplib::Response &res)
        {
            Json::Value request_json;
            std::string err;

            // 解析 HTTP 请求体中的 JSON
            if (!bitejson::unserialize(
                    req.body, &request_json, &err))
            {
                Json::Value result;

                result["code"] = 400;
                result["message"] = "Invalid JSON";

                SendJson(res, 400, result);
                return;
            }

            // 检查必要字段及数据类型
            if (!request_json.isObject() ||
                !request_json["name"].isString() ||
                request_json["name"].asString().empty() ||
                !request_json["age"].isInt())
            {
                Json::Value result;

                result["code"] = 400;
                result["message"] =
                    "Invalid name or age";

                SendJson(res, 400, result);
                return;
            }

            std::string name =
                request_json["name"].asString();

            int age =
                request_json["age"].asInt();

            if (age < 0 || age > 150)
            {
                Json::Value result;

                result["code"] = 400;
                result["message"] = "Invalid age";

                SendJson(res, 400, result);
                return;
            }

            std::cout << "[Server] name: "
                      << name << std::endl;

            std::cout << "[Server] age: "
                      << age << std::endl;

            // 模拟创建用户成功
            Json::Value result;

            result["code"] = 0;
            result["message"] = "success";

            result["data"]["id"] = 1001;
            result["data"]["name"] = name;
            result["data"]["age"] = age;

            SendJson(res, 200, result);
        });

    std::cout << "[Server] Listening on 127.0.0.1:8081"
              << std::endl;

    if (!svr.listen("127.0.0.1", 8081))
    {
        std::cerr << "Listen failed!" << std::endl;
        return -1;
    }

    return 0;
}