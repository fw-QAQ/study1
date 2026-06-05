#include<stdio.h>
#include<assert.h>
#include<stdlib.h>
void _MergeSort(int* a, int left, int right, int* tmp)
{
    if (left >= right)
    {
        return;
    }
    int mid = left + (right - left) / 2;
    _MergeSort(a, left, mid, tmp);
    _MergeSort(a, mid + 1, right, tmp);
    int begain1 = left;
    int end1 = mid;
    int begain2 = mid + 1;
    int end2 = right;
    int i = left;
    while (begain1 <= end1 && begain2 <= end2)
    {
        if (a[begain1] < a[begain2])
        {
            tmp[i++] = a[begain1++];
        }
        else
        {
            tmp[i++] = a[begain2++];
        }
    }
    while (begain1 <= end1)
    {
        tmp[i++] = a[begain1++];
    }
    while (begain2 <= end2)
    {
        tmp[i++] = a[begain2++];
    }
    for (int j = left; j <= right; j++)
    {
        a[j] = tmp[j];
    }
}
void MergeSort(int* a, int n)
{
    int* tmp = (int*)malloc(sizeof(int) * n);
    if (tmp == NULL)
    {
        perror("malloc fail");
        exit(1);
    }
    _MergeSort(a, 0, n - 1, tmp);
    free(tmp);
}



void CountSort(int* a, int n)
{
    int min = a[0];
    int max = a[0];

    for (int i = 1; i < n; i++)
    {
        if (a[i] < min)
        {
            min = a[i];
        }

        if (a[i] > max)
        {
            max = a[i];
        }
    }

    int range = max - min + 1;

    int* count = (int*)calloc(range, sizeof(int));
    if (count == NULL)
    {
        perror("calloc fail");
        exit(1);
    }

    for (int i = 0; i < n; i++)
    {
        count[a[i] - min]++;
    }

    int index = 0;

    for (int i = 0; i < range; i++)
    {
        while (count[i]--)
        {
            a[index++] = i + min;
        }
    }

    free(count);

}

int main()
{
	int a[40] = { 11,23,434,12,1,23,24,45,7,23,54,12,54,2,446,214,5,21,5,2311,3,14,6,31,4462,13545,2,1141,43,542,3,53,2,564323,564,2,45,454,524,6353 };

    MergeSort(a, 40);
	for (int i = 0; i < (sizeof(a) / sizeof(a[0])); i++)
	{
		printf("%d ", a[i]);
	}

	return 0;
}