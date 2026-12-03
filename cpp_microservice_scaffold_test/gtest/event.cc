#include <iostream>
#include <string>
#include <unordered_map>
#include <gtest/gtest.h>

// 全局测试数据
std::unordered_map<std::string, std::string> dict;

// 全局事件环境类
class HashTestEnv : public testing::Environment
{
public:
    void SetUp() override
    {
        std::cout << "测试前:提前准备数据!!\n";
        dict["Hello"]="你好";
        dict["hello"]="你好";
        dict["雷吼"]="你好";
        // TODO 1：向 dict 中插入以下数据
        // "Hello" -> "你好"
        // "hello" -> "你好"
        // "雷吼"  -> "你好"
    }

    void TearDown() override
    {
        std::cout << "测试结束后:清理数据!!\n";
        dict.clear();
        // TODO 2：清空 dict 中的全部数据
    }
};

TEST(hash_case_test, find_test)
{
    // TODO 3：查找 dict 中的 "hello"
    ASSERT_NE(dict.find("hello"),dict.end());
    // TODO 4：使用 ASSERT_NE 验证数据存在
}

TEST(hash_case_test, size_test)
{
    // TODO 5：使用 ASSERT_GT 验证 dict 中的元素数量大于 0
    ASSERT_GT(dict.size(),0);
}

int main(int argc, char *argv[])
{
    // TODO 6：注册全局事件环境 HashTestEnv

    testing::InitGoogleTest(&argc, argv);
    testing::AddGlobalTestEnvironment(new HashTestEnv);
    return RUN_ALL_TESTS();
}