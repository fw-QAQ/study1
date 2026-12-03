#include <iostream>
#include <cstdint>

#include <fastcommon/logger.h>
#include <fastdfs/fdfs_client.h>

int main(int argc, char* argv[])
{
    // 1. 检查命令行参数
    if (argc != 2)
    {
        std::cerr << "Usage: "
                  << argv[0]
                  << " file_id"
                  << std::endl;
        return 1;
    }

    // 2. 初始化日志
    g_log_context.log_level = LOG_ERR;
    log_init();

    // 3. 初始化 FastDFS 客户端
    int ret = fdfs_client_init("./client.conf");

    if (ret != 0)
    {
        std::cerr << "初始化全局配置失败: "
                  << STRERROR(ret)
                  << std::endl;
        return 1;
    }

    // 4. 获取 Tracker 连接
    ConnectionInfo* tracker_server =
        tracker_get_connection();

    if (tracker_server == nullptr)
    {
        std::cerr << "获取 Tracker 连接失败"
                  << std::endl;

        fdfs_client_destroy();
        return 1;
    }

    // 5. 下载文件
    int64_t file_size = 0;

    ret = storage_download_file_to_file1(
        tracker_server,
        nullptr,
        argv[1],
        "./makefile.bak",
        &file_size
    );

    if (ret != 0)
    {
        std::cerr << "文件下载失败: "
                  << STRERROR(ret)
                  << std::endl;
    }
    else
    {
        std::cout << "文件下载成功！" << std::endl;
        std::cout << "保存路径: ./makefile.bak" << std::endl;
        std::cout << "文件大小: "
                  << file_size << " 字节"
                  << std::endl;
    }

    // 6. 释放资源
    tracker_close_connection(tracker_server);
    fdfs_client_destroy();

    return ret == 0 ? 0 : 1;
}