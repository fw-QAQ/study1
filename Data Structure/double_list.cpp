#define _CRT_SECURE_NO_WARNINGS 1
#include <cstdio>
#include <cassert>
#include <cstdlib>
typedef int LTDataType;
typedef struct ListNode
{
	int val;
	struct ListNode* prev;
	struct ListNode* next;
}LTNode;

//void LTInit(LTNode** pphead);
LTNode* BuyLTNode(LTDataType x)
{
    LTNode* node = (LTNode*)malloc(sizeof(LTNode));
    if (node == NULL)
    {
        perror("malloc fail");
        exit(1);
    }

    node->val= x;
    node->next = NULL;
    node->prev = NULL;

    return node;
}

LTNode* LTInit()
{
    LTNode* phead = BuyLTNode(0);

    phead->next = phead;
    phead->prev = phead;

    return phead;
}
void LTDestroy(LTNode* phead)
{
    assert(phead);
    LTNode* cur = phead->next;
    while (cur != phead)
    {
        LTNode* next = cur->next;
        free(cur);
        cur = next;
    }
    free(phead);
    return;
}
void LTPrint(LTNode* phead)
{
    assert(phead);
    LTNode* cur = phead->next;
    while (cur != phead)
    {
        printf("%d <-> ", cur->val);
        cur = cur->next;
    }
    printf("head\n");
}
bool LTEmpty(LTNode* phead)
{
    assert(phead);
    return phead->next == phead;
}

void LTPushBack(LTNode* phead, LTDataType x)
{
    assert(phead);
    LTInsert(phead->prev, x);
}
void LTPopBack(LTNode* phead)
{
    assert(phead);
    assert(!LTEmpty(phead));
    LTErase(phead->prev);
}

void LTPushFront(LTNode* phead, LTDataType x)
{
    assert(phead);

    LTInsert(phead, x);
}
void LTPopFront(LTNode* phead)
{
    assert(phead);
    assert(!LTEmpty(phead));

    LTErase(phead->next);
}
//在pos位置之后插入数据
void LTInsert(LTNode* pos, LTDataType x)
{
    assert(pos);
    LTNode* node = BuyLTNode(x);
    node->next = pos->next;
    node->prev = pos;
    pos->next->prev = node;
    pos->next = node;
}
void LTErase(LTNode* pos)
{
    assert(pos);
    pos->next->prev = pos->prev;
    pos->prev->next = pos->next;
    free(pos);
    return;
}
LTNode* LTFind(LTNode* phead, LTDataType x)
{
    assert(phead);

    LTNode* cur = phead->next;

    while (cur != phead)
    {
        if (cur->val == x)
        {
            return cur;
        }

        cur = cur->next;
    }

    return NULL;
}