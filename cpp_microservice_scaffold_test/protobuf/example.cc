#include <iostream>
#include <string>
#include "example.pb.h"

int main(int argc, char* argv[])
{
    // 1. 实例化 Person 对象
    example::Person person;

    // 2. 设置普通字段
    person.set_name("Jack");
    person.set_age(28);
    person.set_email("qq.com");

    // 3. 向 repeated 字段添加元素
    person.add_skills("C++");
    person.add_skills("Java");
    person.add_skills("Python");

    // 4. 修改 map 字段
    auto score_map = person.mutable_scores();

    score_map->insert({"Ch", 88});
    score_map->insert({"Mt", 77});
    score_map->insert({"En", 99});

    // 5. Protobuf 序列化
    std::string pstr = person.SerializeAsString();

    // 6. 创建一个新的 Person 对象
    example::Person tmp;

    // 7. Protobuf 反序列化
    bool ret = tmp.ParseFromString(pstr);

    if (ret == false)
    {
        std::cout << "ParseFromString Failed!\n";
        return -1;
    }

    // 8. 输出反序列化后的普通字段
    std::cout << "name: " << tmp.name() << std::endl;
    std::cout << "age: " << tmp.age() << std::endl;
    std::cout << "email: " << tmp.email() << std::endl;

    // 9. 遍历 repeated 字段
    int sz = tmp.skills_size();

    for (int i = 0; i < sz; i++)
    {
        std::cout << "skills: "
                  << tmp.skills(i)
                  << std::endl;
    }

    // 10. 遍历 map 字段
    auto beg = tmp.scores().begin();
    auto end = tmp.scores().end();

    for (; beg != end; ++beg)
    {
        std::cout << beg->first
                  << " = "
                  << beg->second
                  << std::endl;
    }

    // 11. 查找 map 中的元素
    auto it = tmp.scores().find("Ch");

    if (it != tmp.scores().end())
    {
        std::cout << "Ch: "
                  << it->second
                  << std::endl;
    }

    return 0;
}