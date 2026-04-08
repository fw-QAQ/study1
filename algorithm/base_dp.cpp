#include <iostream>
#include<string>
using namespace std;
//#include<iostream>
//#include<unordered_map>
//#include<algorithm>
//#include<cstring>
//#include<queue>
//using namespace std;
//typedef long long LL;
//const int N = 70;
//LL f[N];//表示当前这个台阶有多少种走法 
//LL f[1] = 1;
//LL f[2] = 2;
//LL f[3] = 4;
//int main()
//{
//	LL a = 1, b = 1, c = 2,t = 0;
//	for (int i = 3; i <= n; i++)
//	{
//		LL t = a + b + c;
//		a = b;
//		b = c;
//		c = t;
//	}
//	if (n == 1)
//	{
//		cout << b << endl;
//	}
//	cout << t << endl;
//
//	return 0;
//}
//#include<iostream>
//#include<unordered_map>
//#include<algorithm>
//#include<cstring>
//#include<queue>
//using namespace std;
//const int N = 1010;
//int n;
//int a[N][N];
//int f[N][N];
//int main()
//{
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= i; j++)
//		{
//			cin >> a[i][j];
//		}
//	}
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= i; j++)
//		{
//			f[i][j] = max(f[i - 1][j], f[i - 1][j - 1]) + a[i][j];
//		}
//	}
//	int ret = 0;
//	for (int j = 1; j <= n; j++)
//	{
//		ret = max(ret, f[n][j]);
//	}
//	cout << ret << endl;
//
//	return 0;
//}
//#include<iostream>
//#include<unordered_map>
//#include<algorithm>
//#include<cstring>
//#include<queue>
//using namespace std;
//const int N = 1e5 + 10, MOD = 1e5 + 3;
//int n, k;
//int f[N];
//
//int main()
//{
//	cin >> n >> k;
//	f[0] = 1;
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= k && i - j >= 0;j++)
//		{
//			f[i] = (f[i] + f[i - j]) % MOD;
//		}
//	}
//	cout << f[n] << endl;
//
//	return 0;
//}
//#include<iostream>
//#include<unordered_map>
//#include<algorithm>
//#include<cstring>
//#include<queue>
//using namespace std;
//const int N = 2e5 +10;
//int a[N];
//int f[N];
//int n;
//
//int main()
//{
//	cin >> n;
//	f[0] = 0;
//	int ret = -0x3f3f3f3f;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//		f[i] = max(a[i], f[i - 1] + a[i]);
//		ret = max(f[i], f[i - 1]);
//
//	}
//	cout << ret << endl;
//
//
//	return 0;
//}
//#include<iostream>
//#include<unordered_map>
//#include<algorithm>
//#include<cstring>
//#include<queue>
//using namespace std;
//const int N = 50;
//int n, m;
//int f[N][N];
//
//
//int main()
//{
//	cin >> n >> m;
//	f[0][1] = 1;
//	for (int i = 1; i <= m; i++)
//	{
//		f[i][1] = f[i - 1][2] + f[i - 1][n];
//		for (int j = 2; j < n; j++)
//		{
//
//			f[i][j] = f[i - 1][j - 1] + f[i - 1][j + 1];
//
//
//		}
//		f[i][n] = f[i - 1][1] + f[i - 1][n - 1];
//	}
//	cout << f[m][1] << endl;
//
//	return 0;
//}
#include<iostream>
#include<unordered_map>
#include<algorithm>
#include<cstring>
#include<queue>
using namespace std;
const int N = 360;
const int M = 50;
int x[N];
int f[M][M][M][M];//1234的卡片使用abcd张时，此时的最大分数； 
int cnt[5];
int n, m;

int main()
{
	cin >> n >> m;
	for (int i = 1; i <= n; i++)
	{
		cin >> x[i];
	}
	for (int i = 1; i <= m; i++)
	{
		int t;
		cin >> t;
		cnt[t]++;
	}
	f[0][0][0][0] = x[1];
	for (int a = 0; a <= cnt[1]; a++)
	{
		for (int b = 0; b <= cnt[2]; b++)
		{
			for (int c = 0; c <= cnt[3]; c++)
			{
				for (int d = 0; d <= cnt[4]; d++)
				{
					int i = 1 + a + 2 * b + 3 * c + 4 * d;
					int& t = f[a][b][c][d];
					if (a)
					{
						t = max(t, f[a - 1][b][c][d] + x[i]);
					}
					if (b)
					{
						t = max(t, f[a][b - 1][c][d] + x[i]);
					}
					if (c)
					{
						t = max(t, f[a][b][c - 1][d] + x[i]);
					}
					if (d)
					{
						t = max(t, f[a][b][c][d - 1] + x[i]);
					}
				}
			}
		}
	}
	cout << f[cnt[1]][cnt[2]][cnt[3]][cnt[4]] << endl;
	return 0;
}
