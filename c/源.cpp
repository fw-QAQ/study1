#include <stdio.h>
#include <stdlib.h>

int main()
{
    FILE* pFile;
    FILE* copy_File;
    pFile = fopen("data.txt", "w");
    if (pFile != NULL)
    {
        fputs("fopen example", pFile);
        fclose(pFile);
    }
    else
    {
        printf("data.txt 打开失败\n");
        return 1;
    }
    pFile = fopen("data.txt", "r");
    copy_File = fopen("data_copy.txt", "w");
    if (pFile == NULL || copy_File == NULL)
    {
        printf("文件打开失败\n");
        if (pFile != NULL)
        {
            fclose(pFile);
        }
        if (copy_File != NULL)
        {
            fclose(copy_File);
        }
        return 1;
    }
    char a[20] = { 0 };
    while (fgets(a, 20, pFile) != NULL)
    {
        fputs(a, copy_File);
    }
    fclose(pFile);
    fclose(copy_File);
    pFile = NULL;
    copy_File = NULL;
    return 0;
}

//int main()
//{
//    int (*a)[5] = (int (*)[5])malloc(3 * sizeof(int[5]));
//    if (a == NULL)
//    {
//        printf("error\n");
//        return 1;
//    }
//
//    for (int i = 0; i < 3; i++)
//    {
//        for (int j = 0; j < 5; j++)
//        {
//            a[i][j] = i * 10 + j;
//        }
//    }
//
//    for (int i = 0; i < 3; i++)
//    {
//        for (int j = 0; j < 5; j++)
//        {
//            printf("%d ", a[i][j]);
//        }
//        printf("\n");
//    }
//
//    free(a);
//    a = NULL;
//
//    return 0;
//}
//int main()
//{
//    int* p = (int*)calloc(10, sizeof(int));
//    if (NULL != p)
//    {
//        int i = 0;
//        for (i = 0; i < 10; i++)
//        {
//            printf("%d ", *(p + i));
//        }
//    }
//    free(p);
//    p = NULL;
//    return 0;
//}
//#include <iostream>
//#include<cstdio>
//#include<vector>
//using namespace std;
//union un
//
//{
//
//	char c[5];
//
//	int i;
//
//};
//vector<int> nums;
//int main()
//
//{
//
//	enum ENUM_A
//	{
//		X1,
//		Y1,
//		Z1 = 255,
//		A1,
//		B1,
//	};
//	enum ENUM_A enumA = Y1;
//	enum ENUM_A enumB = B1;
//	printf("%d %d\n", enumA, enumB);
//	return 0;
//
//}
/*int main()
{
    nums.push_back(1);
    typedef struct st_type
    {
        int i;
        int a[0];
    }type_a;
    type_a* p = (type_a*)malloc((2 * nums.size()) + sizeof(type_a));
    for (int i = 0; i < nums.size(); i++)
    {
        p->a[i] = nums[i];
    }
    for (int i = nums.size(), j = 0; j < nums.size(); j++, i++)
    {
        p->a[i] = nums[j];
    }
    
    return (**//*).a;
}*/