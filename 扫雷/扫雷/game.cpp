#define _CRT_SECURE_NO_WARNINGS 1
#include "game.h"
int getmine(char board[ROWS][COLS], int x, int y)
{
	return (board[x - 1][y - 1] +
		board[x - 1][y] +
		board[x - 1][y + 1] +
		board[x][y + 1] +
		board[x][y - 1] +
		board[x + 1][y + 1] +
		board[x + 1][y] +
		board[x + 1][y - 1] - 8 * '0');
}

void intial_board(char board[ROWS][COLS], char show[ROWS][COLS])
{
	for (int i = 0; i < ROWS; i++)
	{
		for (int j = 0; j < COLS; j++)
		{
			board[i][j] = '0';
			show[i][j] = '*';
		}
	}
}
void DisplayBoard(char board[ROWS][COLS])
{
	printf("\n-------扫雷游戏--------\n");
	printf("0 1 2 3 4 5 6 7 8 9\n");
	for (int i = 1; i < ROWS-1 ; i++)
	{
		printf("%d ", i);
		for (int j = 1; j < COLS-1 ; j++)
		{
			printf("%c ", board[i][j]);
		}
		printf("\n");
	}
}
void setmine(char board[ROWS][COLS])
{
	int count = mine_count;
	while (count)
	{
		int x = rand() % ROW + 1;
		int y = rand() % COL + 1;
		if (board[x][y] == '0')
		{
			 board[x][y] = '1';
			 count--;
		}
		else
		{
			continue;
		}
	}
}
void findmine(char board[ROWS][COLS], char show[ROWS][COLS])
{
	int x = 0;
	int y = 0;
	int win = 0;
	while (win < ROW * COL - mine_count)
	{
		printf("请输入将要排查的点的横纵坐标：");
		scanf("%d %d", &x, &y);
		if ((x < 0 || x>9) || (y < 0 || y>9))
		{
			printf("输入错误！请重新输入\n");
		}
		else if (board[x][y] == '1')
		{
			printf("很遗憾，你踩到地雷了\n");
			DisplayBoard(board);
		}
		else if (show[x][y] == '*')
		{

			int mine = getmine(board, x, y);
			show[x][y] = mine + '0';
			DisplayBoard(show);
			win++;
		}
		else if (show[x][y] != '*')
		{
			printf("该坐标已经被排查了，请重新输入\n");
			printf("\n");
		}
	}
}
