#include <etcd/Client.hpp>
#include <etcd/Watcher.hpp>
#include <etcd/Response.hpp>

#include <iostream>
#include <string>
#include <memory>
#include <functional>
#include <cstdio>

// 1. 处理 Watch 事件
void watcherCallback(const etcd::Response& resp)
{
    if (!resp.is_ok())
    {
        std::cerr << "[Watcher] 监视出错: "
                  << resp.error_code()
                  << " - "
                  << resp.error_message()
                  << std::endl;
        return;
    }

    for (const auto& ev : resp.events())
    {
        if (ev.event_type() ==
            etcd::Event::EventType::PUT)
        {
            std::cout
                << "[Watcher] "
                << ev.kv().key()
                << " 新增/修改数据: "
                << ev.kv().as_string()
                << std::endl;
        }
        else if (ev.event_type() ==
                 etcd::Event::EventType::DELETE_)
        {
            std::cout
                << "[Watcher] "
                << ev.kv().key()
                << " 删除数据";

            if (!ev.prev_kv().as_string().empty())
            {
                std::cout
                    << "，原值: "
                    << ev.prev_kv().as_string();
            }

            std::cout << std::endl;
        }
    }
}

// 2. 查询现有数据并创建 Watcher
void watch(
    const std::string& host,
    const std::string& key,
    std::shared_ptr<etcd::Watcher>& watcher)
{
    etcd::Client client(host);

    // 获取前缀下已有的数据
    auto resp = client.ls(key).get();

    if (resp.is_ok())
    {
        std::cout << "[Get] 当前数据:"
                  << std::endl;

        for (size_t i = 0; i < resp.keys().size(); i++)
        {
            std::cout
                << resp.key(i)
                << " = "
                << resp.value(i).as_string()
                << std::endl;
        }
    }
    else
    {
        std::cerr
            << "[Get] 获取数据失败: "
            << resp.error_code()
            << " - "
            << resp.error_message()
            << std::endl;

        return;
    }

    // 将普通回调函数绑定为可调用对象
    auto cb = std::bind(
        watcherCallback,
        std::placeholders::_1
    );

    // true 表示监听该前缀下的键
    watcher = std::make_shared<etcd::Watcher>(
        host,
        key,
        cb,
        true
    );

    // 注册 Watcher 结束时的回调
    watcher->Wait([](bool cancelled)
    {
        if (cancelled)
        {
            std::cout
                << "[Watcher] 监听已主动取消"
                << std::endl;
        }
        else
        {
            std::cout
                << "[Watcher] 监听已结束，需要重新连接"
                << std::endl;
        }
    });
}

int main()
{
    const std::string etcd_host =
        "http://127.0.0.1:2379";

    const std::string key = "/test";

    std::shared_ptr<etcd::Watcher> watcher;

    watch(etcd_host, key, watcher);

    if (!watcher)
    {
        return 1;
    }

    std::cout << "按回车键退出..." << std::endl;

    getchar();

    watcher->Cancel();
    watcher.reset();

    return 0;
}