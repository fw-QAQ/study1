#include <etcd/Client.hpp>
#include <etcd/Response.hpp>
#include <etcd/KeepAlive.hpp>

#include <iostream>
#include <string>
#include <memory>
#include <exception>
#include <cstdio>

// 注册键值对，并创建租约保活器
void put(
    const std::string& host,
    const std::string& key,
    const std::string& val,
    std::shared_ptr<etcd::KeepAlive>& keepalive,
    int ttl = 3)
{
    // 1. 创建 Etcd 客户端
    etcd::Client client(host);

    // 2. 申请租约
    auto lease_resp = client.leasegrant(ttl).get();

    if (!lease_resp.is_ok())
    {
        std::cerr << "申请租约失败: "
                  << lease_resp.error_message()
                  << std::endl;
        return;
    }

    // 3. 获取租约 ID
    auto lease_id = lease_resp.value().lease();

    std::cout << "[Put] 租约 ID: "
              << lease_id << std::endl;

    // 4. 将键值对与租约绑定
    auto resp = client.put(
        key,
        val,
        lease_id
    ).get();

    if (!resp.is_ok())
    {
        std::cerr << "新增数据失败: "
                  << resp.error_message()
                  << std::endl;
        return;
    }

    std::cout << "[Put] 注册成功: "
              << key << " = " << val
              << std::endl;

    // 5. KeepAlive 异常回调
    auto handler = [](std::exception_ptr eptr)
    {
        if (!eptr)
        {
            return;
        }

        try
        {
            std::rethrow_exception(eptr);
        }
        catch (const std::exception& e)
        {
            std::cerr << "[KeepAlive] 续租异常: "
                      << e.what()
                      << std::endl;
        }
    };

    // 6. 创建租约保活对象
    keepalive = std::make_shared<etcd::KeepAlive>(
        host,
        handler,
        ttl,
        lease_id
    );

    std::cout << "[Put] KeepAlive 已启动"
              << std::endl;
}

int main()
{
    const std::string etcd_host =
        "http://127.0.0.1:2379";

    const std::string key = "/test/instance";

    const std::string val = "127.0.0.1:9090";

    // 保持保活对象存活
    std::shared_ptr<etcd::KeepAlive> keepalive;

    put(etcd_host, key, val, keepalive);

    if (!keepalive)
    {
        return 1;
    }

    std::cout << "按回车键退出..." << std::endl;

    getchar();

    // 停止保活
    keepalive.reset();

    std::cout << "[Put] 程序结束" << std::endl;

    return 0;
}