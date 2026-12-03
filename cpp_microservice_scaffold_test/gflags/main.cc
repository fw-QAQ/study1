#include <gflags/gflags.h>
#include <iostream>

// TODO 1：使用 DEFINE_bool 定义 reuse_addr，默认 true
DEFINE_bool(reuse_addr, true, "是否启用地址重用");
// TODO 2：使用 DEFINE_int32 定义 log_level，默认 1
DEFINE_int32(log_level, 1, "日志等级");
// TODO 3：使用 DEFINE_string 定义 log_file，默认 "stdout"
DEFINE_string(log_file, "stdout", "日志打印地点");
int main(int argc, char *argv[])
{
    // TODO 4：解析命令行参数，并移除已识别的 flags
    google::ParseCommandLineFlags(&argc, &argv, true);
    // TODO 5：打印 FLAGS_reuse_addr，格式 reuse: 1
    std::cout << "reuse:" << FLAGS_reuse_addr << std::endl;
    // TODO 6：打印 FLAGS_log_level，格式 level: 1
    std::cout << "level:" << FLAGS_log_level << std::endl;
    // TODO 7：打印 FLAGS_log_file，格式 file: stdout
    std::cout << "file:" << FLAGS_log_file << std::endl;
    return 0;
}