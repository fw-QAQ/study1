#include <iostream>
#include <string>
#include <cstdlib>
#include <chrono>
#include <thread>

#include <sw/redis++/redis++.h>

int main()
{
    const char* password = std::getenv("REDIS_PASSWORD");

    if (password == nullptr || password[0] == '\0')
    {
        std::cerr << "[Redis++] 未设置 REDIS_PASSWORD"
                  << std::endl;
        return 1;
    }

    try
    {
        sw::redis::ConnectionOptions options;

        options.host = "redis-service";
        options.port = 6379;
        options.password = password;
        options.db = 0;

        sw::redis::Redis redis(options);

        std::cout << "[Redis++] PING: "
                  << redis.ping()
                  << std::endl;

        // ========== 实验一：SET EX + TTL ==========
        const std::string key1 = "lab:redispp:ttl";

        redis.set(
            key1,
            "123456",
            std::chrono::seconds(3)
        );

        std::cout << "[实验一] 设置 3 秒过期时间"
                  << std::endl;

        std::cout << "[实验一] 当前 TTL: "
                  << redis.ttl(key1)
                  << std::endl;

        std::this_thread::sleep_for(
            std::chrono::seconds(4)
        );

        auto value = redis.get(key1);

        std::cout << "[实验一] 过期后是否存在: "
                  << (value ? "是" : "否")
                  << std::endl;

        std::cout << "[实验一] 过期后 TTL: "
                  << redis.ttl(key1)
                  << std::endl;

        // ========== 实验二：EXPIRE ==========
        const std::string key2 = "lab:redispp:expire";

        redis.set(key2, "session-token");

        std::cout << "[实验二] 设置前 TTL: "
                  << redis.ttl(key2)
                  << std::endl;

        bool expire_ok = redis.expire(
            key2,
            std::chrono::seconds(60)
        );

        std::cout << "[实验二] EXPIRE: "
                  << (expire_ok ? "成功" : "失败")
                  << std::endl;

        std::cout << "[实验二] 设置后 TTL: "
                  << redis.ttl(key2)
                  << std::endl;

        // ========== 实验三：SET NX ==========
        const std::string key3 = "lab:redispp:nx";

        // 清除之前运行遗留的 Key
        redis.del(key3);

        bool first = redis.set(
            key3,
            "first",
            std::chrono::seconds(30),
            sw::redis::UpdateType::NOT_EXIST
        );

        bool second = redis.set(
            key3,
            "second",
            std::chrono::seconds(30),
            sw::redis::UpdateType::NOT_EXIST
        );

        std::cout << "[实验三] 第一次 SET NX: "
                  << (first ? "成功" : "失败")
                  << std::endl;

        std::cout << "[实验三] 第二次 SET NX: "
                  << (second ? "成功" : "失败")
                  << std::endl;

        auto nx_value = redis.get(key3);

        if (nx_value)
        {
            std::cout << "[实验三] 最终值: "
                      << *nx_value
                      << std::endl;
        }

        // 清理本次实验中未自动过期的 Key
        redis.del(key2);
        redis.del(key3);
    }
    catch (const sw::redis::Error& e)
    {
        std::cerr << "[Redis++] 操作失败: "
                  << e.what()
                  << std::endl;
        return 1;
    }

    return 0;
}