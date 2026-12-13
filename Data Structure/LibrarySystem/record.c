#include "library.h"

//申请一个链表节点
LTNode* buyLTNode(LTDataType x)
{
    LTNode* node = (LTNode*)malloc(sizeof(LTNode));
    if (node == NULL)
    {
        perror("malloc fail");
        exit(1);
    }

    node->val = x;
    node->prev = NULL;
    node->next = NULL;
    return node;
}

//初始化带头双向循环链表
LTNode* ltInit(void)
{
    Record data = { 0 };
    LTNode* phead = buyLTNode(data);
    //空链表只有头节点，前后指针都指向自己
    phead->next = phead;
    phead->prev = phead;
    return phead;
}

//在pos后面插入一条借阅记录
void ltInsert(LTNode* pos, LTDataType x)
{
    assert(pos);
    LTNode* node = buyLTNode(x);
    //先让新节点指向原来的后继，再修改pos的next
    node->next = pos->next;
    node->prev = pos;
    pos->next->prev = node;
    pos->next = node;
}

//尾插借阅记录
void ltPushBack(LTNode* phead, LTDataType x)
{
    assert(phead);
    ltInsert(phead->prev, x);  //头节点的前一个节点就是尾节点
}

//根据借阅流水号查找节点
LTNode* ltFind(LTNode* phead, int recordId)
{
    assert(phead);
    LTNode* cur = phead->next;
    while (cur != phead)
    {
        if (cur->val.recordId == recordId)
        {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

//根据学号和图书ID查找未归还的记录
LTNode* ltFindBorrow(LTNode* phead, const char* studentId, int bookId)
{
    assert(phead);
    LTNode* cur = phead->next;
    while (cur != phead)
    {
        if (cur->val.bookId == bookId && strcmp(cur->val.studentId, studentId) == 0)
        {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

//删除指定节点
void ltErase(LTNode* pos)
{
    assert(pos);
    //把要删除节点的前后两个节点直接连起来
    pos->next->prev = pos->prev;
    pos->prev->next = pos->next;
    free(pos);
}

//打印所有未归还的借阅记录
void ltPrint(LTNode* phead)
{
    assert(phead);
    if (phead->next == phead)
    {
        printf("当前没有未归还的借阅记录。\n");
        return;
    }

    LTNode* cur = phead->next;
    printf("流水号 | 学号 | 图书编号 | 借阅时间\n");
    while (cur != phead)
    {
        //把借书时保存的时间转换为本地时间
        struct tm* t = localtime(&cur->val.borrowTime);
        printf("%d | %s | %d | ", cur->val.recordId, cur->val.studentId, cur->val.bookId);
        //年份从1900年开始计算，月份从0开始计算
        printf("%d-%02d-%02d %02d:%02d:%02d\n", t->tm_year + 1900, t->tm_mon + 1,
            t->tm_mday, t->tm_hour, t->tm_min, t->tm_sec);
        cur = cur->next;
    }
}

//销毁链表，最后释放头节点
void ltDestroy(LTNode* phead)
{
    assert(phead);
    LTNode* cur = phead->next;
    while (cur != phead)
    {
        //释放当前节点前，先保存下一个节点的地址
        LTNode* next = cur->next;
        free(cur);
        cur = next;
    }
    free(phead);
}
