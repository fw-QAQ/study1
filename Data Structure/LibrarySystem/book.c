#include "library.h"

//创建一个图书节点
BTNode* createNode(BTDataType x)
{
    BTNode* newNode = (BTNode*)malloc(sizeof(BTNode));
    if (newNode == NULL)
    {
        perror("malloc fail");
        exit(1);
    }
    newNode->data = x;
    newNode->left = NULL;
    newNode->right = NULL;
    return newNode;
}

//插入图书，传二级指针方便在空树上直接修改根节点
bool binaryTreeInsert(BTNode** root, BTDataType x)
{
    assert(root);
    if (*root == NULL)
    {
        *root = createNode(x);
        return true;
    }

    //图书ID小的往左插，大的往右插，相同的不能重复插入
    if (x.bookId < (*root)->data.bookId)
    {
        return binaryTreeInsert(&(*root)->left, x);
    }
    else if (x.bookId > (*root)->data.bookId)
    {
        return binaryTreeInsert(&(*root)->right, x);
    }
    return false;
}

//按图书ID查找，每次只需要往一边走
BTNode* binaryTreeFind(BTNode* root, int bookId)
{
    while (root)
    {
        if (bookId < root->data.bookId)
        {
            root = root->left;
        }
        else if (bookId > root->data.bookId)
        {
            root = root->right;
        }
        else
        {
            return root;
        }
    }
    return NULL;
}

//根据图书ID删除节点
bool binaryTreeErase(BTNode** root, int bookId)
{
    assert(root);
    if (*root == NULL)
    {
        return false;
    }
    if (bookId < (*root)->data.bookId)
    {
        return binaryTreeErase(&(*root)->left, bookId);
    }
    else if (bookId > (*root)->data.bookId)
    {
        return binaryTreeErase(&(*root)->right, bookId);
    }

    //找到要删除的节点，直接修改父节点中指向它的指针
    BTNode* del = *root;
    if (del->left == NULL)
    {
        //没有左孩子就让右孩子顶上，叶子节点的右孩子也是NULL
        *root = del->right;
        free(del);
    }
    else if (del->right == NULL)
    {
        *root = del->left;
        free(del);
    }
    else
    {
        //左右孩子都存在，找右子树中图书ID最小的节点
        BTNode* min = del->right;
        while (min->left)
        {
            min = min->left;
        }
        //把书名、库存和借阅次数一起复制过来，再删除原来的节点
        del->data = min->data;
        binaryTreeErase(&del->right, min->data.bookId);
    }
    return true;
}

//打印图书信息
void printBook(Book data)
{
    printf("%d | %s | %s | 总量:%d | 剩余:%d | 累计借阅:%d\n",
        data.bookId, data.name, data.author,
        data.totalCount, data.remainCount, data.borrowCount);
}

//中序遍历，按左子树、根节点、右子树的顺序打印
void binaryTreeInOrder(BTNode* root)
{
    if (root == NULL)
    {
        return;
    }
    binaryTreeInOrder(root->left);
    printBook(root->data);
    binaryTreeInOrder(root->right);
}

//后序销毁二叉排序树
void binaryTreeDestroy(BTNode** root)
{
    assert(root);
    if (*root == NULL)
    {
        return;
    }
    //先释放左右子树，再释放根节点
    binaryTreeDestroy(&(*root)->left);
    binaryTreeDestroy(&(*root)->right);
    free(*root);
    *root = NULL;
}

//每个节点代表一种图书，统计节点个数就能得到图书种类数
int binaryTreeSize(BTNode* root)
{
    if (root == NULL)
    {
        return 0;
    }
    return binaryTreeSize(root->left) + binaryTreeSize(root->right) + 1;
}

//计算树的高度，空树的高度为0
int binaryTreeHeight(BTNode* root)
{
    if (root == NULL)
    {
        return 0;
    }
    //取左右子树中较高的一棵，再加上根节点这一层
    int leftHeight = binaryTreeHeight(root->left);
    int rightHeight = binaryTreeHeight(root->right);
    return (leftHeight > rightHeight ? leftHeight : rightHeight) + 1;
}

//通过中序遍历得到按图书ID升序排列的数组
void binaryTreeToArray(BTNode* root, Book* a, int* pi)
{
    if (root == NULL)
    {
        return;
    }
    binaryTreeToArray(root->left, a, pi);
    //递归时共用一个下标，每存一本书就往后移动一位
    a[(*pi)++] = root->data;
    binaryTreeToArray(root->right, a, pi);
}

