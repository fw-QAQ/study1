#include <iostream>
using namespace std;
int GetMonthDay(int year, int month)
{
	if (month == 2)
	{
		if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))
		{
			return 29;
		}
		else
		{
			return 28;
		}
	}
	else if (
		month == 1 ||
		month == 3 ||
		month == 5 ||
		month == 7 ||
		month == 8 ||
		month == 10 ||
		month == 12
		)
	{
		return 31;
	}
	else
	{
		return 30;
	}
}
int main() {
	int a, b, c;
	cin >> a >> b >> c;
	int month = 1, day = 1, flag = 1;
	while (month < b || day < c)
	{
		if (day < GetMonthDay(a, month))
		{
			day++;
			flag++;
			continue;
		}
		month++;
		day = 1;
		flag++;
	}
	cout << flag;
}
// 64 位输出请用 printf("%lld")