#define _CRT_SECURE_NO_WARNINGS 
#include <stdio.h>
#include <stdlib.h>
#include <Windows.h>
#include <conio.h>
#include <string.h>

#include "UI.h"
#include "location.h"
#include "ACC_PWD.h"

#define getch _getch

void main()
{
	SetConsoleOutputCP(65001);
	SetConsoleCP(65001);

	int i = 0;
	int j = 0;
	char ch = '\0';
	char ch1 = '\0';
	char ch2 = '\0';

	int mode = 0;                                      // 1 表示注册，2 表示登录

	char account[MAX_LEN + 1] = { '\0' };
	char password[MAX_LEN + 1] = { '\0' };

	struct USER_data user = { "", "", 0 };             // 使用 ACC_PWD.h 里的结构体

	while (1)
	{
		i = 0;
		j = 0;
		mode = 0;
		ch = '\0';
		ch1 = '\0';
		ch2 = '\0';

		memset(account, 0, sizeof(account));
		memset(password, 0, sizeof(password));

		system("cls");
		MAIN_UI();
		location(7, 3);                                // 主界面


		while (1)                                      // 选择注册，登录
		{
			ch = getch();

			if (ch == '1')
			{
				mode = 1;                               // 注册模式
				system("cls");
				register_UI();
				break;
			}

			if (ch == '2')
			{
				mode = 2;                               // 登录模式
				system("cls");
				login_UI();
				break;
			}

			if (ch == 27)                               // Esc 退出程序
			{
				system("cls");
				printf("程序已退出。\n");
				return;
			}
			else
			{
				continue;
			}
		}

		location(18, 4);

		for (i = 0; i < MAX_LEN + 1; i++)
		{
			ch1 = getch();

			if (ch1 == '\r')                           // 确认账号
			{
				break;
			}

			if (i == MAX_LEN)
			{
				if (ch1 == '\b')
				{
					putchar('\b');
					putchar(' ');
					putchar('\b');
					i -= 2;
					continue;
				}

				i--;
				continue;
			}

			else if (ch1 == '\b')
			{
				if (i == 0)
				{
					i--;
					continue;
				}

				putchar('\b');
				putchar(' ');
				putchar('\b');
				i -= 2;
				continue;
			}

			putchar(ch1);
			account[i] = ch1;
		}

		account[i] = '\0';                             // 字符串结尾

		location(18, 5);

		for (j = 0; j < MAX_LEN + 1; j++)
		{
			ch2 = getch();

			if (ch2 == '\r')                           // 确认密码
			{
				break;
			}

			if (j == MAX_LEN)
			{
				if (ch2 == '\b')
				{
					putchar('\b');
					putchar(' ');
					putchar('\b');
					j -= 2;
					continue;
				}

				j--;
				continue;
			}

			if (ch2 == '\b')
			{
				if (j == 0)
				{
					j--;
					continue;
				}

				putchar('\b');
				putchar(' ');
				putchar('\b');
				j -= 2;
				continue;
			}

			putchar(ch2);                              // 如果想隐藏密码，可以改成 putchar('*');
			password[j] = ch2;
		}

		password[j] = '\0';                            // 字符串结尾


		location(0, 12);

		if (strlen(account) == 0 || strlen(password) == 0)
		{
			printf("账号或密码不能为空，请重新输入。");
			getch();
			continue;
		}


		if (mode == 1)                                 // 注册
		{
			strcpy_s(user.account, sizeof(user.account), account);
			strcpy_s(user.password, sizeof(user.password), password);

			user.registered = 1;

			printf("注册成功！按任意键返回主界面。");
			getch();
			continue;
		}


		if (mode == 2)                                 // 登录
		{
			if (user.registered == 0)
			{
				printf("当前还没有注册账号，请先注册。");
				getch();
				continue;
			}

			if (strcmp(account, user.account) == 0 && strcmp(password, user.password) == 0)
			{
				printf("登录成功！欢迎进入 MALIMALI。");
			}
			else
			{
				printf("账号或密码错误，登录失败。");
			}

			getch();
			continue;
		}
	}
}