
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

int main(void)
{
    const char* path = "./myfifo";

    // TODO 1：使用open()以只写方式打开FIFO
    int fd = open(path, O_WRONLY); // 替换为open()调用

    if (fd < 0)
    {
        perror("open");
        return 1;
    }

    char buffer[1024];

    printf("client: enter messages (Ctrl+D to exit)\n");

    // TODO 2：使用fgets()循环读取标准输入
    // 提示：fgets(buffer, sizeof(buffer), stdin)
    while (1)
    {
        char* line = fgets(buffer, sizeof(buffer), stdin); // 替换为fgets()调用

        if (line == NULL)
            break;

        // TODO 3：使用strlen()获取输入内容的长度
        size_t len = strlen(buffer); // 替换为strlen()调用

        size_t done = 0;

        // 确保全部字节都写入
        while (done < len)
        {
            // TODO 4：调用write()
            // 从buffer + done开始写入
            // 需要写入len - done字节
            ssize_t n = write(fd, buffer, len - done); // 替换为write()调用

            if (n < 0 && errno == EINTR)
            {
                continue;
            }

            if (n < 0)
            {
                perror("write");
                close(fd);
                return 1;
            }

            if (n == 0)
            {
                fprintf(stderr, "write returned zero\n");
                close(fd);
                return 1;
            }

            done += (size_t)n;
        }
    }

    // TODO 5：关闭FIFO写端，通知服务器EOF
    close(fd);

    return 0;
}


//#include <errno.h>
//#include <stdio.h>
//#include <sys/stat.h>
//#include <fcntl.h>
//#include <unistd.h>
//
//int main(void)
//{
//    const char* path = "./myfifo";
//    if (mkfifo("myfifo", 0666) < 0 && errno != EEXIST)
//    {
//        perror("make fifo fail");
//        return 1;
//    }
//    // TODO 1：使用mkfifo()创建命名管道
//    // 权限设置为0600
//    // 如果创建失败且errno != EEXIST，打印错误并退出
//
//
//    printf("server: waiting for client...\n");
//
//    // TODO 2：使用open()以只读方式打开FIFO
//    // 注意：默认情况下可能阻塞等待客户端
//    int fd = open(path, O_RDONLY); // 替换为正确的open()调用
//
//    if (fd < 0)
//    {
//        perror("open");
//        return 1;
//    }
//
//    char buffer[1024];
//
//    int exit_code = 0;
//
//    // 循环接收客户端消息
//    while (1)
//    {
//        // TODO 3：调用read()从管道读取数据
//        // 最多读取sizeof(buffer)字节
//        ssize_t n = read(fd, buffer, sizeof(buffer)); // 替换为read()调用
//
//        if (n > 0)
//        {
//            fwrite(buffer, sizeof(char), (size_t)n, stdout);
//            fflush(stdout);
//            // TODO 4：使用fwrite()输出实际读取的字节
//            // 然后调用fflush(stdout)刷新输出
//
//        }
//        else if (n == 0)
//        {
//            printf("\nserver: client closed\n");
//            break;
//        }
//        else if (errno != EINTR)
//        {
//            perror("read");
//            exit_code = 1;
//            break;
//        }
//        // 如果errno == EINTR，继续下一次循环
//    }
//
//    // TODO 5：使用close()关闭FIFO读端
//    close(fd);
//
//    // TODO 6：使用unlink()删除FIFO文件
//    // 建议判断unlink()是否成功
//    int flag = unlink(path);
//    if (flag < 0)
//    {
//        perror("unlink fail");
//        return 1;
//    }
//    return exit_code;
//}