#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pointer.h"

char* MyMemset()
{
	char* account = (char*)malloc(7 * sizeof(char));
	if (account == NULL)
	{
		printf("开辟内存失败");
		return NULL;
	}

	memset(account, 0x0, 7);
	return account;
}
