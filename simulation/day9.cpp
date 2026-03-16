#define _CRT_SECURE_NO_WARNINGS 1
#include <iostream>
#include<algorithm>
using namespace std;
typedef long long LL;
const int N = 1010;
struct node
{
	int index;
	int cnt;
}row[N],col[N];

bool cmp1(node& x, node& y)
{
	return x.cnt > y.cnt;
}
bool cmp2(node& x, node& y)
{
	return x.index < y.index;
}



int m, n, k, l, d;

int main()
{
	cin >> m >> n >> k >> l >> d;
	for (int i = 1; i <= m; i++)
	{
		row[i].index = i;
	}
	for (int i = 1; i <= n; i++)
	{
		col[i].index = i;
	}
	while (d--)
	{
		int x, y, p, q;
		cin >> x >> y >> p >> q;
		if (p == x)
		{
			col[min(y, q)].cnt++;
		}
		else
		{
			row[min(x, p)].cnt++;
		}
	}
	sort(row + 1, row + 1 + m, cmp1);
	sort(col + 1, col + 1 + n, cmp1);

	sort(row + 1, row + 1 + k, cmp2);
	sort(col + 1, col + 1 + l, cmp2);
	for (int i = 1; i <=k; i++)
	{
		cout << row[i].index << " ";
	}
	cout << endl;
	for (int i = 1; i <=l; i++)
	{
		cout << col[i].index << " ";
	}
	cout << endl;

	return 0;
}
//const int N = 2e4 + 10;
//int a[N];
//int w,n;
//
//int main()
//{
//	cin >> w >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//	}
//	int left = 1, right = n;
//	sort(a + 1, a + 1 + n);
//	int ret = 0;
//	while (left <= right)
//	{
//		if (a[left] + a[right] <= w)
//		{
//			left++;
//			right--;
//		}
//		else
//		{
//			right--;
//		}
//		ret++;
//
//	}
//	cout << ret;
//	return 0;
//}


//const int N = 1e5 + 10;
//int n;
//int a[N];
//int main()
//{
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//	}
//	sort(a + 1, a + 1 + n);
//	LL ret = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		ret += abs(a[i] - a[(1 + n) / 2]);
//	}
//	cout << ret;
//	return  0;
//}