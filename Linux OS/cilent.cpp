
#include <stdio.h>
#include <sys/ipc.h>
#include <sys/shm.h>

#define SHM_SIZE 4096

int main(void)
{
    const char* path = "./ipc.key";


    key_t key = ftok(path, 'M');

    if (key == (key_t)-1)
    {
        perror("ftok");
        return 1;
    }


    int shmid = shmget(key, 4096, 0);

    if (shmid < 0)
    {
        perror("shmget");
        return 1;
    }


    void* addr = shmat(shmid, NULL, SHM_RDONLY); // 替换为shmat()

    if (addr == (void*)-1)
    {
        perror("shmat");
        return 1;
    }


    const char* p = (const char*)addr;
    printf("%s\n", p);


    int i = shmdt(addr);
    if (i < 0)
    {
        perror("shmdt fail");
        return 1;
    }

    return 0;
}
