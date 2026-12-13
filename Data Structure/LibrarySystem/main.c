#include "library.h"

//读取整数，输入结束时返回-1
int readInt(void)
{
    int value = 0;
    while (1)
    {
        int ret = scanf("%d", &value);
        if (ret == 1)
        {
            return value;
        }
        if (ret == EOF)
        {
            return -1;
        }
        //输入的不是整数，清掉这一行再重新输入
        int ch = 0;
        while ((ch = getchar()) != '\n' && ch != EOF)
        {
        }
        printf("请输入整数：");
    }
}

//录入图书，输入1种就是单本录入
void addBook(Library* pl)
{
    printf("本次录入几种图书（单本输入 1）：");
    int n = readInt();
    if (n <= 0)
    {
        printf("录入数量应大于 0。\n");
        return;
    }

    for (int i = 0; i < n; i++)
    {
        Book data = { 0 };
        printf("第 %d 种图书编号（正整数）：", i + 1);
        data.bookId = readInt();
        if (data.bookId <= 0)
        {
            printf("编号应大于 0，本次录入结束。\n");
            return;
        }
        if (binaryTreeFind(pl->root, data.bookId))
        {
            printf("编号已存在，跳过这本图书。\n");
            continue;
        }

        //读到换行符为止，这样书名和作者中间可以有空格
        printf("书名：");
        if (scanf(" %127[^\n]", data.name) != 1)
        {
            return;
        }
        printf("作者：");
        if (scanf(" %63[^\n]", data.author) != 1)
        {
            return;
        }
        printf("总数量（允许为 0）：");
        data.totalCount = readInt();
        if (data.totalCount < 0)
        {
            printf("数量不能为负，本次录入结束。\n");
            return;
        }

        //新书还没有借出，剩余数量就是总数量
        data.remainCount = data.totalCount;
        binaryTreeInsert(&pl->root, data);
        printf("录入成功。\n");
    }
}

//修改图书信息，图书ID是排序依据，不能直接修改
void modifyBook(Library* pl)
{
    printf("要修改的图书编号：");
    int bookId = readInt();
    BTNode* book = binaryTreeFind(pl->root, bookId);
    if (book == NULL)
    {
        printf("图书不存在。\n");
        return;
    }

    //先在副本上修改，数量不合理时保留原来的信息
    Book data = book->data;
    printBook(data);
    printf("新书名：");
    if (scanf(" %127[^\n]", data.name) != 1)
    {
        return;
    }
    printf("新作者：");
    if (scanf(" %63[^\n]", data.author) != 1)
    {
        return;
    }
    printf("新总数量：");
    int newCount = readInt();
    int borrowedCount = data.totalCount - data.remainCount;
    if (newCount < borrowedCount)
    {
        printf("当前借出 %d 册，总数量不能小于已借出数量。\n", borrowedCount);
        return;
    }

    //只改书名和作者不影响撤销，调整库存时才清空栈
    if (newCount != data.totalCount)
    {
        pl->st.top = 0;
        printf("库存已调整，已清空撤销栈。\n");
    }
    data.totalCount = newCount;
    //已经借出去的数量没变，用新的总数量减去已借出的数量
    data.remainCount = newCount - borrowedCount;
    book->data = data;
    printf("修改成功。\n");
}

//删除图书
void deleteBook(Library* pl)
{
    printf("要删除的图书编号：");
    int bookId = readInt();
    BTNode* book = binaryTreeFind(pl->root, bookId);
    if (book == NULL)
    {
        printf("图书不存在。\n");
        return;
    }
    //还有书没还就不能删除，否则归还时找不到对应的图书
    if (book->data.remainCount != book->data.totalCount)
    {
        printf("该图书还有未归还的借阅，不能删除。\n");
        return;
    }

    binaryTreeErase(&pl->root, bookId);
    pl->st.top = 0;
    printf("删除成功，已清空撤销栈。\n");
}

