//#include<iostream>
//#include<unordered_map>
//#include<algorithm>
//#include<cstring>
//#include<queue>
//using namespace std;
/*const int N = 1e5 + 10;
int n;
int a[N];
int f[N], len*/;

//int main()
//{
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//	}
//	for (int i = 1; i <= n; i++)
//	{
//		if (len == 0 || a[i] > f[len])
//		{
//			f[++len] = a[i];
//		}
//		else
//		{
//			int l = 1,r = len;
//			while (l < r)
//			{
//				int mid = (l + r) / 2;
//				if (f[mid] >= a[i])
//				{
//					r = mid;
//				}
//				else
//				{
//					l = mid + 1;
//				}
//			}
//			f[l] = a[i];
//
//		}
//	}
//
//
//	cout << len << endl;
//	return 0;
//}


//const int N = 5010;
//int n;
//int a[N];
//int f[N];
//
//
//int main()
//{
//	cin >> n;
//	int ret = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//	}
//	for (int i = 1; i <= n; i++)
//	{
//		f[i] = 1;
//		for (int j = 1; j < i; j++)
//		{
//			if (a[j] < a[i])
//			{
//				f[i] = max(f[i], f[j] + 1);
//			}
//		}
//		ret = max(ret, f[i]);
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
//const int N = 110;
//int n;
//int a[N];
//int f[N], g[N];
//
//int main()
//{
//	cin >> n;
//	int ret = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//	}
//	for (int i = 1; i <= n; i++)
//	{
//		f[i] = 1;
//		for (int j = 1; j < i; j++)
//		{
//			if (a[j] < a[i])
//			{
//				f[i] = max(f[i], f[j] + 1);
//			}
//		}
//	}
//	for (int i = n; i >= 1; i--)
//	{
//		g[i] = 1;
//		for (int j = n; j >= i; j--)
//		{
//			if (a[j] < a[i])
//			{
//				g[i] = max(g[i], g[j] + 1);
//			}
//		}
//	}
//	for (int i = 1; i <= n; i++)
//	{
//		ret = max(ret, f[i] + g[i] - 1);
//	}
//	cout << ret << endl;
//
//	return 0;
//}
//#include<iostream>
//using namespace std;
//const int N = 5010;
//string s, t;
//int f[N][N];
//
//int main()
//{
//	while (cin >> s >> t)
//	{
//		int n = s.size(), m = t.size();
//		for (int i = 1; i <= n; i++)
//		{
//			for (int j = 1; j <= m; j++)
//			{
//				if (s[i - 1] == t[j - 1])
//				{
//					f[i][j] = f[i - 1][j - 1] + 1;
//				}
//				else
//				{
//					f[i][j] = max(f[i - 1][j], f[i][j - 1]);
//				}
//			}
//		}
//		cout << f[n][m] << endl;
//
//	}
//
//
//
//	return 0;
//}
#include<iostream>
using namespace std;
const int N = 2010;
string a, b;
int n, m;
int f[N][N];

int main()
{
	cin >> a >> b;
	n = a.size();
	m = b.size();
	a = " " + a;
	b = " " + b;

	for (int i = 1; i <= n; i++)
	{
		f[i][0] = i;
	}

	for (int j = 1; j <= m; j++)
	{
		f[0][j] = j;
	}

	for (int i = 1; i <= n; i++)
	{
		for (int j = 1; j <= m; j++)
		{
			if (a[i] == b[j])
			{
				f[i][j] = f[i - 1][j - 1];
			}
			else
			{
				f[i][j] = min(min(f[i - 1][j], f[i - 1][j - 1]), f[i][j - 1]) + 1;
			}
		}
	}
	cout << f[n][m] << endl;

	return 0;
}