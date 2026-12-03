# C++ 微服务脚手架与中间件实验

整理自容器 `/home/dev/workspace` 下的中间件演示代码，按原有目录保留源码、协议、构建脚本和必要配置。

| 目录 | 内容 |
| --- | --- |
| `brpc` | 同步与异步 RPC、定时器、HTTP/RPC 联调 |
| `etcd/etcd_sdk` | Etcd 键值写入与读取 |
| `fastdfs` | 文件上传、下载与删除 |
| `gflags` | 命令行参数和配置文件 |
| `gtest` | GoogleTest 基础示例 |
| `httplib` | HTTP 与 JSON 客户端、服务端 |
| `jsoncpp` | JSON 序列化与反序列化 |
| `odb` | ODB/MySQL 实体、查询、事务、连接池与异常示例 |
| `proto_json` | Protobuf 与 JSON 转换 |
| `protobuf` | Protobuf 消息序列化 |
| `protobuf_rpc` | Protobuf RPC 接口示例 |
| `redispp` | Redis 字符串、过期、集合结构与进阶操作 |
| `spdlog` | 同步、异步和多输出日志 |
| `sqlite` | SQLite 学生信息示例 |
| `websocketpp` | WebSocket 服务端与 HTML 客户端 |
| `cpp-microservice-scaffold` | 脚手架封装源码，以及 JSON、日志、RPC、Etcd、Redis、ODB、邮件和 FastDFS 测试 |

`httplib/makefile` 使用相邻 `cpp-microservice-scaffold/source` 中的 JSON 封装，因此一并保留脚手架源码和构建配置。

## 构建

需要 C++17 编译器和各实验使用的中间件开发库。沿用各目录原有的 `makefile` 或 `CMakeLists.txt`，例如：

```bash
make -C gflags
make -C jsoncpp
make -C httplib
```

脚手架采用 Release 安装目录：

```bash
cmake -S cpp-microservice-scaffold -B cpp-microservice-scaffold/build-release \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$PWD/cpp-microservice-scaffold/install-release"
cmake --build cpp-microservice-scaffold/build-release -j2
cmake --install cpp-microservice-scaffold/build-release
```

通过 `find_package(bite_scaffold)` 查找脚手架的测试，可在配置时将 `CMAKE_PREFIX_PATH` 指向上述 `install-release` 目录。

## 运行配置

Redis、MySQL、Etcd、FastDFS、SMTP 等示例需要对应服务。数据库和邮件凭据沿用源码中的环境变量读取方式，请在本机设置；FastDFS 的 `client.conf` 需要按自己的 tracker 地址和本地目录调整。

保留原有 Protobuf、ODB 生成源码，以便阅读和匹配现有示例；使用其他生成器版本时应重新生成。`protobuf/makefile`、`odb/person_lab/main.cc` 和 `odb/person_lab/makefile` 原本为空，仍按原样保留。

仓库收录源码和必要示例输入，不收录编译结果、本地数据库、Etcd 运行数据、日志或 `.env.local`。网络模型与实际中间件服务的集成效果取决于本地配置。
