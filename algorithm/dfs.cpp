#include<iostream>
using namespace std;
const int N = 20;
int a[N][N];
bool col[N];
int main()
{
	int n;
	cin >> n;


	return 0;
}
//#include <iostream>
//#include <vector>
//#include<cmath>
//#include<cstring>
//using namespace std;
//const int N = 15;
//int m;
//int t[N], d[N], l[N];
//bool st[N];
//bool dfs(int pos,int end)
//{
//	if (pos > m)
//	{
//		return true;
//	}
//	for (int i = 1; i <= m; i++)
//	{
//		if (st[i] == true)
//		{
//			continue;
//		}
//		if ((t[i] + d[i] < end))
//		{
//			continue;
//		}
//		st[i] = true;
//		int newend = max(end, t[i]) + l[i];
//		if (dfs(pos + 1, newend))
//		{
//			return true;
//		}
//		st[i] = false;
//	}
//	return false;
//}
//
//int main()
//{
//	int n;
//	cin >> n;
//	while (n--)
//	{
//		memset(st, 0, sizeof st);
//		cin >> m;
//		for (int i = 1; i <= m; i++)
//		{
//			cin >> t[i] >> d[i] >> l[i];
//		}
//		if (dfs(1, 0))
//		{
//			cout << "YES" << endl;
//		}
//		else
//		{
//			cout << "NO" << endl;
//		}
//	}
//	return 0;
//}

//const int N = 25;
//int n, k;
//int a[N];
//int ret = 0;
//int path;
//int dfs(int pos,int begin)
//{
//	if (pos > k)
//	{
//		for (int i = 2; i <= sqrt(path); i++)
//		{
//			if (path % i == 0)
//			{
//				return 0;
//			}
//		}
//		ret++;
//		return 0;
//	}
//	for (int i = begin; i <= n; i++)
//	{
//		path += a[i];
//		dfs(pos + 1, i + 1);
//		path -= a[i];
//	}
//	return ret;
//}
//int main()
//{
//	cin >> n >> k;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//	}
//	cout <<dfs(1,1);
//
//	return 0;
//}