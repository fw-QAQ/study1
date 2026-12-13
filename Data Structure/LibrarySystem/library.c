#include "library.h"

//初始化图书借阅系统
void libraryInit(Library* pl)
{
    assert(pl);
    pl->root = NULL;
    pl->phead = ltInit();
    stackInit(&pl->st);
    pl->nextRecordId = 1;  //流水号从1开始
}

//销毁图书借阅系统
void libraryDestroy(Library* pl)
{
    assert(pl);
    binaryTreeDestroy(&pl->root);
    ltDestroy(pl->phead);
    pl->phead = NULL;
    stackDestroy(&pl->st);
}

//借阅图书
bool borrowBook(Library* pl, const char* studentId, int bookId)
{
    assert(pl);
    //先查找该图书
    BTNode* book = binaryTreeFind(pl->root, bookId);
    if (book == NULL)
    {
        printf("图书不存在。\n");
        return false;
    }
    if (book->data.remainCount == 0)
    {
        printf("剩余数量为 0，借阅失败。\n");
        return false;
    }
    if (ltFindBorrow(pl->phead, studentId, bookId))
    {
        printf("该学生尚未归还这本书，不能重复借阅。\n");
        return false;
    }

    //构建借阅记录
    Record data = { 0 };
    data.recordId = pl->nextRecordId;
    strcpy(data.studentId, studentId);
    data.bookId = bookId;
    data.borrowTime = time(NULL);  //记录借书时的系统时间

    //栈里存一份用来撤销，链表里存一份用来查找和归还
    stackPush(&pl->st, data);
    ltPushBack(pl->phead, data);

    //每借出一本，剩余数量减一，累计借阅次数加一
    book->data.remainCount--;
    book->data.borrowCount++;
    pl->nextRecordId++;
    printf("借阅成功，流水号：%d。\n", data.recordId);
    return true;
}

//归还图书
bool returnBook(Library* pl, const char* studentId, int bookId)
{
    assert(pl);
    //同一本书可能有多个学生借，归还时要同时核对学号和图书ID
    LTNode* record = ltFindBorrow(pl->phead, studentId, bookId);
    if (record == NULL)
    {
        printf("没有找到该学生对应的未归还记录。\n");
        return false;
    }

    BTNode* book = binaryTreeFind(pl->root, bookId);
    assert(book);
    //正常还书只恢复库存，保留这次借阅的次数
    book->data.remainCount++;
    ltErase(record);

    //归还的记录可能在栈中间，清空栈以免再次撤销这条记录
    pl->st.top = 0;
    printf("归还成功，已清空撤销栈。\n");
    return true;
}

//撤销上一次借阅
bool undoBorrow(Library* pl)
{
    assert(pl);
    if (stackEmpty(&pl->st))
    {
        printf("撤销栈为空，没有可撤销的借阅。\n");
        return false;
    }

    //根据栈顶记录的流水号找到链表中对应的节点
    Record data = stackTop(&pl->st);
    LTNode* record = ltFind(pl->phead, data.recordId);
    BTNode* book = binaryTreeFind(pl->root, data.bookId);
    assert(record && book);

    //撤销后这次借阅不计入排名，所以累计借阅次数也要减一
    book->data.remainCount++;
    book->data.borrowCount--;
    ltErase(record);
    stackPop(&pl->st);
    printf("已撤销流水号 %d 的借阅。\n", data.recordId);
    return true;
}
