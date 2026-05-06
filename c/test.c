#include"AccPwd.h"

void main()
{
	SetConsoleOutputCP(65001);
	int i = 0;
	int j = 0;
	char ch = '\0';
	char ch1 = '\0';
	char ch2 = '\0';
	
	char* account_1 = MyMemset();
	char* password_1 = MyMemset();
	char* account_2 = MyMemset();
	char* password_2 = MyMemset();

	Main_UI();
	location(7, 3);                                                 //主界面

	while (1)                                                       //选择注册，登录
	{	
		ch = _getch();
		if (ch == '\x1b')                                      //Esc
		{
			system("cls");
			Main_UI();
			location(7, 3);                                                 //主界面
			continue;
		}
		
		if (ch == '1')
		{
			system("cls");
			register_UI();

			process(18,4, account_1[i]);
			
			process(18,5, password_1[i]);
			
			location(5,6);
			printf("恭喜您完成注册，请按Esc跳转至主界面");
			continue;
		}

		if (ch == '2')
		{
			system("cls");
			login_UI();

			process(18,4,account_2);
			
			process(18,5, password_2);
			
			continue;
		}
		else
		{
			continue;
		}
	}

	while (1);
}