
#include <iostream>
#include <memory>
#include <sstream>
#include <jsoncpp/json/json.h>

int main(int argc, char* argv[])
{
    // 1. 创建 JSON 地址对象
    Json::Value item;
    item["street"] = "123 Main St";
    item["city"] = "Anytown";
    item["state"] = "CA";

    // 2. 创建主 JSON 对象
    Json::Value value;
    value["name"] = "John Doe";
    value["age"] = 30;
    value["is_student"] = false;

    // 3. 向 JSON 数组添加元素
    value["skills"].append("JavaScript");
    value["skills"].append("Python");
    value["skills"].append("C++");

    // 4. 添加嵌套 JSON 对象
    value["address"] = item;

    // 5. 创建序列化器工厂
    Json::StreamWriterBuilder swb;

    // 可选：关闭缩进，生成紧凑 JSON
     swb.settings_["indentation"] = "";

    // 6. 创建 JSON 序列化器
    std::unique_ptr<Json::StreamWriter> psw(
        swb.newStreamWriter()
    );

    // 7. 创建字符串输出流
    std::stringstream ss;

    // 8. 执行序列化
    psw->write(value, &ss);

    // 9. 输出 JSON 字符串
    std::cout << ss.str() << std::endl;

    return 0;
}
