#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include<Windows.h>
#include "location.h"

void location(int x, int y)
{
	COORD pos = { x, y };
	HANDLE win = GetStdHandle(STD_OUTPUT_HANDLE);
	SetConsoleCursorPosition(win, pos);
}