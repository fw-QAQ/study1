//#include <iostream>
//#include<string>
//using namespace std;
//int GetMonthDay(int year, int month)
//{
//    if (month == 2)
//    {
//        if ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0))
//        {
//            return 29;
//        }
//        else
//        {
//            return 28;
//        }
//    }
//    else if (
//        month == 1 ||
//        month == 3 ||
//        month == 5 ||
//        month == 7 ||
//        month == 8 ||
//        month == 10 ||
//        month == 12
//        )
//    {
//        return 31;
//    }
//    else
//    {
//        return 30;
//    }
//}
//bool CheckMonthDay(int year, int month, int day)
//{
//    if (day <= 0)
//    {
//        return false;
//    }
//    if (day > GetMonthDay(year, month))
//    {
//        return false;
//    }
//    return true;
//}
//string change_to_string(int year, int month, int day)
//{
//    string s;
//    s += to_string(year);
//    s += "-";
//    if (month >= 10)
//    {
//        s += to_string(month);
//    }
//    else {
//        s += "0";
//        s += to_string(month);
//    }
//    s += "-";
//    if (day >= 10)
//    {
//        s += to_string(day);
//    }
//    else {
//        s += "0";
//        s += to_string(day);
//    }
//    return s;
//}
//int main() {
//    int n;
//    cin >> n;
//    while (n--) {
//        int year, month, day, a;
//        cin >> year >> month >> day >> a;
//        day += a;
//        while (!CheckMonthDay(year, month, day))
//        {
//            int falg = GetMonthDay(year, month);
//            if (month < 12)
//            {
//                month++;
//            }
//            else {
//                year++;
//                month = 1;
//            }
//            day -= falg;
//        }
//        string s = change_to_string(year, month, day);
//        cout << s << endl;
//    }
//    return 0;
//}
#include <iostream>
#include<string>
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
bool CheckMonthDay(int year, int month, int day)
{
    if (day <= 0)
    {
        return false;
    }
    if (day > GetMonthDay(year, month))
    {
        return false;
    }
    return true;
}
string change_to_string(int year, int month, int day)
{
    string s;
    s += to_string(year);
    s += "-";
    if (month >= 10)
    {
        s += to_string(month);
    }
    else {
        s += "0";
        s += to_string(month);
    }
    s += "-";
    if (day >= 10)
    {
        s += to_string(day);
    }
    else {
        s += "0";
        s += to_string(day);
    }
    return s;
}
int main() {
    int year, a;
    while (cin >> year >> a)
    {
        int month = 1;
        int day = 0;
        day += a;
        while (!CheckMonthDay(year, month, day))
        {
            int flag = GetMonthDay(year, month);
            if (month < 12)
            {
                month++;
            }
            else {
                year++;
                month = 1;
            }
            day -= flag;
        }
        string s = change_to_string(year, month, day);
        cout << s << endl;
    }
    return 0;
}