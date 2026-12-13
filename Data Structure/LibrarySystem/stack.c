#include "library.h"

//初始化栈
void stackInit(Stack* ps)
{
    assert(ps);
    ps->a = NULL;
    ps->top = 0;
    ps->capacity = 0;
}

//将借阅记录入栈
void stackPush(Stack* ps, STDataType x)
{
    assert(ps);
    //栈满了就扩容，第一次申请4个位置，以后每次扩大到原来的两倍
    if (ps->top == ps->capacity)
    {
        int newCapacity = ps->capacity == 0 ? INIT_CAPACITY : ps->capacity * 2;
        STDataType* tmp = (STDataType*)realloc(ps->a, sizeof(STDataType) * newCapacity);
        if (tmp == NULL)
        {
            perror("realloc fail");
            exit(1);
        }
        ps->a = tmp;
        ps->capacity = newCapacity;
    }

    //top指向下一个空位置，先存数据再加一
    ps->a[ps->top] = x;
    ps->top++;
}

//出栈，只需要将top减一
void stackPop(Stack* ps)
{
    assert(ps && !stackEmpty(ps));
    ps->top--;
}

//取栈顶记录
STDataType stackTop(Stack* ps)
{
    assert(ps && !stackEmpty(ps));
    return ps->a[ps->top - 1];  //最后一次借阅的记录在top - 1处
}

//判断栈是否为空
int stackEmpty(Stack* ps)
{
    assert(ps);
    return ps->top == 0;
}

//销毁栈
void stackDestroy(Stack* ps)
{
    assert(ps);
    free(ps->a);
    ps->a = NULL;
    ps->top = 0;
    ps->capacity = 0;
}
