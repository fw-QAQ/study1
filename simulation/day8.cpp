#define _CRT_SECURE_NO_WARNINGS 1
#include <iostream>
using namespace std;
typedef long long LL;
const int N = 5e4 + 10;
LL l, n, m;
LL a[N];
LL calc(LL x)
{
	LL ret = 0;
	for (int i = 0; i <= n; i++)
	{
		int j = i + 1;
		while (j <= n && (a[j] - a[i]) < x)
		{
			j++;
		}
		ret += j - i - 1;
		i = j - 1;

	}
	return ret;
}
int main()
{
	cin >> l >> n >> m;
	for (int i = 1; i <= n; i++)
	{
		cin >> a[i];
	}
	a[n + 1] = l;
	n++;
	LL left = 1, right = l;
	while (left < right)
	{
		LL mid = (left + right + 1) / 2;
		if (calc(mid) <= m)
		{
			left = mid;
		}
		else
		{
			right = mid - 1;
		}
	}
	cout << left << endl;

	return 0;
}




//const int N = 1e6 + 10;
//LL n, m;
//LL a[N];
//LL calc(LL x)
//{
//	LL cnt = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		if (a[i] > x)
//		{
//			cnt += a[i] - x;
//		}
//	}
//	return cnt;
//}
//int main()
//{
//	cin >> n >> m;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//	}
//	LL left = 1, right = 2e9;
//    while (left < right)
//	{
//	    LL mid = (left + right + 1) / 2;
//		if (calc(mid) >= m)
//		{
//			left = mid;
//		}
//		else
//		{
//			right = mid - 1;
//		}
//	}
//
//	cout << left << endl;
//
//
//	return 0;
//}
//const int N = 1e5 + 10;
//LL n, k;
//LL a[N];
//LL calc(LL x)
//{
//	LL cnt = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		cnt += a[i] / x;
//	}
//	return cnt;
//}
//int main()
//{
//	cin >> n >> k;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//	}
//	LL left = 0, right = 1e8;
//	while (left < right)
//	{
//		LL mid = (left + right + 1) / 2;
//		if (calc(mid) >= k)
//		{
//			left = mid;
//		}
//		else
//		{
//			right = mid - 1;
//		}
//	}
//
//	cout << left << endl;
//	return 0;
//}

//const int N = 1e7 + 10;
//typedef long long LL;
//LL a[100010];
//int find(LL b,int m)
//{
//	int left = 1, right = m;
//	while (left < right)
//	{
//		int mid = (left + right) / 2;
//		if (a[mid] >= b)
//		{
//			right = mid;
//		}
//		else
//		{
//			left = mid + 1;
//		}
//	}
//	return left;
//}
//int main()
//{
//	int m, n;
//	cin >> m >> n;
//	for (int i = 1; i <= m; i++)
//	{
//		cin >> a[i];
//	}
//	sort(a + 1, a + 1 + m);
//	a[0] = -1e7 + 10;
//	LL ret = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		LL b;
//		cin >> b;
//		int pos = find(b,m);
//		ret += min(abs(a[pos] - b), abs(a[pos - 1] - b));
//	}
//	cout << ret;
//	return 0;
//}


//#include<set>
//#include<cmath>
//using namespace std;
//const int N = 1e5 + 10;
//const int INF = 1e7 + 10;
//int a[N], b[N];
//typedef long long LL;
//int main()
//{
//	int m, n;
//	cin >> m >> n;
//	set<int>mp;
//	mp.insert(INF);
//	mp.insert(-INF);
//	for (int i = 1; i <= m; i++)
//	{
//		LL x;
//		cin >> x;
//		mp.insert(x);
//	}
//	LL ret = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		LL x;
//		cin >> x;
//		auto it = mp.lower_bound(x);
//		auto temp = it;
//		temp--;
//		LL a = abs(*it - x);
//		LL b = abs(*temp - x);
//		if (*it == x)
//		{
//			continue;
//		}
//		else if (a > b)
//		{
//			ret += b;
//		}
//		else
//		{
//			ret += a;
//		}
//	}
//
//	cout << ret;
//	return 0;
//}