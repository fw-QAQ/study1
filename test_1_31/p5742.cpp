#define _CRT_SECURE_NO_WARNINGS 1
#include <iostream>
using namespace std;
struct stu
{
    int id;
    int score1;
    int score2;
    int calci_total()
    {
        return score1 + score2;
    }
    double calcu_zonghe()
    {
        return 0.7 * score1 + 0.3 * score2;
    }
};
void jude(stu s)
{
    if (s.calci_total() > 140 && s.calcu_zonghe() >= 80)
    {
        cout << "Excellent" << endl;
    }
    else 
    {
        cout << "Not Excellent" << endl;
    }
}



int main()
{
    int n;
    cin >> n;
    stu s;
    while (n--)
    {
        cin >> s.id >> s.score1 >> s.score2;
        jude(s);
    }

    return 0;
}