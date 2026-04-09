//#include<iostream>
//#include <cstring>
//using namespace std;
//const int N = 1010;
//
//int n, m;
//int v[N], w[N];
//int f[N][N];
//
//int main()
//{
//	cin >> n >> m;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> v[i] >> w[i];
//	}
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 0; j <= m; j++)
//		{
//			f[i][j] = f[i - 1][j];
//			if (j >= v[i])
//			{
//				f[i][j] = max(f[i][j], f[i][j - v[i]] + w[i]);
//			}
//
//		}
//	}
//	cout << f[n][m] << endl;
//	memset(f, -0x3f3f3f, sizeof f);
//	f[0][0] = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 0; j <= m; j++)
//		{
//			f[i][j] = f[i - 1][j];
//			if (j >= v[i])
//			{
//				f[i][j] = max(f[i][j], f[i][j - v[i]] + w[i]);
//			}
//
//		}
//	}
//
//
//
//
//	return 0;
//}
//
//#include<iostream>
//#include <cstring>
//using namespace std;
//const int N = 1e4 + 10, M = 1e7 + 10;
//typedef long long LL;
//
//int n, m;
//int t[N], w[N];
//LL f[M];
//
//int main()
//{
//	cin >> m >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> t[i] >> w[i];
//	}
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = t[i]; j <= m; j++)
//		{
//			f[j] = max(f[j], f[j - t[i]] + w[i]);
//		}
//	}
//	cout << f[m] << endl;
//
//
//
//	return 0;
//}
//
#include<iostream>
#include <cstring>
using namespace std;

const int N = 110, M = 50010;
int n, m;
int p[N], c[N];
int f[N][M];
int main()
{
	cin >> n >> m;
	for (int i = 1; i <= n; i++)
	{
		cin >> p[i] >> c[i];
	}
	memset(f, 0x3f3f3f3f, sizeof f);
	for (int i = 1; i <= n; i++)
	{
		for (int j = 0; j <= m; j++)
		{
			f[i][j] = min(f[i - 1][j], f[i][max(0, j - p[i])] + c[i]);
		}
	}
	cout << f[n][m] << endl;


	return 0;
}



