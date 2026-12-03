#include <iostream>

#include <gflags/gflags.h>
#include <butil/logging.h>

#include <brpc/server.h>
#include <brpc/controller.h>
#include <brpc/closure_guard.h>

#include "main.pb.h"

// 使用 GFlags 定义服务端配置
DEFINE_int32(listen_port, 8000, "服务器监听端口");
DEFINE_int32(idle_timeout_s, -1, "空闲连接超时时间");
DEFINE_int32(thread_count, 3, "服务器工作线程数量");

namespace example {

class EchoServiceImpl : public EchoService {
public:
    EchoServiceImpl() {}
    virtual ~EchoServiceImpl() {}

    // 实现 Protobuf 生成的 Echo RPC 方法
    void Echo(
        google::protobuf::RpcController* cntl_base,
        const EchoRequest* request,
        EchoResponse* response,
        google::protobuf::Closure* done) override
    {
        // RAII：函数结束时自动调用 done->Run()
        brpc::ClosureGuard done_guard(done);

        // 获取 brpc 的 Controller
        auto cntl =
            static_cast<brpc::Controller*>(cntl_base);

        // 本实验暂时不操作 Controller
        (void)cntl;

        // 输出客户端请求
        std::cout << "请求内容："
                  << request->message()
                  << std::endl;

        // 填充响应
        response->set_message(
            request->message() + " Hello"
        );
        
    }
};

} // namespace example

int main(int argc, char* argv[])
{
    // 1. 配置 brpc 日志
    logging::LoggingSettings log_setting;

    log_setting.logging_dest =
        logging::LoggingDestination::LOG_TO_NONE;

    logging::InitLogging(log_setting);

    // 2. 解析命令行参数
    google::ParseCommandLineFlags(
        &argc, &argv, true
    );

    // 3. 创建服务对象
    example::EchoServiceImpl echo_service_impl;

    // 4. 创建 RPC 服务器
    brpc::Server server;

    // 5. 注册服务
    if (server.AddService(
            &echo_service_impl,
            brpc::SERVER_DOESNT_OWN_SERVICE) != 0)
    {
        std::cerr << "add service failed!\n";
        return -1;
    }

    // 6. 配置服务器
    brpc::ServerOptions options;

    options.idle_timeout_sec = FLAGS_idle_timeout_s;
    options.num_threads = FLAGS_thread_count;

    // 7. 启动服务器
    if (server.Start(FLAGS_listen_port, &options) != 0)
    {
        std::cerr << "Fail to start EchoServer\n";
        return -1;
    }

    std::cout << "EchoServer started on port "
              << FLAGS_listen_port
              << std::endl;

    // 8. 等待服务器退出
    server.RunUntilAskedToQuit();

    return 0;
}