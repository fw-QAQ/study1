#include <google/protobuf/util/json_util.h>
#include <jsoncpp/json/json.h>

#include <iostream>
#include <string>

#include <butil/logging.h>
#include <brpc/channel.h>
#include <brpc/controller.h>
#include <brpc/policy/gzip_compress.h>

#include "util.h"
#include "example.pb.h"

// 构造人员信息 JSON
std::string make_person_json_req()
{
    Json::Value req;

    req["rid"] = "rid:11111";
    req["ssid"] = "ssid:22222";
    req["age"] = 23;

    req["skills"].append("C++");
    req["skills"].append("Java");
    req["skills"].append("Go");

    Json::Value item;

    item["Ch"] = 88.5;
    item["Mt"] = 77.5;
    item["En"] = 99.5;

    req["scores"] = item;

    return JU::serialize(req);
}

// 构造字典请求 JSON
std::string make_dict_json_req()
{
    Json::Value req;

    req["rid"] = "rid:33333";
    req["msg"] = "Hello";

    return JU::serialize(req);
}

// 输出 HTTP 响应
bool PrintResponse(brpc::Controller& cntl)
{
    if (cntl.Failed())
    {
        std::cerr << "HTTP request failed: "
                  << cntl.ErrorText()
                  << std::endl;
        return false;
    }

    // 保留课件中的 gzip 解压处理
    const std::string* encoding =
        cntl.http_response().GetHeader("Content-Encoding");

    if (encoding != nullptr && *encoding == "gzip")
    {
        butil::IOBuf uncompressed;

        if (!brpc::policy::GzipDecompress(
                cntl.response_attachment(),
                &uncompressed))
        {
            std::cerr << "Fail to un-gzip response body"
                      << std::endl;
            return false;
        }

        cntl.response_attachment().swap(uncompressed);
    }

    std::cout << "HTTP status: "
              << cntl.http_response().status_code()
              << std::endl;

    std::cout << "Response body: "
              << cntl.response_attachment().to_string()
              << std::endl;

    return cntl.http_response().status_code() == 200;
}

int main()
{
    // 1. 使用 HTTP 协议
    brpc::ChannelOptions options;
    options.protocol = brpc::PROTOCOL_HTTP;
    options.timeout_ms = 3000;
    options.max_retry = 0;

    // 2. 创建并初始化 Channel
    brpc::Channel channel;

    if (channel.Init("127.0.0.1:9090", &options) != 0)
    {
        std::cerr << "Channel Init failed!"
                  << std::endl;
        return -1;
    }

    brpc::Controller cntl;

    // 3. 第一次请求：DictoryMap
    std::cout << "========== DictoryMap =========="
              << std::endl;

    cntl.http_request().uri() = "/RpcService/DictoryMap";
    cntl.http_request().set_method(brpc::HTTP_METHOD_POST);
    cntl.http_request().set_content_type("application/json");

    cntl.request_attachment().append(make_dict_json_req());

    channel.CallMethod(
        nullptr,
        &cntl,
        nullptr,
        nullptr,
        nullptr
    );

    if (!PrintResponse(cntl))
    {
        return -1;
    }

    // 4. 重置 Controller
    cntl.Reset();

    // 5. 第二次请求：PersonHello
    std::cout << "========== PersonHello =========="
              << std::endl;

    cntl.http_request().uri() = "/RpcService/PersonHello";
    cntl.http_request().set_method(brpc::HTTP_METHOD_POST);
    cntl.http_request().set_content_type("application/json");

    cntl.request_attachment().append(make_person_json_req());

    channel.CallMethod(
        nullptr,
        &cntl,
        nullptr,
        nullptr,
        nullptr
    );

    if (!PrintResponse(cntl))
    {
        return -1;
    }

    return 0;
}