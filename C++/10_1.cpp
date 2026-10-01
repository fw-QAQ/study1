#include <stdio.h>

#include <stdlib.h>

#include <unistd.h>

#include <sys/wait.h>



int main()

{

    pid_t pid = fork();



    if (pid < 0)

    {

        perror("fork");

        return 1;

    }

    else if (pid == 0)

    {



        printf("Child process: PID = %d, PPID = %d\n",

            getpid(), getppid());



        printf("Child process exits now.\n");



        exit(0);

    }

    else

    {



        printf("Parent process: PID = %d\n", getpid());

        printf("Child PID = %d\n", pid);







        sleep(60);





        wait(NULL);



        printf("Child process has been reaped.\n");

    }



    return 0;