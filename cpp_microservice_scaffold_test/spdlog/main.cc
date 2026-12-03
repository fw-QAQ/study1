#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/async.h>

void multi_sink_example()
{
    // 创建一个标准输出的 Sink
    auto console_sink =
        std::make_shared<spdlog::sinks::stdout_color_sink_mt>();

    // 控制台只输出 warn 及以上级别的日志
    console_sink->set_level(spdlog::level::warn);
    console_sink->set_pattern("[multi_sink_example] [%^%l%$] %v");

    // 创建文件 Sink
    // true 表示打开时清空已有文件
    auto file_sink =
        std::make_shared<spdlog::sinks::basic_file_sink_mt>(
            "logs/multisink.txt", true);

    // 文件 Sink 允许 trace 及以上级别
    file_sink->set_level(spdlog::level::trace);

    // 创建一个同时包含两个 Sink 的 Logger
    spdlog::logger logger("multi_sink", {console_sink, file_sink});

    // Logger 的最低输出等级为 debug
    logger.set_level(spdlog::level::debug);

    // 设置日志格式
    logger.set_pattern("%Y-%m-%d %H:%M:%S [%l] %v");

    logger.warn("this should appear in both console and file");

    logger.info("this message should not appear in the console, only in the file");
}
void async_example()
{
    // 初始化异步日志线程池
    spdlog::init_thread_pool(32768, 1);

    // 创建异步文件 Logger
    auto async_logger =
        spdlog::basic_logger_mt<spdlog::async_factory>(
            "async_file_logger",
            "logs/async_log.txt");

    // 设置输出格式
    async_logger->set_pattern("%Y-%m-%d %H:%M:%S [%l] %v");

    // 连续输出 100 条日志
    for (int i = 1; i < 101; ++i)
    {
        async_logger->info("Async message #{} {}", i, "hello");
    }
}
int main()
{
    // multi_sink_example();
    async_example();

    return 0;
}