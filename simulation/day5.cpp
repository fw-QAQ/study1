#include <iostream>
using namespace std;
//int n, m;
//const int N = 1e5 + 10;
//typedef long long LL;
//LL f[N];
//int main()
//{
//	cin >> n >> m;
//	int x;
//	cin >> x;
//	//创建一个差分数组，f[i]表示第i条路被走过的次数和第i-1条路被走过的次数之差
//	for (int i = 2; i <= m; i++)
//	{
//		int y;
//		cin >> y;
//		if (x > y)
//		{
//			f[y]++;
//			f[x]--;
//		}
//		else
//		{
//			f[x]++;
//			f[y]--;
//		}
//		x = y;
//	}
//	for(int i = 1; i <= n; i++)
//	{
//		f[i] += f[i - 1];//这里相当于把差分数组还原成原数组了，f[i]就表示第i条路被走过的次数了
//	}
//	LL ret = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		LL a, b, c;
//		cin >> a >> b >> c;
//		ret += min(a * f[i], c + b * f[i]);
//	}
//	cout << ret;
//	return 0;
//}
//int n, m;
//const int N = 1e4 + 10;
//int f[N][N];
//int v[N][N];
//int main()
//{
//	cin >> n >> m;
//	for (int i = 1; i <= n; i++)
//	{
//		int x, y, v1;
//		cin >> x >> y >> v1;
//		x++;
//		y++;
//		v[x][y] += v1;
//	}
//	int ret = 0;
//	
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= n; j++)
//		{
//			f[i][j]=f[i-1][j]+f[i][j-1]-f[i-1][j-1]+v[i][j];
//			int sum = 0;
//			sum = f[i][j] - f[i - m][j] - f[i][j - m] + f[i - m][j - m];
//			ret = max(ret, sum);
//		}
//	}
//	cout << ret;
//	return 0;
//}