#include <iostream>
#include <memory>

#include <gflags/gflags.h>

#include <brpc/channel.h>
#include <brpc/controller.h>
#include <brpc/callback.h>

#include "main.pb.h"

// 1. GFlags 配置
DEFINE_string(protocol, "baidu_std", "RPC 通信协议");
DEFINE_string(server_host, "127.0.0.1:9000", "服务器地址");

DEFINE_int32(timeout_ms, 1000, "RPC 请求超时");
DEFINE_int32(max_retry, 0, "RPC 重试次数");


// 2. 异步 RPC 完成回调
void OnRPCDone(
    example::EchoResponse* response,
    brpc::Controller* cntl)
{
    // 使用 RAII 管理堆对象的生命周期
    std::unique_ptr<example::EchoResponse> response_guard(response);
    std::unique_ptr<brpc::Controller> cntl_guard(cntl);

    std::cout << "[Callback] 异步 RPC 回调执行"
              << std::endl;

    // 判断 RPC 是否成功
    if (cntl->Failed())
    {
        std::cerr << "[Callback] RPC 请求失败: "
                  << cntl->ErrorText()
                  << std::endl;
        return;
    }

    // RPC 成功后才能读取 Response
    std::cout << "[Callback] RPC 请求成功"
              << std::endl;

    std::cout << "[Callback] 响应: "
              << response->message()
              << std::endl;

    // 函数结束时：
    // response_guard 自动释放 response
    // cntl_guard 自动释放 cntl
    // NewCallback 创建的 Closure 会自行销毁
}


int main(int argc, char* argv[])
{
    // 3. 解析命令行参数
    google::ParseCommandLineFlags(
        &argc, &argv, true
    );

    // 4. 创建 Channel
    brpc::Channel channel;

    brpc::ChannelOptions options;

    options.protocol = FLAGS_protocol;
    options.timeout_ms = FLAGS_timeout_ms;
    options.max_retry = FLAGS_max_retry;

    // 5. 初始化 Channel
    if (channel.Init(
            FLAGS_server_host.c_str(),
            &options) != 0)
    {
        std::cerr << "Channel Init failed!"
                  << std::endl;
        return -1;
    }

    // 6. 创建 Stub
    example::EchoService_Stub stub(&channel);

    // 7. 创建 Request：可以使用栈对象
    example::EchoRequest request;
    request.set_message("hello world");

    // 8. 创建 Response、Controller：放在堆上
    example::EchoResponse* response =
        new example::EchoResponse;

    brpc::Controller* cntl =
        new brpc::Controller;

    // 9. 提前保存 CallId
    // 因为回调中会销毁 cntl
    const brpc::CallId call_id = cntl->call_id();

    // 10. 创建异步完成回调
    google::protobuf::Closure* done =
        brpc::NewCallback(
            OnRPCDone,
            response,
            cntl
        );

    std::cout << "[Main] 开始发起异步 RPC"
              << std::endl;

    // 11. 发起异步 RPC
    stub.Echo(
        cntl,
        &request,
        response,
        done
    );

    // 12. 异步调用返回后，主线程可以继续工作
    std::cout << "[Main] stub.Echo() 已经返回"
              << std::endl;

    std::cout << "[Main] 主线程继续处理其他任务"
              << std::endl;

    // 13. 实验程序需要等待异步回调结束后才能退出
    brpc::Join(call_id);

    std::cout << "[Main] 异步 RPC 已完成，退出程序"
              << std::endl;

    return 0;
}