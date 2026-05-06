#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include "location.h"
#include "AccPwd.h"

int process(int x, int y,char*ps)
{
	char AccPwd[7] = { 0 };
	int i;
	char ch1;

	location(x, y);
	for (i = 0; i < 7; i++)
	{

		ch1 = _getch();

		if (ch1 == '\x1b')                                      //Esc
		{
			ps[0] = '\0';
			return 0;
		}

		if (ch1 == '\r')                                          //确认账号
		{
			break;
		}
		if (i == 6)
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

		AccPwd[i] = ch1;
	
	}
	AccPwd[i] = '\0';
	memcpy(ps, AccPwd, 7);
	return 1;

}