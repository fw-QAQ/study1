//#include"AccPwd.h"
//#include<cassert>
//int main()
//{
//	SetConsoleOutputCP(65001);
//	int i = 0;
//	int j = 0;
//	char ch = '\0';
//	char ch1 = '\0';
//	char ch2 = '\0';
//	
//	char* account_1 = MyMemset();
//	char* password_1 = MyMemset();
//	char* account_2 = MyMemset();
//	char* password_2 = MyMemset();
//	assert(account_1 && password_1&& account_2&& password_2)
//	Main_UI();
//	location(7, 3);                                                 //主界面
//
//	while (1)                                                       //选择注册，登录
//	{	
//		ch = _getch();
//		if (ch == '\x1b')                                      //Esc
//		{
//			system("cls");
//			Main_UI();
//			location(7, 3);                                                 //主界面
//			continue;
//		}
//		
//		if (ch == '1')
//		{
//			system("cls");
//			register_UI();
//
//			process(18,4, account_1);
//			
//			process(18,5, password_1);
//			
//			location(5,6);
//			printf("恭喜您完成注册，请按Esc跳转至主界面");
//			continue;
//		}
//
//		if (ch == '2')
//		{
//			system("cls");
//			login_UI();
//
//			process(18,4,account_2);
//			
//			process(18,5, password_2);
//			
//			continue;
//		}
//		else
//		{
//			continue;
//		}
//	}
//
//	return 0;
//}
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <Windows.h>
#include <conio.h>

#include "AccPwd.h"
#include "pointer.h"
#include "location.h"
#include "ui.h"

int main()
{
	SetConsoleOutputCP(65001);

	char ch = '\0';
	int registered = 0;

	char* account_1 = MyMemset();
	char* password_1 = MyMemset();
	char* account_2 = MyMemset();
	char* password_2 = MyMemset();

	if (account_1 == NULL || password_1 == NULL || account_2 == NULL || password_2 == NULL)
	{
		printf("内存开辟失败！\n");
		return 1;
	}

	Main_UI();
	location(7, 3);

	while (1)
	{
		ch = _getch();

		if (ch == '\x1b')       
		{
			break;
		}

		if (ch == '1')
		{
			system("cls");
			register_UI();

			if (!process(18, 4, account_1))
			{
				system("cls");
				Main_UI();
				location(7, 3);
				continue;
			}

			if (!process(18, 5, password_1))
			{
				system("cls");
				Main_UI();
				location(7, 3);
				continue;
			}

			registered = 1;

			location(5, 6);
			printf("恭喜您完成注册，请按任意键返回主界面");
			_getch();

			system("cls");
			Main_UI();
			location(7, 3);
			continue;
		}

		if (ch == '2')
		{
			system("cls");
			login_UI();

			if (!process(18, 4, account_2))
			{
				system("cls");
				Main_UI();
				location(7, 3);
				continue;
			}

			if (!process(18, 5, password_2))
			{
				system("cls");
				Main_UI();
				location(7, 3);
				continue;
			}

			location(5, 6);

			if (registered == 0)
			{
				printf("您还没有注册，请先注册。");
			}
			else if (strcmp(account_1, account_2) == 0 && strcmp(password_1, password_2) == 0)
			{
				printf("登录成功！");
			}
			else
			{
				printf("账号或密码错误，登录失败！");
			}

			_getch();

			system("cls");
			Main_UI();
			location(7, 3);
			continue;
		}
	}

	free(account_1);
	free(password_1);
	free(account_2);
	free(password_2);

	return 0;
}