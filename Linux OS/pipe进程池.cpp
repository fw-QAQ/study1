#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <vector>

#include <unistd.h>
#include <sys/wait.h>

using namespace std;

// 保证完整写入指定字节数
bool WriteAll(int fd, const void* data, size_t length)
{
    const char* p = static_cast<const char*>(data);

    while (length > 0)
    {
        ssize_t n = write(fd, p, length);

        if (n < 0 && errno == EINTR)
            continue;

        if (n <= 0)
            return false;

        p += n;
        length -= static_cast<size_t>(n);
    }

    return true;
}

// 读取一个完整的int任务
// 1: 成功  0: EOF  -1: 出错
int ReadTask(int fd, int& task)
{
    char* p = reinterpret_cast<char*>(&task);
    size_t left = sizeof(task);

    while (left > 0)
    {
        ssize_t n = read(fd, p, left);

        if (n < 0 && errno == EINTR)
            continue;

        if (n < 0)
            return -1;

        if (n == 0)
            return left == sizeof(task) ? 0 : -1;

        p += n;
        left -= static_cast<size_t>(n);
    }

    return 1;
}

// 保存一个Worker的通信信息
struct Channel
{
    int wfd;
    pid_t pid;
};

int main()
{
    constexpr int WORKERS = 3;

    vector<Channel> channels;

    cout.flush();

    // =========== 第一阶段：创建进程池 ===========

    for (int i = 0; i < WORKERS; ++i)
    {
        int fds[2] = { -1, -1 };
        int flag = pipe(fds);
        if (flag < 0)
        {
            perror("pipe");
            return 1;
        }
        // TODO 1:
        // 调用pipe()创建管道
        // 如果失败，使用perror()打印错误并退出


        // TODO 2:
        // 使用fork()创建子进程
        pid_t pid = fork(); // 替换为正确的调用

        if (pid < 0)
        {
            perror("fork");
            close(fds[0]);
            close(fds[1]);
            return 1;
        }

        if (pid == 0)
        {
            // =========== Worker子进程 ===========

            // TODO 3:
            // 子进程只负责读取任务
            // 关闭自己管道的写端
            close(fds[1]);
            for (const auto& a : channels)
            {
                close(a.wfd);
            }
            // TODO 4:
            // 关闭从Master继承的历史管道写端
            // 提示：遍历channels，关闭ch.wfd


            int task = 0;
            int result = 0;

            // TODO 5:
            // 调用ReadTask()，循环读取任务
            // result == 1：正常处理
            // result == 0：收到EOF，退出循环
            // result == -1：读取失败

            while (true)
            {
                result = ReadTask(fds[0], task);

                if (result == 0)
                    break;

                if (result < 0)
                {
                    cerr << "ReadTask failed" << endl;
                    break;
                }

                // TODO 6:
                // 打印当前Worker PID以及任务编号
                // 提示：getpid()、cout、task
                cout << "Worker:" << getpid() << "Executes task" << task << endl;

            }

            // TODO 7：
            // 关闭当前Worker管道的读端
            close(fds[0]);

            // 子进程结束
            _exit(result == 0 ? 0 : 1);
        }

        // =========== Master父进程 ===========

        // TODO 8：
        // Master只向Worker写任务
        // 关闭当前管道的读端
        close(fds[0]);
        // 保存管道写端和子进程PID
        channels.push_back(Channel{ fds[1], pid });
    }

    // =========== 第二阶段：分发任务 ===========

    for (int task = 0; task < 9; ++task)
    {
        // 使用轮询策略选择Worker
        Channel& ch =
            channels[task % channels.size()];

        // TODO 9：
        // 调用WriteAll()向Worker发送task
        // 注意需要传入task的地址及字节数

        bool success = WriteAll(ch.wfd, &task, sizeof(task)); // 替换为WriteAll()调用

        if (!success)
        {
            cerr << "Failed to send task "
                << task << endl;
        }
    }

    // =========== 第三阶段：关闭通信通道 ===========

    // TODO 10：
    // 遍历channels
    // 关闭Master持有的所有写端
    // 让Worker在读取完任务后收到EOF
    for (auto a : channels)
    {
        close(a.wfd);
    }

    // =========== 第四阶段：回收子进程 ===========

    // TODO 11：
    // 遍历channels
    // 使用waitpid()等待每个Worker退出
    for (auto a : channels)
    {
        int status = 0;
        pid_t n = waitpid(a.pid, &status, 0);
        if (n < 0)
        {
            perror("wait fail");
            return -1;
        }
    }

    cout << "Master finished." << endl;

    return 0;
}





// #include <iostream>
// #include <string>
// #include <cstdio>
// #include <unistd.h>
// #include <sys/types.h>
// #include <sys/wait.h>

// int main()
// {
//     int fd[2];

//     int ret = pipe(fd);
//     if(ret < 0)
//     {
//         perror("pipe");
//         return -1;
//     }
//     pid_t pid = fork(); 

//     if (pid < 0)
//     {
//         perror("fork");
//         close(fd[0]);
//         close(fd[1]);
//         return 1;
//     }
//     else if (pid == 0)
//     {
//        close(fd[1]);


//         char buffer[100] = {};

//         // TODO 4：调用 read()
//         ssize_t n = read(fd[0],buffer,sizeof(buffer)); // 替换为正确的调用

//         if (n > 0)
//         {
//             buffer[n] = '\0';
//             std::cout << buffer << std::endl;

//         }
//         else if (n < 0)
//         {
//             perror("read");
//         }

//         close(fd[0]);
//         return n < 0 ? 1 : 0;
//     }
//     else
//     {
//         close(fd[0]);
//         std::string msg = "i am father";
//         write(fd[1],msg.c_str(),msg.size());
//         close(fd[1]);
//         wait(NULL);
//     }

//     return 0;
// }