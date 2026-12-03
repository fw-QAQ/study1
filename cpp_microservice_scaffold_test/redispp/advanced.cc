#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <exception>

#include <sw/redis++/redis++.h>

// =====================================
// 实验一：Pipeline
// =====================================
void test_pipeline(sw::redis::Redis& redis)
{
    std::cout << "\n========== Pipeline ==========\n";

    const std::string key =
        "lab:redispp:pipeline:counter";

    redis.del(key);

    // 创建 Pipeline
    auto pipe = redis.pipeline();

    // 批量添加命令，并执行
    auto replies = pipe
        .set(key, "0")
        .incr(key)
        .incr(key)
        .exec();

    // 根据命令顺序获取返回值
    bool set_ok = replies.get<bool>(0);

    long long first = replies.get<long long>(1);

    long long second = replies.get<long long>(2);

    std::cout << "[Pipeline] SET: "
              << (set_ok ? "成功" : "失败")
              << std::endl;

    std::cout << "[Pipeline] 第一次 INCR: "
              << first << std::endl;

    std::cout << "[Pipeline] 第二次 INCR: "
              << second << std::endl;

    // 验证最终结果
    auto value = redis.get(key);

    if (value)
    {
        std::cout << "[Pipeline] 最终值: "
                  << *value << std::endl;
    }

    redis.del(key);
}

// =====================================
// 实验二：Transaction
// =====================================
void test_transaction(sw::redis::Redis& redis)
{
    std::cout << "\n========== Transaction ==========\n";

    const std::string key_a =
        "lab:redispp:tx:account:A";

    const std::string key_b =
        "lab:redispp:tx:account:B";

    // 初始化两个测试账户
    redis.set(key_a, "100");
    redis.set(key_b, "50");

    // 创建使用 Pipeline 通信的事务
    auto tx = redis.transaction(true);

    // 将两条命令放入同一事务
    auto replies = tx
        .decrby(key_a, 10)
        .incrby(key_b, 10)
        .exec();

    long long a = replies.get<long long>(0);

    long long b = replies.get<long long>(1);

    std::cout << "[Transaction] A: "
              << a << std::endl;

    std::cout << "[Transaction] B: "
              << b << std::endl;

    // 验证最终状态
    auto value_a = redis.get(key_a);
    auto value_b = redis.get(key_b);

    if (value_a && value_b)
    {
        std::cout << "[Transaction] 最终结果: "
                  << "A=" << *value_a
                  << ", B=" << *value_b
                  << std::endl;
    }

    redis.del(key_a);
    redis.del(key_b);
}

// =====================================
// 实验三：Connection Pool
// =====================================
void test_connection_pool(sw::redis::Redis& redis)
{
    std::cout << "\n========== Connection Pool ==========\n";

    const std::string key =
        "lab:redispp:pool:counter";

    redis.set(key, "0");

    constexpr int THREAD_COUNT = 6;
    constexpr int OPERATIONS_PER_THREAD = 5;

    std::atomic<int> failures{0};

    std::vector<std::thread> workers;

    // 创建多个线程，共享同一个 Redis 对象
    for (int i = 0; i < THREAD_COUNT; ++i)
    {
        workers.emplace_back([&redis, &key, &failures]()
        {
            try
            {
                for (int j = 0; j < OPERATIONS_PER_THREAD; ++j)
                {
                    redis.incr(key);
                }
            }
            catch (const std::exception&)
            {
                ++failures;
            }
        });
    }

    // 等待全部线程执行完成
    for (auto& worker : workers)
    {
        worker.join();
    }

    auto value = redis.get(key);

    std::cout << "[Pool] 线程数量: "
              << THREAD_COUNT << std::endl;

    std::cout << "[Pool] 每个线程递增次数: "
              << OPERATIONS_PER_THREAD << std::endl;

    std::cout << "[Pool] 预期最终值: "
              << THREAD_COUNT * OPERATIONS_PER_THREAD
              << std::endl;

    if (value)
    {
        std::cout << "[Pool] 实际最终值: "
                  << *value << std::endl;
    }

    std::cout << "[Pool] 发生异常的线程数: "
              << failures.load() << std::endl;

    const bool success =
        value &&
        *value == std::to_string(
            THREAD_COUNT * OPERATIONS_PER_THREAD
        ) &&
        failures.load() == 0;

    std::cout << "[Pool] 测试结果: "
              << (success ? "通过" : "失败")
              << std::endl;

    redis.del(key);
}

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
        // 1. Redis 连接配置
        sw::redis::ConnectionOptions options;

        options.host = "redis-service";
        options.port = 6379;
        options.password = password;
        options.db = 0;

        options.connect_timeout =
            std::chrono::milliseconds(1500);

        options.socket_timeout =
            std::chrono::milliseconds(2000);

        // 2. 连接池配置
        sw::redis::ConnectionPoolOptions pool_opts;

        pool_opts.size = 3;

        pool_opts.wait_timeout =
            std::chrono::milliseconds(1500);

        pool_opts.connection_lifetime =
            std::chrono::minutes(30);

        // 3. 创建 Redis 客户端
        sw::redis::Redis redis(options, pool_opts);

        std::cout << "[Redis++] PING: "
                  << redis.ping()
                  << std::endl;

        // 4. 三组实验
        test_pipeline(redis);

        test_transaction(redis);

        test_connection_pool(redis);
    }
    catch (const sw::redis::Error& e)
    {
        std::cerr << "[Redis++] Redis 错误: "
                  << e.what() << std::endl;
        return 1;
    }
    catch (const std::exception& e)
    {
        std::cerr << "[Redis++] 程序错误: "
                  << e.what() << std::endl;
        return 1;
    }

    return 0;
}