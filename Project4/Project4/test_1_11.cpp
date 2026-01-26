#define _CRT_SECURE_NO_WARNINGS 1
#include <stdio.h>

int main() {
    int n;
    int low = 1, high = 99;
    int guess;
    int attempts = 0;

    // 输入要猜的数字
    printf("请输入一个1到99之间的整数：");
    scanf("%d", &n);

    if (n <= 0 || n >= 100) {
        printf("数字必须在1到99之间！\n");
        return 1;
    }

    // 使用二分法猜数字
    while (low <= high) {
        attempts++;
        guess = (low + high) / 2;

        printf("第%d次猜测：%d", attempts, guess);

        if (guess == n) {
            printf(" → 猜中了！\n");
           ;
            break;
        }
        else if (guess > n) {
            printf(" 太大\n");
            high = guess - 1;
        }
        else {
            printf(" 太小\n");
            low = guess + 1;
        }
    }

    return 0;
}