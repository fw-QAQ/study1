#include <iostream>
#include <string>

#include <google/protobuf/util/json_util.h>
#include "example.pb.h"

// Protobuf 转 JSON
std::string p2j(google::protobuf::Message &msg)
{
    // 1. 实例化配置对象
    google::protobuf::util::JsonOptions opts;

    // 2. 添加空白字符，使 JSON 更易阅读
    opts.add_whitespace = true;

    std::string json_str;

    // 3. 将 Protobuf 消息转换为 JSON 字符串
    auto ret =
        google::protobuf::util::MessageToJsonString(
            msg, &json_str, opts
        );

    // 4. 检查转换结果
    if (ret.ok() == false)
    {
        std::cout << ret.ToString() << std::endl;
        return "";
    }

    // 5. 输出并返回 JSON 字符串
    std::cout << json_str << std::endl;

    return json_str;
}

// JSON 转 Protobuf
void j2p(const std::string &json_str)
{
    example::Person person;

    // 1. 反序列化 JSON 字符串
    auto ret =
        google::protobuf::util::JsonStringToMessage(
            json_str, &person
        );

    // 2. 判断是否转换成功
    if (ret.ok() == false)
    {
        std::cout << ret.ToString() << std::endl;
        return;
    }

    // 3. 输出普通字段
    if (person.has_name())
    {
        std::cout << "person.name:"
                  << person.name() << std::endl;
    }

    if (person.has_age())
    {
        std::cout << "person.age:"
                  << person.age() << std::endl;
    }

    if (person.has_email())
    {
        std::cout << "person.email:"
                  << person.email() << std::endl;
    }

    // 4. 遍历 repeated 字段
    int sz = person.skills_size();

    for (int i = 0; i < sz; i++)
    {
        std::cout << "person.skills:"
                  << person.skills(i)
                  << std::endl;
    }

    // 5. 遍历 map 字段
    for (const auto &f : person.scores())
    {
        std::cout << f.first
                  << " = "
                  << f.second
                  << std::endl;
    }

    // 6. 再次转换为 JSON
    std::string stest_str = p2j(person);
}

int main(int argc, char *argv[])
{
    example::Person person;

    // 设置普通字段
    person.set_name("Jack");

    // 特意设置为 0，验证 optional 的作用
    person.set_age(0);

    person.set_email("qq.com");

    // 设置 repeated 字段
    person.add_skills("C++");
    person.add_skills("Java");
    person.add_skills("Python");

    // 设置 map 字段
    auto score_map = person.mutable_scores();

    score_map->insert({"Ch", 88});
    score_map->insert({"Mt", 77});
    score_map->insert({"En", 99});

    std::cout << "------------------ 这是分割线-----------------------\n";

    // Protobuf 转 JSON
    std::string str = p2j(person);

    std::cout << "------------------ 这是分割线-----------------------\n";

    // JSON 转 Protobuf
    j2p(str);

    std::cout << "------------------ 这是分割线-----------------------\n";

    return 0;
}