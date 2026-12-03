#include <iostream>
#include <google/protobuf/service.h>

#include "user.pb.h"

// 继承 Protobuf 自动生成的服务类
class UserServiceImpl : public example::UserService
{
public:
    void GetUser(
        google::protobuf::RpcController* controller,
        const example::GetUserRequest* request,
        example::GetUserResponse* response,
        google::protobuf::Closure* done) override
    {
        // 读取客户端请求中的用户 ID
        int64_t user_id = request->user_id();

        std::cout << "收到查询请求，user_id: "
                  << user_id << std::endl;

        // 模拟数据库查询结果
        response->set_user_id(user_id);
        response->set_name("Zhangsan");
        response->set_age(20);

        // 通知调用方当前服务方法已完成
        if (done != nullptr)
        {
            done->Run();
        }
    }
};

int main()
{
    // 1. 创建服务对象
    UserServiceImpl service;

    // 2. 创建请求消息
    example::GetUserRequest request;
    request.set_user_id(1001);

    // 3. 创建响应消息
    example::GetUserResponse response;

    // 4. 直接调用服务方法
    // 本次是进程内调用，不经过网络
    service.GetUser(nullptr, &request, &response, nullptr);

    // 5. 查看结果
    std::cout << "user_id: "
              << response.user_id() << std::endl;

    std::cout << "name: "
              << response.name() << std::endl;

    std::cout << "age: "
              << response.age() << std::endl;

    return 0;
}