#include <iostream>

#include <gflags/gflags.h>
#include <butil/logging.h>

#include <brpc/channel.h>
#include <brpc/controller.h>

#include "main.pb.h"

// 使用 GFlags 定义客户端配置
DEFINE_string(protocol, "baidu_std", "RPC 通信协议");
DEFINE_string(server_host, "127.0.0.1:8000", "服务器地址");

DEFINE_int32(timeout_ms, 500, "RPC 请求超时时间");
DEFINE_int32(max_retry, 3, "RPC 请求重试次数");

int main(int argc, char* argv[])
{
    // 1. 解析命令行参数
    google::ParseCommandLineFlags(
        &argc, &argv, true
    );

    // 2. 创建 RPC Channel
    brpc::Channel channel;

    // 3. 配置 Channel
    brpc::ChannelOptions options;

    options.protocol = FLAGS_protocol;
    options.timeout_ms = FLAGS_timeout_ms;
    options.max_retry = FLAGS_max_retry;

    // 4. 初始化 Channel
    if (channel.Init(
            FLAGS_server_host.c_str(),
            &options) != 0)
    {
        LOG(ERROR) << "Fail to initialize channel";
        return -1;
    }

    // 5. 创建 Protobuf Stub
    example::EchoService_Stub stub(&channel);

    // 6. 创建请求、响应、控制器
    example::EchoRequest request;
    example::EchoResponse response;

    brpc::Controller cntl;

    // 7. 设置请求数据
    request.set_message("hello world");

    // 8. 发起同步 RPC 调用
    // 最后一个参数为 nullptr，表示同步等待响应
    stub.Echo(
        &cntl,
        &request,
        &response,
        nullptr
    );

    // 9. 检查调用是否失败
    if (cntl.Failed())
    {
        std::cerr << "请求失败: "
                  << cntl.ErrorText()
                  << std::endl;

        return -1;
    }

    // 10. 输出响应
    std::cout << "响应："
              << response.message()
              << std::endl;

    return 0;
}