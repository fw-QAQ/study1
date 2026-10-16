#define _POSIX_C_SOURCE 200809L 
#include<signal.h>
#include<unistd.h>
#include<stdio.h>
#include<string.h>
#include<iostream>


// TODO 2：
// 如需记录处理次数，可以定义两个
// volatile sig_atomic_t 类型的全局计数器
// 分别统计2号和40号信号
volatile sig_atomic_t sig_2 = 0;
volatile sig_atomic_t sig_40 = 0;

// 自定义信号处理函数
void swap(char* a, char* b)
{
    char tmp = *a;
    *a = *b;
    *b = tmp;
    return;
}
void sigcb(int signo)
{
    if (signo == SIGINT)
    {
        ++sig_2;

        const char msg[] = "received signal: 2\n";

        write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    }
    else if (signo == 40)
    {
        ++sig_40;

        const char msg[] = "received signal: 40\n";

        write(STDOUT_FILENO, msg, sizeof(msg) - 1);
    }
}
bool SetSignal(int signo)
{
    struct sigaction act {};

    act.sa_handler = sigcb;
    act.sa_flags = 0;

    if (sigemptyset(&act.sa_mask) < 0)
        return false;

    if (sigaction(signo, &act, nullptr) < 0)
        return false;

    return true;
}

// 程序入口
int main(void)
{
    // ========== 第一阶段：准备信号处理 ==========

    // TODO 4：
    // 使用getpid()获取当前进程PID
    // 打印PID，方便另一个终端发送信号
    pid_t pid = getpid();
    printf("当前进程pid:%d\n", pid);
    // TODO 5：
    // 使用sigaction()注册2号信号
    // 使用sigaction()注册40号信号
    // 两种信号都交给sigcb处理
    // 检查函数返回值
    if (!SetSignal(SIGINT) || !SetSignal(40))
    {
        perror("sigaction");
        return 1;
    };

    // ========== 第二阶段：设置信号阻塞 ==========

    // TODO 6：
    // 定义sigset_t类型变量
    // 使用sigemptyset()初始化为空信号集
    sigset_t flag;
    sigemptyset(&flag);
    if (sigaddset(&flag, SIGINT) < 0)
    {
        perror("set signal fail");
        return 1;
    }
    if (sigaddset(&flag, 40) < 0)
    {
        perror("set signal fail");
        return 1;
    }
    // TODO 7：
    // 使用sigaddset()添加SIGINT
    // 再添加40号实时信号
    // 检查返回值


    // TODO 8：
    // 使用sigprocmask()阻塞上述信号
    // 使用SIG_BLOCK
    // 建议保存旧信号屏蔽字
    if (sigprocmask(SIG_BLOCK, &flag, NULL) < 0)
    {
        perror("signal mask fail");
        return 1;
    }

    // TODO 9：
    // 输出提示信息：
    // signals 2 and 40 are blocked
    // send signals, then press Enter
    std::cout << "信号2和40已经被阻塞" << std::endl;
    std::cout << "请发出信号,然后按下enter" << std::endl;

    // ========== 第三阶段：观察Pending状态 ==========

    // TODO 10：
    // 等待用户按Enter
    // 确保两个信号都发送了5次
    printf("请在另一个终端发送信号,完成后按Enter继续...\n");
    getchar();

    // TODO 11：
    // 使用sigpending()获取待处理信号集
    // 使用sigismember()分别检查2和40
    // 打印两个信号是否处于Pending状态
    sigset_t pending;
    sigpending(&pending);
    printf("SIGINT pending: %d\n",
        sigismember(&pending, SIGINT));

    printf("Signal 40 pending: %d\n",
        sigismember(&pending, 40));

    // ========== 第四阶段：解除信号阻塞 ==========

    // TODO 12：
    // 使用sigprocmask()解除阻塞
    // 提示：SIG_UNBLOCK
    // 检查返回值
    fflush(stdout);
    if (sigprocmask(SIG_UNBLOCK, &flag, NULL) < 0)
    {
        perror("unblock fail");
        return 1;
    }

    // TODO 13：
    // 观察两个信号的处理次数
    // 可以再次等待用户按Enter
    // 然后在main中打印计数器结果

    printf("SIGINT handled: %d time\n", sig_2);
    printf("Signal 40 handled: %d times\n", sig_40);

    return 0;
    // TODO 14：
    // 程序正常退出
}
// void swap(char *a,char *b)
// {
//     char tmp = *a;
//     *a = *b;
//     *b = tmp;
//     return;
// }
// // 自定义信号处理函数
// void sigcb(int signo)
// {
//     char buffer[1024];
//     int n = 0;
//     while(signo)
//     {
//         buffer[n++] = '0' + signo%10;
//         signo/=10;
//     }
//     int left = 0,right = n - 1;
//     while(left<right)
//     {
//         swap(&buffer[left++],&buffer[right--]);
//     }
//     buffer[n++]= '\n';
//     buffer[n] = '\0';
//     write(STDOUT_FILENO,&buffer,strlen(buffer));
//     fflush(stdout);

// }


// int main(void)
// {

//     pid_t pid = getpid();
//     printf("当前进程的pid:%d\n",pid);

//     struct sigaction act{
//         0
//     };


//     sigemptyset(&act.sa_mask);
//     act.sa_flags = 0;
//     act.sa_handler = sigcb;
//     if(sigaction(SIGINT, &act, NULL) < 0)
//     {
//         perror("signal fail");
//         return 1;
//     }
//     if(sigaction(SIGUSR1, &act, NULL) < 0)
//     {
//         perror("signal fail");
//         return 1;
//     }

//     printf("进程正在等待信号\n");
//     while(true)
//     {
//         pause();
//     }

// }

// 自定义信号处理函数
// void sigcb(int signo)
// {

//     char a = '0' + signo;
//     write(STDOUT_FILENO,&a,sizeof(char));
//     fflush(stdout);
// }


// 程序入口
// int main(void)
// {

//     pid_t pid = getpid();
//     printf("当前进程的pid:%d\n",pid);
//     if(signal(SIGINT,sigcb) == SIG_ERR)
//     {
//         perror("signal error");
//         return 1;
//     }
//      if(signal(SIGUSR1,sigcb) == SIG_ERR)
//     {
//         perror("signal error");
//         return 1;
//     }


//     printf("用户程序正在等待信号\n");
//     while(true)
//     {
//         pause();
//     }

// }
