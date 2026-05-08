#include<iostream>
#include<vector>
#include<cstdio>
#include<assert.h>
#include"SeqList.h"
using namespace std;
#define INIT_CAPACITY 4


void SeqListInit(SLT* psl)
{
    assert(psl);
    psl->a = NULL;
    psl->size = 0;
    psl->capacity = 0;
}
void SeqListDesTroy(SLT* psl)
{
    assert(psl);
    free(psl->a);
    psl->a = NULL;
    psl->size = 0;
    psl->capacity = 0;
}
void SeqListPrint(SLT sl)
{
    assert(sl.a);
    printf("name:%s\n", sl.a->name);
    printf("sex:%s\n", sl.a->sex);
    printf("age:%d\n", sl.a->age);
    printf("tel:%s\n", sl.a->tel);
    printf("addr:%s\n", sl.a->addr);
}

void CheckCapacity(SLT* psl)
{
    assert(psl);
    if (psl->size == psl->capacity)
    {
        int new_capacity = psl->capacity == 0 ? INIT_CAPACITY : psl->capacity * 2;
        SQDataType* tmp = (SQDataType*)realloc(psl->a, new_capacity * sizeof(SQDataType));
        if (tmp == NULL)
        {
            perror("扩容失败");
            exit(1);
        }
        ps->a = tmp;
        ps->capacity = new_capacity;

    }
    return;
}

//头部插入删除 / 尾部插入删除
void SLPushBack(SL* ps, SLDataType x)
{
     assert(ps);
     SLCheckCapacity(ps);
     ps->a[ps->size] = x;
     ps->size++;
}
void SLPopBack(SL* ps)
{
    assert(ps);
    assert(ps->size > 0);
    ps->size--;
}
void SLPushFront(SL* ps, SLDataType x)
{
    assert(ps);
    SLCheckCapacity(ps);
    int flag = ps->size - 1;
    while (flag >= 0)
    {
        ps->a[flag + 1] = ps->a[flag];
        flag--;
    }
    ps->a[0] = x;
    ps->size++;
}
void SLPopFront(SL* ps)
{
    assert(ps);
    assert(ps->size > 0);   
    int flag = ps->size - 1;
    for (int i = 1; i <= flag; i++)
    {
        ps->a[i - 1] = ps->a[i];
    }
    ps->size--;
}


void SLInsert(SL* ps, int pos, SLDataType x)
{
    assert(ps);
    assert(pos >= 0 && pos <= ps->size);
    SLCheckCapacity(ps);
    int end = ps->size - 1;
    while (end >= pos)
    {
        ps->a[end + 1] = ps->a[end];
        end--;
    }
    ps->a[pos] = x;
    ps->size++;
}
void SLErase(SL* ps, int pos)
{
    assert(ps);
    assert(pos >= 0 && pos < ps->size);
    int begin = pos + 1;
    while (begin < ps->size)
    {
        ps->a[begin - 1] = ps->a[begin];
        begin++;
    }
    ps->size--;
}

int SLFind(SL* ps, SLDataType x)
{
    assert(ps);
    for (int i = 0; i < ps->size; i++)
    {
        if (ps->a[i] == x)
        {
            return i;
        }
    }
    return -1;
}

