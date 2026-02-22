#include <iostream>
using namespace std;
int n, m, q;
//typedef long long LL;
//const int N = 1010;
//LL f[N][N];
//int main()
//{
//	cin >> n >> m >> q;
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= m; j++)
//		{
//			LL x;
//			cin >> x;
//			f[i][j] = f[i - 1][j] + f[i][j - 1] + x - f[i - 1][j - 1];
//		}
//	}
//	while (q--)
//	{
//		int x1, y1, x2, y2;
//		cin >> x1 >> y1 >> x2 >> y2;
//		int ret = f[x2][y2] - f[x1 - 1][y2] - f[x2][y1 - 1] + f[x1][y1];
//		cout << ret;
//	}
//}
//const int N = 2e5 + 10;
//long long f[N];
//int n;
//int main()
//{
//	cin >> n;
//	long long ret = -1e20;//存最大值
//	long long premin = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		long long x;
//		cin >> x;
//		f[i] = f[i - 1] + x;
//	} 
//	//选出其中连续且⾮空的⼀段使得这段和最⼤，意味着用这个数的前缀和
//	//来减去前面前缀和的最小值
//	//这样就可以保证选出来的最大的前缀和
//	for (int i = 1; i <= n; i++)
//	{
//		ret = max(ret, f[i] - premin);
// 		premin = min(premin, f[i]);
//    }
//
//	cout << ret;
//	return 0;
//}
//const int N = 20;
//int T,n;
//int calc(int x, int y)
//{
//	int sum = 0;
//	for (int i = 0; i < n; i++)
//	{
//		if (((x >> i) & 1) == 0 && ((y >> i) & 1) == 1)
//		{
//			sum ++;
//		}
//		if (((x >> i) & 1) == 1 && ((y >> i) & 1) == 0)
//		{
//			return -1;
//		}
//	}
//	return sum;
//}
//int solve(int a[N],int t[N])
//{
//	int ret = 0x3f3f3f3f;
//	for (int st = 0; st < (1 << n - 1); st++)
//	{
//		bool flag = 1;
//		int change = st;
//		int cnt = 0;
//		for (int i = 1; i <= n; i++)
//		{
//			int c = calc(t[i], change);
//			if (c == -1)
//			{
//				flag = 0;
//				break;
//			}
//			cnt += c;
//			t[i] = change;
//			change = t[i - 1] ^ (t[i] << 1) ^ (t[i] >> 1);
//			change &= (1 << n) - 1;
//		}
//		if (flag)
//		{
//			ret = min(ret, cnt);
//		}
//	}
//	if (ret == 0x3f3f3f3f)
//	{
//		return -1;
//	}
//	else
//	{
//		return ret;
//	}
//
//}
//int main()
//{
//	cin >> T;
//	for(int k = 1; k <=n;k++)
//	{
//		int a[N] = { 0 };
//		int t[N] = { 0 };
//		cin >> n;
//		for (int i = 1; i <= n; i++)
//		{
//			for (int j = 0; j < n; j++)
//			{
//				int x;
//				cin >> x;
//				if (x == 1)
//				{
//					a[i] |= 1 << j;
//				}
//			}
//		}
//		memcpy(t, a, sizeof a);
//		cout << "case" << " " << k <<solve(a,t)<< endl;
//	}
//
//	return 0;
//}
//int calc(int n)
//{
//	int flag = 0;
//	while (n)
//	{
//		n = n & (n - 1);
//		flag++;
//	}
//	return flag;
//
//}
//int main()
//{
//
//	int T;
//	cin >> T;
//	while (T--)
//	{
//		int a[6] = {0,0,0,0,0,0};
//		int t[6] = { 0,0,0,0,0,0};
//		for (int i = 0; i < 5; i++)
//		{
//			for (int j = 0; j < 5; j++)
//			{
//				char ch;
//				cin >> ch;
//				if (ch == '0')
//				{
//					a[i] |= 1 << j;
//				}
//			}
//		}
//		int ret = 0x3f3f3f3f;
//		for (int st = 0; st < (1 << 5); st++)
//		{
//			memcpy(t, a, sizeof a);
//			int push = st;
//			int cnt = 0;
//			for (int i = 0; i < 5; i++)
//			{
//				cnt += calc(push);
//				t[i] = t[i] ^ push ^ (push << 1) ^ (push >> 1);
//				t[i] &= (1 << 5) - 1;
//				t[i + 1] ^= push;
//				push = t[i];
//			}
//			if (a[4] == 0)
//			{
//				ret = min(ret, cnt);
//			}
//		}
//		if (ret <= 6)
//		{
//			cout << ret;
//		}
//		else
//		{
//			cout << -1;
//		}
//
//	}
//
//	return 0;
//}