#include <cassert>
#include <iostream>

class Date
{
    friend std::ostream& operator<<(std::ostream& out, const Date& d);
    friend std::istream& operator>>(std::istream& in, Date& d);

public:
    Date(int year = 1900, int month = 1, int day = 1)
        : _year(year), _month(month), _day(day)
    {
        if (!CheckDate())
        {
            std::cerr << "Invalid date, reset to 1900-1-1\n";
            _year = 1900;
            _month = 1;
            _day = 1;
        }
    }

    void Print() const
    {
        std::cout << _year << "-" << _month << "-" << _day << '\n';
    }

    bool operator<(const Date& d) const
    {
        if (_year != d._year)
        {
            return _year < d._year;
        }
        if (_month != d._month)
        {
            return _month < d._month;
        }
        return _day < d._day;
    }

    bool operator==(const Date& d) const
    {
        return _year == d._year
            && _month == d._month
            && _day == d._day;
    }

    bool operator<=(const Date& d) const
    {
        return *this < d || *this == d;
    }

    bool operator>(const Date& d) const
    {
        return !(*this <= d);
    }

    bool operator>=(const Date& d) const
    {
        return !(*this < d);
    }

    bool operator!=(const Date& d) const
    {
        return !(*this == d);
    }

    Date& operator+=(int day)
    {
        if (day < 0)
        {
            return *this -= -day;
        }

        _day += day;
        while (_day > GetMonthDay(_year, _month))
        {
            _day -= GetMonthDay(_year, _month);
            ++_month;
            if (_month == 13)
            {
                ++_year;
                _month = 1;
            }
        }
        return *this;
    }

    Date operator+(int day) const
    {
        Date tmp(*this);
        tmp += day;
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

    Date operator-(int day) const
    {
        Date tmp(*this);
        tmp -= day;
        return tmp;
    }

    int operator-(const Date& d) const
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

        int days = 0;
        while (min != max)
        {
            ++min;
            ++days;
        }
        return days * flag;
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

    Date& operator--()
    {
        *this -= 1;
        return *this;
    }

    Date operator--(int)
    {
        Date tmp(*this);
        *this -= 1;
        return tmp;
    }

    Date* operator&()
    {
        return this;
    }

    const Date* operator&() const
    {
        return this;
    }

private:
    static bool IsLeapYear(int year)
    {
        return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    }

    static int GetMonthDay(int year, int month)
    {
        assert(month >= 1 && month <= 12);
        static const int monthDays[13] = {
            0, 31, 28, 31, 30, 31, 30,
            31, 31, 30, 31, 30, 31
        };

        if (month == 2 && IsLeapYear(year))
        {
            return 29;
        }
        return monthDays[month];
    }

    bool CheckDate() const
    {
        return _month >= 1 && _month <= 12
            && _day >= 1 && _day <= GetMonthDay(_year, _month);
    }

private:
    int _year;
    int _month;
    int _day;
};

std::ostream& operator<<(std::ostream& out, const Date& d)
{
    out << d._year << "年" << d._month << "月" << d._day << "日";
    return out;
}

std::istream& operator>>(std::istream& in, Date& d)
{
    in >> d._year >> d._month >> d._day;
    if (!d.CheckDate())
    {
        std::cerr << "Invalid date, reset to 1900-1-1\n";
        d = Date();
    }
    return in;
}

int main()
{
    Date d1(2024, 4, 14);
    Date d2(2024, 4, 25);

    std::cout << "d1 = " << d1 << '\n';
    std::cout << "d2 = " << d2 << '\n';

    std::cout << "d1 < d2: " << (d1 < d2) << '\n';
    std::cout << "d2 - d1 = " << (d2 - d1) << " days\n";

    std::cout << "d1 + 100 = " << (d1 + 100) << '\n';
    std::cout << "d2 - 10 = " << (d2 - 10) << '\n';

    std::cout << "++d1 = " << ++d1 << '\n';
    std::cout << "d1++ = " << d1++ << '\n';
    std::cout << "after d1++: " << d1 << '\n';

    return 0;
}
