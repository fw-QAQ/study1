
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>

void Swap(int* p1, int* p2)
{
    int tmp = *p1;
    *p1 = *p2;
    *p2 = tmp;
}

void QuickSort3Way(int* a, int left, int right)
{
    if (left >= right)
    {
        return;
    }

    int key = a[left];

    int lt = left;
    int i = left + 1;
    int gt = right;

    while (i <= gt)
    {
        if (a[i] < key)
        {
            Swap(&a[i], &a[lt]);
            lt++;
            i++;
        }
        else if (a[i] > key)
        {
            Swap(&a[i], &a[gt]);
            gt--;
        }
        else
        {
            i++;
        }
    }

    QuickSort3Way(a, left, lt - 1);
    QuickSort3Way(a, gt + 1, right);
}
