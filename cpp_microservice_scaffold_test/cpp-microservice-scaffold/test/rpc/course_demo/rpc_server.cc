#include <iostream>
#include <string>

#include <brpc/server.h>
#include <brpc/controller.h>
#include <brpc/closure_guard.h>

#include "rpc.h"
#include "cal.pb.h"

class CalServiceImpl : public cal::CalService
{
public:
    CalServiceImpl() = default;
    ~CalServiceImpl() override = default;

    // RPC 加法服务
    void Add(
        google::protobuf::RpcController* controller,
        const cal::AddReq* request,
        cal::AddRsp* response,
        google::protobuf::Closure* done) override
    {
        brpc::ClosureGuard done_guard(done);

        int result =
            request->num1() + request->num2();

        response->set_result(result);

        std::cout << "[RPC Server] "
                  << request->num1()
                  << " + "
                  << request->num2()
                  << " = "
                  << result
                  << std::endl;
    }

    // HTTP Hello 服务
    void Hello(
        google::protobuf::RpcController* controller,
        const cal::helloReq* request,
        cal::helloRsp* response,
        google::protobuf::Closure* done) override
    {
        brpc::ClosureGuard done_guard(done);

        auto* cntl =
            static_cast<brpc::Controller*>(controller);

        const auto& headers = cntl->http_request();

        std::cout << "Method: "
                  << brpc::HttpMethod2Str(headers.method())
                  << std::endl;

        std::cout << "Body: "
                  << cntl->request_attachment().to_string()
                  << std::endl;

        cntl->response_attachment().append(
            std::string("回显:") +
            cntl->request_attachment().to_string()
        );

        cntl->http_response().set_status_code(200);
    }
};

int main()
{
    // 按课件约定，Service 使用 new 创建
    auto* cal_service = new CalServiceImpl;

    // 通过服务器工厂创建并启动 RPC Server
    auto server = biterpc::RpcServerFactory::create(
        9000,
        cal_service
    );

    if (!server)
    {
        std::cerr << "创建 RPC Server 失败"
                  << std::endl;
        return -1;
    }

    std::cout << "[RPC Server] Listening on 9000"
              << std::endl;

    server->RunUntilAskedToQuit();

    return 0;
}