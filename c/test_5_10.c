#define _CRT_SECURE_NO_WARNINGS
#include <cstdio>
#include<cstring>
#include<iostream>
int flag[100];
int main()
{
    char a[110];
    char b[110];
    scanf("%s %s", &a, &b);
    int tmp = strlen(b);
    for (int i = 0; i < tmp; i++)
    {
        int x = b[i] - 'a';
        flag[x] = 1;
    }
    tmp = strlen(a);
    for (int i = 0; i < tmp; i++)
    {
        if ((a[i] >= 'a' && a[i] <= 'z') || (a[i] >= 'A' || a[i] <= 'Z'))
        {
            int x = a[i] - 'a';
            if (flag[x] != 1)
            {
                printf("%c", a[i]);
            }
        }
        else
        {
            printf("%c", a[i]);
        }
    }
    return 0;
}
//const int N = 15;
//int main() 
//{
//    char a[15];
//    scanf("%s", &a);
//    int flag = strlen(a);
//    for (int i = 0; i < flag; i++)
//    {
//        printf("%c", a[i]);
//        if ((i + 1) % 3 == 0)
//        {
//            printf(",");
//        }
//    }
//    return 0;
//}