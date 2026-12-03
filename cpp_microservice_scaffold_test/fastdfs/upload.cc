#include <iostream>
#include <fastcommon/logger.h>
#include <fastdfs/fdfs_client.h>


int main()
{
    // ==========================================
    // 1. 初始化 FastDFS 日志模块
    // ==========================================

    // 只输出错误级别及更严重的日志
    g_log_context.log_level = LOG_ERR;

    log_init();

    // ==========================================
    // 2. 初始化 FastDFS 客户端全局配置
    // ==========================================

    int ret = fdfs_client_init("./client.conf");

    if (ret != 0)
    {
        std::cerr
            << "初始化全局配置失败: "
            << STRERROR(ret)
            << std::endl;

        return 1;
    }

    std::cout
        << "[FastDFS] 客户端初始化成功"
        << std::endl;

    // ==========================================
    // 3. 获取 Tracker 服务器连接
    // ==========================================

    ConnectionInfo* tracker_server =
        tracker_get_connection();

    if (tracker_server == nullptr)
    {
        std::cerr
            << "获取 Tracker 服务器连接失败"
            << std::endl;

        // 释放客户端全局资源
        fdfs_client_destroy();

        return 1;
    }

    std::cout
        << "[FastDFS] Tracker 连接成功"
        << std::endl;

    // ==========================================
    // 4. 上传本地文件
    // ==========================================

    // 用来保存上传成功后返回的文件 ID
    char file_id[256] = {0};

    ret = storage_upload_by_filename1(
        tracker_server,  // Tracker 连接
        nullptr,         // 自动选择 Storage
        0,               // 存储路径索引
        "./makefile",    // 本地上传文件
        nullptr,         // 文件扩展名
        nullptr,         // 文件元数据
        0,               // 元数据数量
        nullptr,         // 不指定 Group
        file_id          // 输出文件 ID
    );

    if (ret != 0)
    {
        std::cerr
            << "[FastDFS] 文件上传失败: "
            << STRERROR(ret)
            << std::endl;
    }
    else
    {
        std::cout
            << "[FastDFS] 文件上传成功: "
            << file_id
            << std::endl;
    }

    // ==========================================
    // 5. 释放资源
    // ==========================================

    // 关闭 Tracker 连接
    tracker_close_connection(tracker_server);

    // 销毁客户端全局配置
    fdfs_client_destroy();

    std::cout
        << "[FastDFS] 客户端资源已释放"
        << std::endl;

    return ret == 0 ? 0 : 1;
}