//顺序查找，每查看一本书就计数一次
int seqSearch(Book* a, int n, int bookId, int* count)
{
    *count = 0;
    for (int i = 0; i < n; i++)
    {
        (*count)++;
        if (a[i].bookId == bookId)
        {
            return i;
        }
    }
    return -1;
}

//二分查找，每次排除不可能找到该图书的一半区间
int binarySearch(Book* a, int n, int bookId, int* count)
{
    int left = 0;
    int right = n - 1;
    *count = 0;
    while (left <= right)
    {
        int mid = left + (right - left) / 2;
        //每查看一次中间位置的图书ID，查找次数加一
        (*count)++;
        if (a[mid].bookId < bookId)
        {
            left = mid + 1;
        }
        else if (a[mid].bookId > bookId)
        {
            right = mid - 1;
        }
        else
        {
            return mid;
        }
    }
    return -1;
}

//统计顺序查找和二分查找的次数
void compareSearch(BTNode* root, int bookId)
{
    int n = binaryTreeSize(root);
    if (n == 0)
    {
        printf("暂无图书，无法进行查找对比。\n");
        return;
    }

    Book* a = (Book*)malloc(sizeof(Book) * n);
    if (a == NULL)
    {
        perror("malloc fail");
        exit(1);
    }
    int i = 0;
    binaryTreeToArray(root, a, &i);

    //两种方法查找同一个图书ID，生成数组的过程不计入查找次数
    int seqCount = 0;
    int binaryCount = 0;
    int seqPos = seqSearch(a, n, bookId, &seqCount);
    int binaryPos = binarySearch(a, n, bookId, &binaryCount);
    printf("顺序查找：%s，检查元素 %d 次。\n", seqPos == -1 ? "未找到" : "找到", seqCount);
    printf("二分查找：%s，检查元素 %d 次。\n", binaryPos == -1 ? "未找到" : "找到", binaryCount);
    printf("两者使用同一份中序遍历生成的有序数组；数组生成不计入查询次数。\n");
    free(a);
}

//交换两本书的全部信息
void swap(Book* px, Book* py)
{
    Book tmp = *px;
    *px = *py;
    *py = tmp;
}

//向上调整，孩子的借阅次数比父节点少就交换
void adjustUp(Book* a, int child)
{
    int parent = (child - 1) / 2;
    while (child > 0)
    {
        if (a[parent].borrowCount > a[child].borrowCount)
        {
            swap(&a[parent], &a[child]);
        }
        else
        {
            break;
        }
        child = parent;
        parent = (child - 1) / 2;
    }
}

//向下调整小根堆
void adjustDown(Book* a, int n, int parent)
{
    int child = parent * 2 + 1;
    while (child < n)
    {
        //如果右孩子存在，选出借阅次数较少的那个孩子
        if (child + 1 < n && a[child + 1].borrowCount < a[child].borrowCount)
        {
            child++;
        }
        if (a[child].borrowCount < a[parent].borrowCount)
        {
            swap(&a[child], &a[parent]);
        }
        else
        {
            break;
        }
        parent = child;
        child = parent * 2 + 1;
    }
}

//堆排序，按借阅次数从大到小排列
void heapSort(Book* a, int n)
{
    //依次向上调整，建立小根堆
    for (int i = 1; i < n; i++)
    {
        adjustUp(a, i);
    }
    int end = n - 1;
    while (end > 0)
    {
        //每次把借阅次数最少的书放到末尾，然后调整剩下的堆
        swap(&a[0], &a[end]);
        adjustDown(a, end, 0);
        end--;
    }
}

//统计借阅次数最多的三种图书
void showTop3(BTNode* root)
{
    int n = binaryTreeSize(root);
    if (n == 0)
    {
        printf("暂无图书，无法统计 TOP3。\n");
        return;
    }

    Book* a = (Book*)malloc(sizeof(Book) * n);
    if (a == NULL)
    {
        perror("malloc fail");
        exit(1);
    }
    int i = 0;
    binaryTreeToArray(root, a, &i);
    //只对临时数组排序，树里的图书仍然按图书ID存放
    heapSort(a, n);

    printf("借阅 TOP3（相同次数不区分先后）：\n");
    if (a[0].borrowCount == 0)
    {
        printf("暂无有效借阅次数。\n");
    }
    //只统计借过的书，不足三种就按实际种数打印
    for (i = 0; i < n && i < 3 && a[i].borrowCount > 0; i++)
    {
        printf("第 %d 名：", i + 1);
        printBook(a[i]);
    }
    free(a);
}
