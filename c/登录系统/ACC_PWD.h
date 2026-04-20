//#include<stdio.h>
//
//struct USER_data
//{
//    char account[7];
//    char password[7];
//    int registered;
//};
#define ACC_PWD_H
#define MAX_LEN 6
struct USER_data
{
    char account[MAX_LEN + 1];
    char password[MAX_LEN + 1];
    int registered;
};
