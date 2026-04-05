#include<iostream>
#include<vector>
using namespace std;
#include<iostream>
#include<vector>
using namespace std;
const int N = 10;
bool row[N][N];
bool col[N][N];
bool st[N][N][N];
int a[N][N];
int n = 9;
bool dfs(int i, int j)
{
	if (j == n)
	{
		i++;
		j = 0;

	}
	if (i == n)
	{
		return true;
	}
	if (a[i][j])
		return dfs(i, j + 1);
	for (int x = 1; x <= n; x++)
	{
		if (row[i][x] || col[j][x] || st[1 / 3][j / 3][x])
		{
			continue;
		}
		row[i][x] = col[j][x] = st[1 / 3][j / 3][x] = true;
		a[i][j] = x;
		if (dfs(i, j + 1))
		{
			return true;
		}
		row[i][x] = col[j][x] = st[1 / 3][j / 3][x] = false;
		a[i][j] = 0;
	}
	return false;
}
int main()
{
	for (int i = 0; i < n; i++)
	{
		for (int j = 0; j < n; j++)
		{
			cin >> a[i][j];
			int x = a[i][j];
			if (x)
			{
				row[i][x] = col[j][x] = st[i / 3][j / 3][x] = true;
			}
		}
	}
	dfs(0, 0);
	for (int i = 0; i < n; i++)
	{
		for (int j = 0; j < n; j++)
		{
			cout << a[i][j];
		}
		cout << endl;
	}


	return 0;
}
//const int N = 20;
//int n;
//bool col[N];
//bool st1[2 * N];
//bool st2[2 * N];
//int ret;
//vector<int>path;
//void dfs(int x)
//{
//	if (x > n)
//	{
//		ret++;
//		if (ret <= 3)
//		{
//			for (auto x : path)
//			{
//				cout << x << " ";
//			}
//		}
//		cout << endl;
//		return;
//
//	}
//
//	for (int y = 1; y <= n; y++)
//	{
//		if (col[y] || st1[x - y + n] || st2[x + y])
//		{
//			continue;
//		}
//		path.push_back(y);
//		col[y] = true;
//		st1[x - y + n] = true;
//		st2[y + x] = true;
//		dfs(x + 1);
//		path.pop_back();
//		col[y] = false;
//		st1[x - y + n] = false;
//		st2[y + x] = false;
//
//	}
//}
//int main()
//{
//	cin >> n;
//	dfs(1);
//	cout << ret;
//
//
//	return 0;
//}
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