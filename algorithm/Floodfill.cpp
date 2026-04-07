//#include<iostream>
//#include<unordered_map>
//#include<algorithm>
//#include<cstring>
//#include<queue>
//using namespace std;
//const int N = 110;
//int dx[] = { 0,0,1,-1,1,1,-1,-1 };
//int dy[] = { 1,-1,0,0,1,-1,1,-1 };
//char a[N][N];
//bool st[N][N];
//int n, m;
//void dfs(int i, int j)
//{
//	// 标记为已访问
//	st[i][j] = true;
//	for (int k = 0; k < 8; k++)
//	{
//		int x = i + dx[k];
//		int y = j + dy[k];
//		// 检查边界、是否为 'W' 以及是否未访问
//		 
//		{
//			dfs(x, y);
//		}
//	}
//	return;
//}
//void bfs(int i, int j)
//{
//	queue<pair<int, int>>q;
//	q.push({ i,j });
//	st[i][j] = true;
//	while (q.size())
//	{
//		auto t = q.front();
//		int i = t.first;
//		int j = t.second;
//		for (int k = 0; k < 8; k++)
//		{
//			int x = i + dx[k];
//			int y = j + dy[k];
//			if (x >= 1 && x <= n && y >= 1 && y <= m && a[x][y] == 'W' && !st[x][y])
//			{
//				st[x][y] = true;
//				q.push({ x,y });
//			}
//		}
//
//	}
//}
//int main()
//{
//	cin >> n >> m;
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= m; j++)
//		{
//			cin >> a[i][j];
//		}
//	}
//	int  ret = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= m; j++)
//		{
//			if (st[i][j] == false && a[i][j] == 'W')
//			{
//				dfs(i, j);
//				ret++;
//			}
//		}
//	}
//	cout << ret << endl;
//
//	return 0;
//} 
#include<iostream>
#include<unordered_map>
#include<algorithm>
#include<cstring>
#include<queue>
using namespace std;
const int N = 35;
int n;
int a[N][N];
bool st[N][N];
int dx[] = { 0,0,1,-1 };
int dy[] = { 1,-1,0,0 };
void dfs(int i, int j)
{

	st[i][j] = true;
	for (int k = 0; k < 4; k++)
	{
		int x = i + dx[k];
		int y = k + dy[k];
		if (x >= 0 && x <= n + 1 && y >= 0 && y <= n + 1 && st[x][y] == false && a[x][y] == 0)
		{
			dfs(x,y);
		}
	}
}
int main()
{
	while (cin >> n)
	{
		for (int i = 1; i <= n; i++)
		{
			for (int j = 1; j <= n; j++)
			{
				cin >> a[i][j];
			}
		}
		dfs(0, 0);
		for (int i = 1; i <= n; i++)
		{
			for (int j = 1; j <= n; j++)
			{
				if (a[i][j])
				{
					cout << a[i][j] << " ";
				}
				else if (st[i][j])
				{
					cout << 0 << " ";
				}
				else
				{
					cout << 2 << " ";
				}
			}
			cout << endl;
		}
	}


}