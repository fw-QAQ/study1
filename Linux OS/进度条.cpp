#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define WIDTH 50
void ProgressBar(void);
int main()
{
    ProgressBar();
    return 0;
}
void ProgressBar(void)
{
    char bar[WIDTH + 1];
    memset(bar, 0, sizeof(bar));
    const char* spinner = "|/-\\";
    int spinner_len = strlen(spinner);

    for (int i = 0; i <= 100; ++i)
    {
        int count = i * WIDTH / 100;
        memset(bar, '=', count);

        bar[count] = '\0';
        printf("[%-50s] [%3d%%] [%c]\r", bar, i,
            spinner[i % spinner_len]
        );

        fflush(stdout);
        usleep(50000);
    }

    printf("\n");
}

