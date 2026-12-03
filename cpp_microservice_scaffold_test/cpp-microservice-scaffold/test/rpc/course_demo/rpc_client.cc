#include <iostream>
#include <memory>

#include <brpc/channel.h>
#include <brpc/controller.h>

#include "rpc.h"
#include "cal.pb.h"

int main()
{
    // 1. 创建服务管理器
    biterpc::SvcChannels scs;

    // 2. 注册 user 服务
    scs.setWatch("user");

    // 3. 模拟服务发现，手动添加 RPC 服务节点
    scs.addNode("user", "127.0.0.1:9000");

    // 4. 获取 Channel
    auto channel = scs.getNode("user");

    if (!channel)
    {
        std::cerr << "没有可供调用的服务！"
                  << std::endl;
        return -1;
    }

    // 5. 创建异步 RPC 使用的对象
    auto* cntl = new brpc::Controller;

    auto* request = new cal::AddReq;
    request->set_num1(22);
    request->set_num2(333);

    auto* response = new cal::AddRsp;

    // 6. 利用 ClosureFactory 创建异步完成回调
    auto closure = biterpc::ClosureFactory::create([=]() {
        // 在回调结束后释放动态申请的对象
        std::unique_ptr<brpc::Controller> cntl_guard(cntl);
        std::unique_ptr<cal::AddReq> req_guard(request);
        std::unique_ptr<cal::AddRsp> rsp_guard(response);

        if (cntl_guard->Failed())
        {
            std::cout << "rpc 请求失败: "
                      << cntl_guard->ErrorText()
                      << std::endl;
            return;
        }

        std::cout << "计算结果: "
                  << rsp_guard->result()
                  << std::endl;
    });

    // 7. 创建 Stub
    cal::CalService_Stub stub(channel.get());

    // 回调中会销毁 Controller，提前保存 CallId
    brpc::CallId call_id = cntl->call_id();

    // 8. 发起异步 RPC
    stub.Add(cntl, request, response, closure);

    std::cout << "==================================="
              << std::endl;

    // 9. 等待本次异步 RPC 完成
    brpc::Join(call_id);

    return 0;
}