//打印菜单
void menu(void)
{
    printf("\n========== 校园图书借阅管理简易系统 ==========\n");
    printf("1. 新增图书（单本或批量）    2. 修改图书\n");
    printf("3. 删除图书                  4. 按编号查询\n");
    printf("5. 借阅登记                  6. 归还图书\n");
    printf("7. 撤销最近一次借阅          8. 显示全部图书（编号升序）\n");
    printf("9. 显示未归还记录           10. 顺序查找与二分查找对比\n");
    printf("11. 借阅 TOP3               12. 查看树高与平衡分析\n");
    printf("0. 退出\n");
    printf("请选择：");
}

int main(void)
{
    Library lib;
    libraryInit(&lib);
    printf("数据保存在内存中，退出后清空。\n");
    printf("可连续撤销借阅；归还、删书或调整库存后清空撤销栈。\n");

    while (1)
    {
        menu();
        int choice = readInt();
        if (choice == 0 || choice == -1)
        {
            break;
        }
        switch (choice)
        {
        case 1:
            addBook(&lib);
            break;
        case 2:
            modifyBook(&lib);
            break;
        case 3:
            deleteBook(&lib);
            break;
        case 4:
        {
            printf("图书编号：");
            int bookId = readInt();
            BTNode* book = binaryTreeFind(lib.root, bookId);
            if (book)
            {
                printBook(book->data);
            }
            else
            {
                printf("图书不存在。\n");
            }
            break;
        }
        case 5:
        case 6:
        {
            //借书和还书都要输入学号和图书ID，学号用字符串保存，保留开头的0
            char studentId[STUDENT_ID_LEN + 1];
            printf("学号：");
            if (scanf("%9s", studentId) != 1)
            {
                break;
            }
            //学号超过9位时清掉多余的内容，防止把剩下的数字当成图书ID
            int ch = getchar();
            if (ch != ' ' && ch != '\t' && ch != '\n' && ch != EOF)
            {
                while ((ch = getchar()) != '\n' && ch != EOF)
                {
                }
                printf("学号最多%d位。\n", STUDENT_ID_LEN);
                break;
            }
            printf("图书编号：");
            int bookId = readInt();
            if (choice == 5)
            {
                borrowBook(&lib, studentId, bookId);
            }
            else
            {
                returnBook(&lib, studentId, bookId);
            }
            break;
        }
        case 7:
            undoBorrow(&lib);
            break;
        case 8:
            if (lib.root == NULL)
            {
                printf("暂无图书。\n");
            }
            else
            {
                printf("编号 | 书名 | 作者 | 总量 | 剩余 | 累计借阅\n");
                binaryTreeInOrder(lib.root);
            }
            break;
        case 9:
            ltPrint(lib.phead);
            break;
        case 10:
        {
            printf("用于对比的图书编号：");
            int bookId = readInt();
            compareSearch(lib.root, bookId);
            break;
        }
        case 11:
            showTop3(lib.root);
            break;
        case 12:
            //比较图书种类数和树高，观察不同插入顺序对树形的影响
            printf("当前图书种类：%d，树高：%d（空树为 0，单节点为 1）。\n",
                binaryTreeSize(lib.root), binaryTreeHeight(lib.root));
            printf("BST 查询耗时与树高有关，树较平衡时高度通常为 O(log n)。\n");
            printf("若按递增编号插入，节点只向右连接，树高可达到 n，查询退化为 O(n)。\n");
            printf("可将有序数据按中点递归建树，或使用 AVL、红黑树在更新时维护平衡。\n");
            printf("打乱插入顺序可以降低退化概率，但不能保证树始终平衡。\n");
            break;
        default:
            printf("请选择菜单中的功能。\n");
            break;
        }
    }

    //退出系统前释放动态申请的空间
    libraryDestroy(&lib);
    printf("系统已退出。\n");
    return 0;
}
