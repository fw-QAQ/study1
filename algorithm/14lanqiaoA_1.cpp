#include <iostream>
#include<string>
using namespace std;
typedef long long LL;
int calc(LL n)
{
	return (n + 1) / 2 + n / 4;
}
int main()
{
	LL l, r;
	cin >> l >> r;
	cout << calc(r) - calc(l - 1) << endl;

	return 0;
}
//int cnt = 0;
//void dfs(int pos, int score)
//{
//	if (score == 100)
//	{
//		return;
//	}
//	if (pos == 30)
//	{
//		if (score == 70)
//		{
//			cnt++;
//		}
//		return;
//	}
//	if (score + (30 - pos) * 10 < 70)
//	{
//		return;
//	}
//	dfs(pos + 1, 0);
//	dfs(pos + 1, score + 10);
//	if (score == 70)
//	{
//		cnt++;
//	}
//
//}
//int main()
//{
//	dfs(0, 0);
//	cout << cnt << endl;
//	return 0;
//}
//bool check(int x)
//{
//    string s = to_string(x);
//    int n = s.size();
//    int l = 0, r = 0;
//    if (n % 2)
//    {
//        return false;
//    }
//    for (int i = 0; i <= n / 2 - 1; i++)
//    {
//        l += s[i] - '0';
//    }
//    for (int i = 2/n; i < n ; i++)
//    {
//        r += s[i] - '0';
//    }
//    return l == r;
//}
//int main()
//{
//    int cnt = 0;
//    for (int i = 1; i <= 1e8; i++)
//    {
//        if (check(i))
//        {
//            cnt++;
//        }
//    }
//    cout << cnt << endl;
//    return 0;
//}
//#include <iostream>
//#include<string>
//using namespace std;
//const int N = 1e6 + 10;
//int a[N], b[N], c[N], d[N], e[N];
//int la, lb, lc, ld, le;
//void add(int c[], int a[], int b[])
//{
//    for (int i = 0; i < lc; i++)
//    {
//        c[i] = a[i] + b[i];
//        c[i + 1] = c[i] / 10;
//        c[i] = c[i] % 10;
//    }
//    if (c[lc])
//    {
//        lc++;
//    }
//}
//bool cmp(string& x, string& y)
//{
//    if (x.size() != y.size())
//    {
//        return x.size() < y.size();
//    }
//    else
//    {
//        return x < y;
//    }
//}
//void sub(int d[], int a[], int b[])
//{
//    for (int i = 0; i < ld; i++)
//    {
//        d[i] += a[i] - b[i];
//        if (d[i] < 0)
//        {
//            d[i + 1] -= 1;
//            d[i] += 10;
//        }
//    }
//    while (d[ld - 1] == 0 && ld > 1)
//    {
//        ld--;
//    }
//}
//void mul(int e[], int c[], int d[])
//{
//    for (int i = 0; i < lc; i++)
//    {
//        for (int j = 0; j < ld; j++)
//        {
//            e[i + j] += c[i] * d[j];
//        }
//    }
//    for (int i = 0; i < le; i++)
//    {
//        e[i + 1] = e[i] / 10;
//        e[i] = e[i] % 10;
//    }
//    while (e[le - 1] == 0 && le > 1)
//    {
//        le--;
//    }
//
//}
//int main()
//{
//    string x, y;
//    cin >> x >> y;
//    if (cmp(x, y))
//    {
//        swap(x, y);
//        cout << "-";
//    }
//    la = x.size();
//    lb = y.size();
//    lc = max(la, lb);
//    ld = lc;
//    le = lc + ld;
//    for (int i = 0; i < la; i++)
//    {
//        a[la - 1 - i] = x[i] - '0';
//    }
//    for (int i = 0; i < lb; i++)
//    { 
//        b[la - 1 - i] = y[i] - '0';
//    }
//    add(c, a, b);
//    sub(d, a, b);
//    mul(e, c, d);
//    for (int i = le - 1; i >= 0; i--)
//    {
//        cout << d[i];
//    }
//
//
//    return 0;
//}