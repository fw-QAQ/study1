
#include <cerrno>
#include <cstdio>
#include <iostream>

#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/wait.h>
#include <unistd.h>

using namespace std;

union semun
{
    int val;
    struct semid_ds* buf;
    unsigned short* array;
};

// 封装P/V操作
int ChangeSem(int semid, short delta)
{
    struct sembuf op {
        0,
            delta,
            0
    };

    while (semop(semid, &op, 1) < 0)
    {
        if (errno == EINTR)
            continue;

        perror("semop");
        return -1;
    }

    return 0;
}

int main()
{

    int semid = semget(IPC_PRIVATE, 1, IPC_CREAT | 0600);

    if (semid < 0)
    {
        perror("semget");
        return 1;
    }



    union semun arg {};
    arg.val = 0;
    semctl(semid, 0, SETVAL, arg);


    cout.flush();


    pid_t pid = fork();

    if (pid < 0)
    {
        perror("fork");
        semctl(semid, 0, IPC_RMID);
        return 1;
    }

    if (pid == 0)
    {

        int ret = ChangeSem(semid, -1);

        if (ret < 0)
            _exit(1);


        cout << "received signal" << endl;

        _exit(0);
    }



    cout << "parent: release token" << endl;

    int ret = ChangeSem(semid, 1);

    if (ret < 0)
    {
        semctl(semid, 0, IPC_RMID);
        waitpid(pid, nullptr, 0);
        return 1;
    }


    pid_t flag = waitpid(pid, NULL, 0);
    if (flag < 0)
    {
        perror(
            "wait fail"
        );
        return 1;
    }

    if (semctl(semid, 0, IPC_RMID) < 0)
    {
        perror(
            "semctl fail"
        );
        return 1;
    }

    return 0;
}





#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/wait.h>
#include <unistd.h>


struct Message
{
    long mtype;      // 消息类型
    char mtext[64];  // 消息内容
};

int main(void)
{

    int id = msgget(IPC_PRIVATE, IPC_CREAT | 0600); // 替换为msgget()调用

    if (id < 0)
    {
        perror("msgget");
        return 1;
    }

    printf("message queue id = %d\n", id);
    fflush(stdout);


    pid_t pid = fork(); // 替换为fork()调用

    if (pid < 0)
    {
        perror("fork");
        msgctl(id, IPC_RMID, NULL);
        return 1;
    }

    if (pid == 0)
    {
        // ========== 子进程：发送消息 ==========

        struct Message msg = {
            1,
            "hello message queue"
        };

        size_t len = strlen(msg.mtext) + 1; // 替换为正确的计算

        int ret = msgsnd(id, &msg, len, 0); // 替换为msgsnd()调用

        if (ret < 0)
        {
            perror("msgsnd");
            _exit(1);
        }

        _exit(0);
    }

    // ========== 父进程：接收消息 ==========

    struct Message received = { 0 };

    ssize_t n = msgrcv(id, &received, sizeof(received.mtext), 1, 0); // 替换为msgrcv()调用

    if (n < 0)
    {
        perror("msgrcv");
    }
    else
    {
        printf("message is: %s \n", received.mtext);
    }
    waitpid(pid, NULL, 0);

    int flag = msgctl(id, IPC_RMID, NULL);
    if (flag < 0)
    {
        perror("msgctl fail");
        return 1;
    }

    return n < 0 ? 1 : 0;
}