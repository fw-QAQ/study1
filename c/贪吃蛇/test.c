#define _CRT_SECURE_NO_WARNINGS
#include"snake.h"

#include<locale.h>
void test()
{
    system("cls");
    int ch = 0;
    do {
        Snake snake = { 0 };
        GameStart(&snake);
        GameRun(&snake);
        GameEnd(&snake);
        SetPos(20, 15);
        wprintf(L"要再来一局吗？（Y/N）：");
        ch = getchar();
        while(getchar() != '\n');
    } while (ch == 'Y' || ch == 'y');
}
int main()
{
    setlocale(LC_ALL, "");
    srand((unsigned int)time(NULL));
    test();
    return 0;
}
