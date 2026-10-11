#include <stdio.h>
#include <string.h>

int main()
{
    FILE* fp = fopen("bite", "w+");

    if (fp == NULL)
    {
        perror("fopen");
        return 1;
    }

    char str[] = "linux so easy!";
    fwrite(str, sizeof(char), strlen(str), fp);
    fseek(fp, 0, SEEK_SET);
    char buf[100] = { 0 };
    size_t n = fread(buf, sizeof(char), sizeof(buf) - 1, fp);
    buf[n] = '\0';

    printf("读到的内容: %s\n", buf);
    fclose(fp);

    return 0;
}