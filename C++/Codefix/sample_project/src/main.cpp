#include "calculator.h"

#include <iostream>

int main() {
    // 这里故意漏掉分号，用来制造稳定、可复现的 syntax_error。
    // 诊断闭环需要一个确定会失败的工程，才能验证日志采集、错误解析、
    // 上下文读取和报告生成是否都真实工作。
    std::cout << "1 + 2 = " << add(1, 2) << std::endl
    return 0;
}
