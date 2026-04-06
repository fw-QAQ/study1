#include<iostream>
#include<vector>
#include<algorithm>
using namespace std;
//#include<iostream>
//#include<vector>
//#include<algorithm>
//using namespace std;
//const int  N = 110;
//int n, m;
//int a[N][N], f[N][N];
//int dx[] = { 0,0,1,-1 };
//int dy[] = { 1,-1,0,0 };
//int dfs(int i, int j)
//{
//	int len = 1;
//	if (f[i][j])
//	{
//		return f[i][j];
//	}
//	for (int k = 0; k < 4; k++)
//	{
//		int x = i + dx[k];
//		int y = j + dy[k];
//		if (x < 1 || x > n || y < 1 || y > m)
//		{
//			continue;
//		}
//		if (a[i][j] <= a[x][y])
//		{
//			continue;
//		}
//		len = dfs(max(x, y) + 1, len);
//
//	}
//
//
//	return f[i][j] = len;
//}
//
//int main()
//{
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= m; j++)
//		{
//			cin >> a[i][j];
//		}
//	}
//	int ret = 1;
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= m; j++)
//		{
//			ret = max(dfs(i, j), ret) + 1;
//		}
//	}
//	cout << ret << endl;
//
//	return 0;
//}
//const int N = 1e4 + 10;
//typedef long long LL;
//char f[N][N];
//int t, p, x, y;
//char dfs(int x, int y)
//{
//	if (f[x][y])
//	{
//		return f[x][y];
//	}
//	f[x][y] = '3';
//	if (x == 0)
//	{
//		return f[x][y] = '1';
//	}
//	if (y == 0)
//	{
//		return f[x][y] = '2';
//	}
//
//
//	return f[x][y] = dfs((x + y) % p, (x + y + y) % p);
//}
//int main()
//{
//	cin >> t >> p;
//	while (t--)
//	{
//		cin >> x >> y;
//		char ret = dfs(x, y);
//			if (ret == '1')
//			{
//				cout << 1 << endl;
//			}
//			else if (ret == '2')
//			{
//				cout << 2 << endl;
//			}
//			else
//			{
//				cout << "error" << endl;
//			}
//	}
//
//	return 0;
//}

//#include<iostream>
//#include<vector>
//#include<algorithm>
//using namespace std;
//const int N = 25;
//typedef long long LL;
//LL a, b, c;
//LL f[N][N][N];
//LL w(LL a, LL b, LL c)
//{
//	if (a <= 0 || b <= 0 || c <= 0)
//	{
//		return 1;
//	}
//	if (a > 20 || b > 20 || c > 20)
//	{
//		return w(20, 20, 20);
//	}
//	if (f[a][b][c])
//	{
//		return f[a][b][c];
//	}
//	if (a < b && b < c)
//	{
//		return	f[a][b][c] = w(a, b, c - 1) + w(a, b - 1, c - 1) - w(a, b - 1, c);
//	}
//	else
//	{
//		return	f[a][b][c] = w(a - 1, b, c) + w(a - 1, b - 1, c) + w(a - 1, b, c - 1) - w(a - 1, b - 1, c - 1);
//	}
//}
//int main()
//{
//	while (true)
//	{
//		cin >> a >> b >> c;
//		if (a == b && b == c && c == -1)
//		{
//			break;
//		}
//		printf("w(%lld, %lld, %lld) = %lld\n", a, b, c, w(a, b, c));
//
//	}
//
//
//	return 0;
//}
