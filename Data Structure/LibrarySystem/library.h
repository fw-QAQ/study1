#pragma once

#define _CRT_SECURE_NO_WARNINGS 1
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>

#define NAME_LEN 128        //图书名的最大长度
#define AUTHOR_LEN 64       //作者名的最大长度
#define STUDENT_ID_LEN 9    //学号最多9位
#define INIT_CAPACITY 4     //栈的初始大小

//存储图书的结构体
typedef struct Book
{
    int bookId;                 //图书ID
    char name[NAME_LEN];        //图书名
    char author[AUTHOR_LEN];    //作者名
    int totalCount;             //该图书总数
    int remainCount;            //该图书剩下多少本
    int borrowCount;            //累计借阅次数，归还时不减
}Book;

typedef Book BTDataType;
//以图书ID为关键字建立二叉排序树
typedef struct BinaryTreeNode
{
    BTDataType data;
    struct BinaryTreeNode* left;
    struct BinaryTreeNode* right;
}BTNode;

//借阅记录
typedef struct Record
{
    int recordId;                   //借阅ID
    char studentId[STUDENT_ID_LEN + 1];  //多留一位存放'\0'
    int bookId;                     //书的ID
    time_t borrowTime;              //借阅时间
}Record;

typedef Record LTDataType;
//用链表管理借阅记录
typedef struct ListNode
{
    LTDataType val;        //一条未归还的借阅记录
    struct ListNode* prev;
    struct ListNode* next;
}LTNode;

//用栈管理借阅记录便于撤销操作
typedef Record STDataType;
typedef struct Stack
{
    STDataType* a;
    int top;        //栈中有效元素个数
    int capacity;   //栈的容量
}Stack;

//管理图书和借阅记录的结构体
typedef struct Library
{
    BTNode* root;       //图书二叉排序树的根节点
    LTNode* phead;      //借阅链表的头节点
    Stack st;           //保存可以撤销的借阅记录
    int nextRecordId;   //下一次借阅的流水号
}Library;

//创建图书节点
BTNode* createNode(BTDataType x);
//插入节点
bool binaryTreeInsert(BTNode** root, BTDataType x);
//查找节点
BTNode* binaryTreeFind(BTNode* root, int bookId);
//删除节点
bool binaryTreeErase(BTNode** root, int bookId);
//中序遍历，按图书ID从小到大打印
void binaryTreeInOrder(BTNode* root);
//销毁二叉排序树
void binaryTreeDestroy(BTNode** root);
//统计图书种类数
int binaryTreeSize(BTNode* root);
//树的高度
int binaryTreeHeight(BTNode* root);
//打印一本书的信息
void printBook(Book data);

//中序遍历，把图书存到有序数组中
void binaryTreeToArray(BTNode* root, Book* a, int* pi);
//顺序查找，返回图书下标，没找到返回-1
int seqSearch(Book* a, int n, int bookId, int* count);
//在按图书ID升序排列的数组中二分查找
int binarySearch(Book* a, int n, int bookId, int* count);
//比较两种查找方法各查看了多少个元素
void compareSearch(BTNode* root, int bookId);

//交换两本书的全部信息
void swap(Book* px, Book* py);
//向上调整小根堆
void adjustUp(Book* a, int child);
//向下调整小根堆
void adjustDown(Book* a, int n, int parent);
//按累计借阅次数从大到小排序
void heapSort(Book* a, int n);
//打印借阅次数最多的三种图书
void showTop3(BTNode* root);

//申请一个借阅记录节点
LTNode* buyLTNode(LTDataType x);
//初始化链表
LTNode* ltInit(void);
//在pos后面插入节点
void ltInsert(LTNode* pos, LTDataType x);
//尾插一条借阅记录
void ltPushBack(LTNode* phead, LTDataType x);
//根据流水号查找记录，用于撤销借阅
LTNode* ltFind(LTNode* phead, int recordId);
//根据学号和图书ID查找记录，用于借书和还书
LTNode* ltFindBorrow(LTNode* phead, const char* studentId, int bookId);
//删除记录
void ltErase(LTNode* pos);
//打印记录
void ltPrint(LTNode* phead);
//销毁链表
void ltDestroy(LTNode* phead);

//初始化栈
void stackInit(Stack* ps);
//入栈
void stackPush(Stack* ps, STDataType x);
//出栈
void stackPop(Stack* ps);
//取栈顶记录
STDataType stackTop(Stack* ps);
//判断栈是否为空
int stackEmpty(Stack* ps);
//销毁栈
void stackDestroy(Stack* ps);

//初始化图书借阅系统
void libraryInit(Library* pl);
//释放树、链表和栈占用的空间
void libraryDestroy(Library* pl);
//借书并登记借阅记录
bool borrowBook(Library* pl, const char* studentId, int bookId);
//归还指定学生借的书
bool returnBook(Library* pl, const char* studentId, int bookId);
//撤销最近一次借阅
bool undoBorrow(Library* pl);
