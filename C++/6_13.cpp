#include<iostream>
using namespace std;
class Date
{
public:
	bool CheckDate()
	{
		if (_month < 1 || _month > 12
			|| _day < 1 || _day > GetMonthDay(_year, _month))
		{
			return false;
		}
		else
		{
			return true;
		}
	}
static	int GetMonthDay(int year, int month)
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
	Date(int year = 1900, int month = 1, int day = 1)
	{
		_year = year;
		_month = month;
		_day = day;
	}
	
	Date(const Date& d)
	{
		_year = d._year;
		_month = d._month;
		_day = d._day;
	}
	Date& operator=(const Date& d)
	{
		_year = d._year;
		_month = d._month;
		_day = d._day;
		return *this;
	}

	~Date()
	{
		_year = -1;
		_month = -1;
		_day = -1;
	}
	Date& operator+=(int day)
	{
		_day += day;
		while (!CheckDate())
		{
			_day -= GetMonthDay(_year, _month);
			_month++;
			if (_month > 12)
			{
				_year++;
				_month = 1;
			}
		}
		return *this;
	}
	Date operator+(int day)
	{
		Date tmp = *this;
		tmp += day;
		return tmp;
	}

	Date operator-(int day)
	{
		Date tmp = *this;
		tmp -= day;
		return tmp;
	}
	Date& operator-=(int day)
	{
		
		if (day < 0)
		{
			return *this += -day;
		}
		_day -= day;
		while (_day <= 0)
		{
			--_month;

			if (_month == 0)
			{
				--_year;
				_month = 12;
			}

			_day += GetMonthDay(_year, _month);
		}
		return *this;
	}
	Date& operator++()
	{
		*this += 1;
	     return *this;
	}

	Date operator++(int)
	{
		Date tmp(*this);
		*this += 1;
		return tmp;
	}

	Date operator--(int)
	{
		Date tmp(*this);
		*this -= 1;
		return tmp;
	}
	Date& operator--()
	{
		*this -= 1;
		return *this;
	}
	bool operator>(const Date& d)
	{
		if (_year != d._year)
		{
			return _year > d._year;
		}
		else if (_month != d._month)
		{
			return _month > d._month;
		}
	    return _day > d._day;

	}
	bool operator==(const Date& d)
	{
		return _year == d._year && _month == d._month && _day == d._day;
	}

	bool operator >= (const Date& d)
	{
		return *this == d || *this > d;
	}




	bool operator < (const Date& d)
	{
		return !(*this > d);
	}




	bool operator <= (const Date& d)
	{
		return *this == d || *this < d;
	}
	bool operator != (const Date& d)
	{
		return !(*this == d);
	}
	int operator-(const Date& d)
	{
		Date max = *this;
		Date min = d;
		int flag = 1;

		if (*this < d)
		{
			max = d;
			min = *this;
			flag = -1;
		}
		int n = 0;
		while (min != max)
		{
			++min;
			++n;
		}
		return n * flag;
	}
private:
	int _year;
	int _month;
	int _day;
};
//int main() {
//	int a, b, c;
//	cin >> a >> b >> c;
//	int month = 1, day = 1, flag = 1;
//	while (month < b || day < c)
//	{
//		if (day < Date::GetMonthDay(a, month))
//		{
//			day++;
//			flag++;
//			continue;
//		}
//		month++;
//		day = 1;
//		flag++;
//	}
//	cout << flag;
//}
int main() {
	int a, b, c;
	cin >> a >> b >> c;
	int month = 1, day = 1, flag = 1;
	while (month < b || day < c)
	{
		if (day < Date::GetMonthDay(a, month))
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