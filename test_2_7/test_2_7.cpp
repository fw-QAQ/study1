#include <stdio.h>
#include <string.h>
int main() {
    int arr[] = { 3,4,6,4,2,5,3,};
    int l = 0;
    int r = sizeof(arr) / sizeof(arr[0])-1;
    for (l, r; l <r; l++, r--)
    {
        if (arr[l] % 2 == 0 && arr[r]%2==1)
        {
            int temp = 0;
            temp = arr[l];
            arr[l] = arr[r];
            arr[r] = temp;
        }
        else if (arr[l] % 2 == 0)
        {
            l--;
        }
        else if (arr[r] % 2 == 1)
        {
            r++;
        }
       


    }
    for (int i = 0; i < sizeof(arr) / sizeof(arr[0]); i++)
    {
        printf("%d ", arr[i]);
    }
    return 0;
} 