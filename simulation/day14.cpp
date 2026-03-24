#include<iostream>
#include<algorithm>
using namespace std;
const int N = 11;
int n;
int f[1 << N];
void dfs(int left, int right)
{
	if (left > right)
	{
		return;
	}
	char ret;
	int sum = f[right] - f[left - 1];
	if (sum == 0)
	{
		ret = 'B';
	}
	else if (sum == right - left + 1)
	{
		ret = 'I';
	}
	else
	{
		ret = 'F';
	}
	if (left == right)
	{
		cout << ret;
		return;
	}
	int mid = (left + right) / 2;
	dfs(left, mid);
	dfs(mid + 1, right);
	cout << ret;
}
int main()
{
	cin >> n;
	n = (1 << n);
	for (int i = 1; i <= n; i++)
	{
		char ch;
		cin >> ch;
		int t = 0;
		if (ch == '1')
		{
			t = 1;
		}
		f[i] = f[i - 1] + t;
	}
	dfs(1, n);

	return 0;
}
//int a[14][5];
//int n = 13, m = 4;
//int cnt[15];
//
//void dfs(int x)
//{
//	if (x == 13)
//	{
//		return;
//	}
//	int t = a[x][cnt[x]];
//	cnt[x]--;
//	dfs(t);
//}
//int main()
//{
//	for (int i = 1; i <= n; i++)
//	{
//		cnt[i] = 4;
//		for (int j = 1; j <= m; j++)
//		{
//			char ch;
//			cin >> ch;
//			if (ch >= '2' && ch <= '9')
//			{
//				a[i][j] = ch - '0';
//			}
//			else if (ch == '0')
//			{
//				a[i][j] = 10;
//			}
//			else if(ch == 'A')
//			{
//				a[i][j] = 1;
//			}
//			else if (ch == 'J')
//			{
//				a[i][j] = 11;
//			}
//			else if (ch == 'Q')
//			{
//				a[i][j] = 12;
//			}
//			else if (ch == 'K')
//			{
//				a[i][j] = 13;
//			}
//		}
//	}
//	for (int i = 1; i <= m; i++)
//	{
//		dfs(a[n][i]);
//	}
//	int ret = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		if (cnt[i] == 0)
//		{
//			ret++;
//		}
//	}
//	cout << ret << endl;
//	return 0;
//}
//void dfs(int n, char x, char y, char z)
//{
//	if (n == 0)
//	{
//		return;
//	}
//	dfs(n - 1, x, z, y);
//	cout << x << "->" << n << "->" << z << endl;
//	dfs(n - 1, y, x, z);
//
//}
//
//int main()
//{
//	int n;
//	char x, y, z;
//	cin >> n >> x >> y >> z;
//	dfs(n, x, z, y);
//	return 0;
//}