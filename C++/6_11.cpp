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
	}
	~Date();





	Date& operator+=(int day);





	Date operator+(int day);



	

	Date operator-(int day);





	Date& operator-=(int day);





	Date& operator++();





	Date operator++(int);





	Date operator--(int);





	Date& operator--();





	bool operator>(const Date& d);





	bool operator==(const Date& d);




	bool operator >= (const Date& d);





	bool operator < (const Date& d);




	bool operator <= (const Date& d);




	bool operator != (const Date& d);





	int operator-(const Date& d);

private:

	int _year;

	int _month;

	int _day;

};
