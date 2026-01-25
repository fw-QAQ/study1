#include<cstdio>
#include<cmath>
int a = 101;
int main()
{ 
    int count = 0;
    for (int i = 101; i <= 199; i += 2) {
        int isPrime = 1;  // 假设是素数

        // 检查是否为素数
        for (int j = 3; j <i; j += 2) {
            if (i % j == 0) {
                isPrime = 0;  // 不是素数
                break;
            }
        }

        if (isPrime) {
            printf("%d ", i);
            count++;
            if (count % 10 == 0) {
                printf("\n");
            }
        }
    }
return 0;
}
	