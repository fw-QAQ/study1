#include <cstdlib>
#include <iostream>
#include <sw/redis++/redis++.h>

int main() {
  const char *password = std::getenv("REDIS_PASSWORD");

  if (password == nullptr || password[0] == '\0') {
    std::cerr << "[Redis++] 未配置 REDIS_PASSWORD" << std::endl;
    return 1;
  }

  try {
    sw::redis::ConnectionOptions options;

    options.host = "redis-service";
    options.port = 6379;
    options.password = password;
    options.db = 0;

    sw::redis::Redis redis(options);

    std::cout << "[Redis++] PING: " << redis.ping() << std::endl;
    // 1. SET：写入键值对
    const std::string key = "lab:redispp:name";

    bool ret = redis.set(key, "zhangsan");

    std::cout << "[Redis++] SET: " << (ret ? "成功" : "失败") << std::endl;

    // 2. GET：读取键值对
    auto value = redis.get(key);

    if (value) {
      std::cout << "[Redis++] GET: " << *value << std::endl;
    } else {
      std::cout << "[Redis++] Key 不存在" << std::endl;
    }

    // 3. DEL：删除键值对
    auto count = redis.del(key);

    std::cout << "[Redis++] DEL: " << count << std::endl;

    // 4. 验证删除
    value = redis.get(key);

    if (!value) {
      std::cout << "[Redis++] 删除验证成功" << std::endl;
    }
  } catch (const sw::redis::Error &e) {
    std::cerr << "[Redis++] 操作失败: " << e.what() << std::endl;
    return 1;
  }

  return 0;
}