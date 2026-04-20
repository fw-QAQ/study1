#include <stdio.h>
#include<Windows.h>

void location(int x,int y)
{
	COORD pos = { x,y};                                         
	HANDLE win = GetStdHandle(STD_OUTPUT_HANDLE);                  //移动光标
	SetConsoleCursorPosition(win, pos);
}