#define _CRT_SECURE_NO_WARNINGS 1
#include "game.h"
using namespace std;

void game() {
	choose_Difficulty();
	char board[ROWS][COLS] = { 0 };
	char show[ROWS][COLS] = { 0 };
	intial_board(board, show);//初始化棋盘，分别打印0和*
	DisplayBoard(show);//显示棋盘
	setmine(board);//布置雷
	findmine(board,show);
}

void menu()//菜单函数
{
	int a = 0;
	srand((unsigned int)time(NULL));
	cout << endl;
	printf("***** 扫   雷  游   戏*****\n");
	printf("===========================\n");
	printf("***************************\n");
	printf("******按 1 进入游戏  ******\n");
	printf("******按 0 退出游戏  ******\n");
	printf("***************************\n");
	printf("===========================\n");
	printf("***************************\n");
		
}

void test()
{
	int a = 0;
	do
	{
		
		menu();
		printf("请输入你的选择：");
		scanf("%d", &a);
		if (a == 1)//游戏选择
		{
			printf("游戏开始！\n");
		}
		else if (a == 0)
		{
			printf("退出游戏！\n");
			break;
		}
		else
		{
			printf("选择错误，请重新选择！\n");
			continue;
		}
		game();
	} while (a);

}
int main()
{
	test();
	return 0;
}
