#include <stdio.h>
#include <unistd.h>

int g_val = 10;

int main(void)
{
    pid_t id = fork();

    if (id == 0)
    {
        g_val = 100;

        printf(
            "child: g_val=%d\n",
            g_val
        );
    }
    else if (id > 0)
    {
        sleep(2);

        printf(
            "parent: g_val=%d\n",
            g_val
        );
    }

    return 0;
}

