#include <google/protobuf/util/json_util.h>
#include <jsoncpp/json/json.h>

#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

#include <butil/logging.h>

#include <brpc/server.h>
#include <brpc/channel.h>
#include <brpc/controller.h>
#include <brpc/callback.h>
#include <brpc/closure_guard.h>

#include "example.pb.h"

// 统一写入 HTTP 错误响应
void SetHttpError(
    brpc::Controller* httpcntl,
    int status,
    const std::string& message)
{
    httpcntl->http_response().set_status_code(status);
    httpcntl->http_response().set_content_type("text/plain");
    httpcntl->response_attachment().append(message);
}

// 1. DictoryMap 异步 RPC 完成回调
void asyncDict(
    brpc::Controller* httpcntl,
    google::protobuf::Closure* httpdone,
    brpc::Controller* rpccntl,
    example::DictReq* request,
    example::DictRsp* response)
{
    // 最后执行 HTTP 完成回调
    brpc::ClosureGuard done_guard(httpdone);

    // 回收本次异步 RPC 创建的对象
    std::unique_ptr<brpc::Controller> cntl_guard(rpccntl);
    std::unique_ptr<example::DictReq> request_guard(request);

    if (rpccntl->Failed())
    {
        std::cerr << "[HTTP Server] RPC failed: "
                  << rpccntl->ErrorText()
                  << std::endl;

        SetHttpError(
            httpcntl,
            502,
            "Upstream RPC failed"
        );
        return;
    }

    // 将 Protobuf Response 转换为 JSON
    std::string json_str;

    auto ret =
        google::protobuf::util::MessageToJsonString(
            *response, &json_str
        );

    if (!ret.ok())
    {
        SetHttpError(
            httpcntl,
            500,
            "JSON serialization failed"
        );
        return;
    }

    std::cout << "[HTTP Server] Dict RPC Response: "
              << json_str << std::endl;

    // 设置 HTTP 响应
    httpcntl->http_response().set_status_code(200);
    httpcntl->http_response().set_content_type(
        "application/json"
    );

    httpcntl->response_attachment().append(json_str);
}

// 2. PersonHello 异步 RPC 完成回调
void asyncHello(
    brpc::Controller* httpcntl,
    google::protobuf::Closure* httpdone,
    brpc::Controller* rpccntl,
    example::PersonReq* request,
    example::PersonRsp* response)
{
    brpc::ClosureGuard done_guard(httpdone);

    std::unique_ptr<brpc::Controller> cntl_guard(rpccntl);
    std::unique_ptr<example::PersonReq> request_guard(request);

    if (rpccntl->Failed())
    {
        std::cerr << "[HTTP Server] RPC failed: "
                  << rpccntl->ErrorText()
                  << std::endl;

        SetHttpError(
            httpcntl,
            502,
            "Upstream RPC failed"
        );
        return;
    }

    std::string json_str;

    auto ret =
        google::protobuf::util::MessageToJsonString(
            *response, &json_str
        );

    if (!ret.ok())
    {
        SetHttpError(
            httpcntl,
            500,
            "JSON serialization failed"
        );
        return;
    }

    std::cout << "[HTTP Server] Person RPC Response: "
              << json_str << std::endl;

    httpcntl->http_response().set_status_code(200);
    httpcntl->http_response().set_content_type(
        "application/json"
    );

    httpcntl->response_attachment().append(json_str);
}

// 3. HTTP 服务实现
class HttpServiceImpl : public example::RpcService {
public:
    HttpServiceImpl()
    {
        // 创建向 RPC Server 通信的 Channel
        _channel = std::make_unique<brpc::Channel>();

        // RPC Server 监听 9091
        if (_channel->Init("127.0.0.1:9091", nullptr) != 0)
        {
            throw std::runtime_error("RPC Channel Init failed");
        }

        // 创建 RPC 客户端 Stub
        _stub = std::make_unique<example::RpcService_Stub>(
            _channel.get()
        );
    }

    virtual ~HttpServiceImpl() {}

    // 4. HTTP DictoryMap 接口
    void DictoryMap(
        google::protobuf::RpcController* controller,
        const example::DictReq* request,
        example::DictRsp* response,
        google::protobuf::Closure* done) override
    {
        // 当前 HTTP 请求的 Controller
        auto httpcntl =
            static_cast<brpc::Controller*>(controller);

        std::string test_json;

        google::protobuf::util::MessageToJsonString(
            *request, &test_json
        );

        std::cout << "[HTTP Server] Dict Request: "
                  << test_json << std::endl;

        // 创建独立的 RPC Request
        example::DictReq* req = new example::DictReq;
        req->CopyFrom(*request);

        // 创建 RPC Controller
        brpc::Controller* rpccntl =
            new brpc::Controller();

        // 创建异步回调
        auto rpcdone = brpc::NewCallback(
            asyncDict,
            httpcntl,
            done,
            rpccntl,
            req,
            response
        );

        // 通过 Stub 发起异步 RPC
        _stub->DictoryMap(
            rpccntl,
            req,
            response,
            rpcdone
        );

        std::cout << "[HTTP Server] DictoryMap Call Over!"
                  << std::endl;

        // 不执行 done->Run()
        // 真正的 HTTP 完成回调在 asyncDict 中执行
    }

    // 5. HTTP PersonHello 接口
    void PersonHello(
        google::protobuf::RpcController* controller,
        const example::PersonReq* request,
        example::PersonRsp* response,
        google::protobuf::Closure* done) override
    {
        auto httpcntl =
            static_cast<brpc::Controller*>(controller);

        std::string test_json;

        google::protobuf::util::MessageToJsonString(
            *request, &test_json
        );

        std::cout << "[HTTP Server] Person Request: "
                  << test_json << std::endl;

        // 创建独立的 RPC Request
        example::PersonReq* req =
            new example::PersonReq;

        req->CopyFrom(*request);

        // 模拟网关补充用户信息
        req->set_name("zhangsan");
        req->set_uid("uid:123456");

        // 创建 RPC Controller
        brpc::Controller* rpccntl =
            new brpc::Controller();

        // 创建异步完成回调
        auto rpcdone = brpc::NewCallback(
            asyncHello,
            httpcntl,
            done,
            rpccntl,
            req,
            response
        );

        // 发起异步 RPC
        _stub->PersonHello(
            rpccntl,
            req,
            response,
            rpcdone
        );

        std::cout << "[HTTP Server] PersonHello Call Over!"
                  << std::endl;
    }

private:
    std::unique_ptr<brpc::Channel> _channel;
    std::unique_ptr<example::RpcService_Stub> _stub;
};

int main()
{
    brpc::Server server;

    HttpServiceImpl http_svc;

    // 注册 HTTP Service
    if (server.AddService(
            &http_svc,
            brpc::SERVER_DOESNT_OWN_SERVICE) != 0)
    {
        std::cerr << "Fail to add http_svc"
                  << std::endl;
        return -1;
    }

    brpc::ServerOptions options;
    options.idle_timeout_sec = -1;

    // HTTP 服务监听 9090
    if (server.Start(9090, &options) != 0)
    {
        std::cerr << "Fail to start HttpServer"
                  << std::endl;
        return -1;
    }

    std::cout << "[HTTP Server] Listening on port 9090"
              << std::endl;

    server.RunUntilAskedToQuit();

    return 0;
}