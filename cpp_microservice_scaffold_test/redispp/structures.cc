#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <iterator>
#include <cstdlib>

#include <sw/redis++/redis++.h>

// ========== 实验一：Hash ==========
void test_hash(sw::redis::Redis& redis)
{
    std::cout << "\n========== Hash ==========\n";

    const std::string key = "lab:redispp:user:1001";

    redis.del(key);

    // HSET：设置多个字段
    redis.hset(key, "name", "zhangsan");
    redis.hset(key, "age", "20");
    redis.hset(key, "city", "Beijing");

    // HGET：读取单个字段
    auto name = redis.hget(key, "name");

    if (name)
    {
        std::cout << "[Hash] name = "
                  << *name << std::endl;
    }

    // HGETALL：读取所有字段
    std::map<std::string, std::string> user;

    redis.hgetall(
        key,
        std::inserter(user, user.end())
    );

    for (const auto& [field, value] : user)
    {
        std::cout << "[Hash] "
                  << field << " = "
                  << value << std::endl;
    }

    // HEXISTS：检查字段
    std::cout << "[Hash] age exists: "
              << redis.hexists(key, "age")
              << std::endl;

    redis.del(key);
}

// ========== 实验二：List ==========
void test_list(sw::redis::Redis& redis)
{
    std::cout << "\n========== List ==========\n";

    const std::string key = "lab:redispp:tasks";

    redis.del(key);

    // 从右端插入
    redis.rpush(key, "taskA");
    redis.rpush(key, "taskB");

    // 从左端插入
    redis.lpush(key, "priority");

    // LRANGE：读取全部元素
    std::vector<std::string> tasks;

    redis.lrange(
        key,
        0,
        -1,
        std::back_inserter(tasks)
    );

    for (const auto& task : tasks)
    {
        std::cout << "[List] "
                  << task << std::endl;
    }

    // 左端弹出
    auto left = redis.lpop(key);

    if (left)
    {
        std::cout << "[List] LPOP: "
                  << *left << std::endl;
    }

    // 右端弹出
    auto right = redis.rpop(key);

    if (right)
    {
        std::cout << "[List] RPOP: "
                  << *right << std::endl;
    }

    redis.del(key);
}

// ========== 实验三：Set ==========
void test_set(sw::redis::Redis& redis)
{
    std::cout << "\n========== Set ==========\n";

    const std::string key = "lab:redispp:tags";

    redis.del(key);

    // SADD：添加元素
    auto a = redis.sadd(key, "C++");
    auto b = redis.sadd(key, "Linux");
    auto c = redis.sadd(key, "C++");

    std::cout << "[Set] SADD: "
              << a << ", "
              << b << ", "
              << c << std::endl;

    // 判断成员是否存在
    std::cout << "[Set] Linux exists: "
              << redis.sismember(key, "Linux")
              << std::endl;

    // 读取全部成员
    std::set<std::string> members;

    redis.smembers(
        key,
        std::inserter(members, members.end())
    );

    for (const auto& member : members)
    {
        std::cout << "[Set] "
                  << member << std::endl;
    }

    redis.del(key);
}

// ========== 实验四：Sorted Set ==========
void test_zset(sw::redis::Redis& redis)
{
    std::cout << "\n========== Sorted Set ==========\n";

    const std::string key = "lab:redispp:ranking";

    redis.del(key);

    // ZADD：添加成员及分数
    redis.zadd(key, "alice", 85);
    redis.zadd(key, "bob", 92);
    redis.zadd(key, "carol", 78);

    // ZREVRANGE：按照分数从高到低读取
    std::vector<std::pair<std::string, double>> ranks;

    redis.zrevrange(
        key,
        0,
        -1,
        std::back_inserter(ranks)
    );

    for (std::size_t i = 0; i < ranks.size(); ++i)
    {
        std::cout << "[ZSet] 排名 "
                  << i + 1 << ": "
                  << ranks[i].first
                  << " score = "
                  << ranks[i].second
                  << std::endl;
    }

    // ZSCORE：读取某个成员的分数
    auto score = redis.zscore(key, "alice");

    if (score)
    {
        std::cout << "[ZSet] alice score: "
                  << *score << std::endl;
    }

    redis.del(key);
}

int main()
{
    const char* password = std::getenv("REDIS_PASSWORD");

    if (password == nullptr || password[0] == '\0')
    {
        std::cerr << "[Redis++] 未配置 REDIS_PASSWORD"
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

        test_hash(redis);
        test_list(redis);
        test_set(redis);
        test_zset(redis);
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