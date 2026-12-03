#include <iostream>
#include <string>
#include <memory>
#include <jsoncpp/json/json.h>

using namespace std;

int main(int argc, char* argv[])
{
    // 1. 准备 JSON 字符串
    string str = R"(
        {
            "address": {
                "city": "Anytown",
                "state": "CA",
                "street": "123 Main St"
            },
            "age": 30
            "is_student": false,
            "name": "John Doe",
            "skills": [
                "JavaScript",
                "Python",
                "C++"
            ]
        }
    )";

    // 2. 创建接收解析结果的对象
    Json::Value value;

    // 3. 创建反序列化工厂
    Json::CharReaderBuilder build;

    // 4. 创建反序列化器
    unique_ptr<Json::CharReader> pcr(
        build.newCharReader()
    );

    string err;

    // 5. 执行反序列化
    bool ret = pcr->parse(
        str.data(),
        str.data() + str.size(),
        &value,
        &err
    );

    if (ret == false)
    {
        cout << "Error: " << err << endl;
        return -1;
    }

    // 6. 读取普通字段
    if (!value["name"].isNull())
    {
        cout << "name: "
             << value["name"].asString() << endl;
    }

    if (!value["age"].isNull())
    {
        cout << "age: "
             << value["age"].asInt() << endl;
    }

    if (!value["is_student"].isNull())
    {
        cout << "is_student: "
             << value["is_student"].asBool() << endl;
    }

    // 7. 遍历 JSON 数组
    if (value["skills"].isArray())
    {
        int sz = value["skills"].size();

        for (int i = 0; i < sz; i++)
        {
            cout << "skills: "
                 << value["skills"][i].asString()
                 << endl;
        }
    }

    // 8. 读取嵌套 JSON 对象
    if (value["address"].isObject())
    {
        cout << "street: "
             << value["address"]["street"].asString()
             << endl;

        cout << "city: "
             << value["address"]["city"].asString()
             << endl;

        cout << "state: "
             << value["address"]["state"].asString()
             << endl;
    }

    return 0;
}