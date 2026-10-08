#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

int main()
{
    pid_t pid = fork();

    if (pid < 0)
    {
        // fork 创建子进程失败
        perror("fork");
        return 1;
    }
    else if (pid == 0)
    {
        // 子进程
        printf("child process: pid = %d\n", getpid());
        printf("before exec...\n");

        // 用 ls 程序替换当前子进程
        // 相当于执行：ls -l -a
        execlp("ls", "ls", "-l", "-a", (char*)NULL);

        // 如果 exec 成功，下面这行永远不会执行
        perror("execlp");
        exit(1);
    }
    else
    {
        // 父进程
        printf("parent process: pid = %d, child pid = %d\n",
            getpid(), pid);

        // 等待子进程执行结束
        wait(NULL);

        printf("child process finished.\n");
    }

    return 0;
}

