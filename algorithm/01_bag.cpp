//#include<iostream>
//#include <cstring>
//using namespace std;
//const int N = 1010;
//int n, m;
//int v[N], w[N];
//int f[N][N];
//
//
//int main()
//{
//	cin >> n >> m;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> v[i] >> w[i];
//	}
//
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 0; j <= m; j++)
//		{
//			f[i][j] = f[i - 1][j];
//			if (j >= v[i])
//			{
//				f[i][j] = max(f[i][j], f[i][j - v[i]] + w[i]);
//			}
//		}
//	}
//	cout << f[n][m];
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
//		}
//	}
//	if (f[n][m] < 0)
//	{
//		cout << 0 << endl;
//
//	}
//	else
//	{
//		cout << f[n][m] << endl;
//	}
//
//	return 0;
//}
//#include<iostream>
//#include <cstring>
//using namespace std;
//const int N = 1010;
//int n, m;
//int v[N], w[N];
//int f[N];
//
//
//int main()
//{
//	cin >> n >> m;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> v[i] >> w[i];
//	}
//
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = v[i]; j <= m; j++)
//		{
//			
//				f[j] = max(f[j], f[j - v[i]] + w[i]);
//		}
//	}
//	cout << f[m];
//	memset(f, -0x3f3f3f, sizeof f);
//	f[0] = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 0; j <= m; j++)
//		{
//			if (j >= v[i])
//			{
//				f[j] = max(f[j], f[j - v[i]] + w[i]);
//			}
//		}
//	}
//	if (f[m] < 0)
//	{
//		cout << 0 << endl;
//
//	}
//	else
//	{
//		cout << f[m] << endl;
//	}
//
//	return 0;
//}
//#include<iostream>
//#include <cstring>
//using namespace std;
//const int N = 1010;
//int t[N];
//int v[N];
//int f[N];
//
//
//int main()
//{
//	int T, M;
//	cin >> T >> M;
//	for (int i = 1; i <= M; i++)
//	{
//		cin >> t[i] >> v[i];
//	}
//	for (int i = 1; i <= M; i++)
//	{
//		for (int j = T; j >= t[i]; j--)
//		{
//			f[j] = max(f[j - 1], f[j - t[i]] + v[i]);
//		}
//	}
//	cout << f[T] << endl;
//}
#include<iostream>
#include <cstring>
using namespace std;
const int N = 2010, M = 1010;
const int MOD = 1e8;
int n, m;
int a[N];
int f[N][M];
int main()
{
	cin >> n >> m;
	for (int i = 1; i <= n; i++)
	{
		cin >> a[i];
	}
	f[0][0] = 1;
	for (int i = 1; i <= n; i++)
	{
		for (int j = 0; j < m; j++)
		{
			f[i][j] = (f[i - 1][j] + f[i - 1][((j - a[i] % m) % m + m) % m]) % MOD;
		}
	}
	cout << f[n][0] - 1 << endl;


	return 0;
}


