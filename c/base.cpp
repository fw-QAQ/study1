#include<iostream>
#include<cstring>
#include<cassert>
#include <cstdio>

using namespace std;

char* my_strstr(const char* str1, const char* str2)
{
    char* cp = (char*)str1;
    char* s1, * s2;
    if (*str2 == 0)
    {
        return((char*)str1);
    }
    while (*cp == 0)
    {
        s1 = cp;
        s2 = (char*)str2;
        while (*s1 && *s2 && (*s1 - *s2) == 0)
        {
            s1++, s2++;
        }
        if (*s2 == 0)
        {
            return(cp);
        }
        cp++;
    }
    return(NULL);
}
char* my_strncpy(char* dest, const char* src, size_t num)
{
    char* ret = dest;
    assert(dest != NULL);
    assert(src != NULL);
    int flag = 0;
    while ((*dest++ = *src++))
    {
        flag++;
        if (flag == num)
        {
            return ret;
        }
    }
    if (flag < num)
    {
        while (true)
        {
            *dest++ = 0;
            flag++;
            if (flag == num)
            {
                return ret;
            }
        }
    }
    return ret;
}
char* my_strncat(char* dest, const char* src, size_t num)
{
    char* ret = dest;
    assert(dest != NULL);
    assert(src != NULL);
    while (*dest)
    {
        dest++;
    }
    int flag = 0;
    while ((*dest++ = *src++))
    {
        flag++;
        if (flag == num)
        {
            return ret;
        }
    }
    if (flag < num)
    {
        while (true)
        {
            *dest++ = '\0';
            flag++;
            if (flag == num)
            {
                return ret;
            }
        }
    }
    return ret;
}
void* memcpy(void* dst, const void* src, size_t count)
{
    void* ret = dst;
    assert(dst);
    assert(src);
    while (count--) {
        *(char*)dst = *(char*)src;
        dst = (char*)dst + 1;
        src = (char*)src + 1;
    }
    return ret;
}
void* my_memmove(void* dst, const void* src, size_t count)
{
    void* ret = dst;
    if (dst <= src || (char*)dst >= ((char*)src + count)) 
    {
        while (count--) {
            *(char*)dst = *(char*)src;
            dst = (char*)dst + 1;
            src = (char*)src + 1;
        }
    }
    else 
    {
        dst = (char*)dst + count - 1;
        src = (char*)src + count - 1;
        while (count--) {
            *(char*)dst = *(char*)src;
            dst = (char*)dst - 1;
            src = (char*)src - 1;
        }
    }
    return ret;
}

//int main()
//{
//	char x[] = "abc";
//	char a[] = "abc";
//    my_strncpy(x, a, 1);
//    for (auto i : x)
//    {
//        cout << i << " ";
//    }
//	
//	
//	return 0;
//}
//int main()
//{
//    char a[1000] = { 0 };
//    int i = 0;
//    for (i = 0; i < 1000; i++)
//    {
//        a[i] = -1 - i;
//    }
//    printf("%d", strlen(a));
//    return 0;
//}
int check()
{
    int i = 1;
    return (*(char*)&i);
}
int main()
{
    int ret = check();
    if (ret == 1)
    {
        printf("little endian\n");
    }
    else
    {
        printf("big endian\n");
    }
    return 0;
}