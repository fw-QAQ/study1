#include <google/protobuf/util/json_util.h>
#include <jsoncpp/json/json.h>

#include <iostream>
#include <sstream>
#include <string>

#include <butil/logging.h>
#include <brpc/server.h>
#include <brpc/closure_guard.h>

#include "example.pb.h"

class RpcServiceImpl : public example::RpcService {
public:
    RpcServiceImpl() {}
    virtual ~RpcServiceImpl() {}

    // 字典处理
    void DictoryMap(
        google::protobuf::RpcController* controller,
        const example::DictReq* request,
        example::DictRsp* response,
        google::protobuf::Closure* done) override
    {
        brpc::ClosureGuard done_guard(done);

        std::string test_json;

        google::protobuf::util::MessageToJsonString(
            *request, &test_json
        );

        std::cout << "[RPC Server] Dict request: "
                  << test_json << std::endl;

        response->set_rid(request->rid());

        if (request->msg() == "Hello")
        {
            response->set_msg("你好！");
        }
        else
        {
            response->set_msg("未知！");
        }
    }

    // 人员信息处理
    void PersonHello(
        google::protobuf::RpcController* controller,
        const example::PersonReq* request,
        example::PersonRsp* response,
        google::protobuf::Closure* done) override
    {
        brpc::ClosureGuard done_guard(done);

        std::string test_json;

        google::protobuf::util::MessageToJsonString(
            *request, &test_json
        );

        std::cout << "[RPC Server] Person request: "
                  << test_json << std::endl;

        std::stringstream ss;

        ss << request->name() << " 你好！\n";
        ss << "你的用户ID为: " << request->uid() << "\n";
        ss << "你的年龄为: " << request->age() << "\n";

        ss << "你的技能有: \n";

        int sz = request->skills_size();

        for (int i = 0; i < sz; i++)
        {
            ss << request->skills(i) << " ";
        }

        float total = 0;

        for (const auto& item : request->scores())
        {
            total += item.second;
        }

        ss << "\n你的成绩总分为: "
           << total << "\n";

        response->set_rid(request->rid());
        response->set_msg(ss.str());
    }
};

int main()
{
    brpc::Server server;

    RpcServiceImpl rpc_svc;

    // 1. 注册 RPC 服务
    if (server.AddService(
            &rpc_svc,
            brpc::SERVER_DOESNT_OWN_SERVICE) != 0)
    {
        std::cerr << "Fail to add rpc_svc"
                  << std::endl;
        return -1;
    }

    // 2. 配置服务端
    brpc::ServerOptions options;
    options.idle_timeout_sec = -1;

    // 3. RPC 服务监听 9091 端口
    if (server.Start(9091, &options) != 0)
    {
        std::cerr << "Fail to start RpcServer"
                  << std::endl;
        return -1;
    }

    std::cout << "[RPC Server] Listening on port 9091"
              << std::endl;

    // 4. 持续运行
    server.RunUntilAskedToQuit();

    return 0;
}