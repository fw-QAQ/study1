#define _CRT_SECURE_NO_WARNINGS 1
#include "game.h"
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
	printf("\n-------É¨À×ÓÎÏ·--------\n");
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
void setmine()
{
	for (int i = 1;i <= 10;i++);


}