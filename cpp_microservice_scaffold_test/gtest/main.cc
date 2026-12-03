#include <iostream>
#include <gtest/gtest.h>

// TODO 1：实现求绝对值函数
int abs(int x)
{
    return x > 0 ? x : -x;
}

TEST(abs_test, test1)
{

    ASSERT_TRUE(abs(1) == 1);

    ASSERT_TRUE(abs(-1) == 1);

    ASSERT_FALSE(abs(-2) == -2);

    ASSERT_EQ(abs(1), abs(-1));

    ASSERT_NE(abs(-1), -1);

    ASSERT_LT(abs(-1), 2);

    ASSERT_GT(abs(-1), 0);

    ASSERT_LE(abs(-1), 2);
    ASSERT_GE(abs(-1), -1);

}

int main(int argc, char *argv[])
{
    testing::InitGoogleTest(&argc, argv);

    return RUN_ALL_TESTS();
}