//#include<iostream>
//#include<unordered_map>
//#include<algorithm>
//#include<cstring>
//#include<deque>
//using namespace std;
//const int N = 510;
//typedef pair<int, int> PII;
//int n, m, x1, y1, x2, y2;
//char a[N][N];
//int dist[N][N];
//int dx[] = { 0,0,1,-1 };
//int dy[] = { 1,-1,0,0 };
//void bfs()
//{
//	memset(dist, -1, sizeof dist);
//	if (x1 == x2 && y1 == y2)
//	{
//		dist[x2][y2] = 0;
//		return;
//	}
//	deque<PII>q;
//	q.push_back({ x1,y1 });
//	dist[x1][y1] = 0;
//	while (q.size())
//	{
//		auto t = q.front();
//		q.pop_front();
//		int i = t.first;
//		int j = t.second;
//		if (i == x2 && j == y2)
//		{
//			return;
//		}
//		for (int k = 0; k < 4; k++)
//		{
//			int x = i + dx[k];
//			int y = j + dy[k];
//			if (x >= 0 && x <= n && y >= 0 && y <= m)
//			{
//				char cur = a[i][j], next = a[x][y];
//				int w = (cur == next ? 0 : 1);
//				if (dist[x][y] == -1)
//				{
//					dist[x][y] = dist[i][j] + w;
//					if (w == 0)
//					{
//						q.push_front({ x,y });
//					}
//					else
//					{
//						q.push_back({ x,y });
//					}
//				}
//				else if (dist[i][j] + w < dist[x][y])
//				{
//					dist[x][y] = dist[i][j] + w;
//				}
//
//			}
//		}
//
//	}
//
//
//}
//
//int main()
//{
//	while (cin >> n >> m, n && m)
//	{
//		for (int i = 0; i < n; i++)
//		{
//			for (int j = 0; j < m; j++)
//			{
//				cin >> a[i][j];
//			}
//		}
//		cin >> x1 >> y1 >> x2 >> y2;
//		bfs();
//		cout << dist[x2][y2] << endl;
//	}
//
//
//	return 0;
//}
#include<iostream>
#include<unordered_map>
#include<algorithm>
#include<cstring>
#include<deque>
using namespace std;
typedef pair<int, int>PII;
const int N = 1010;
char a[N][N];
int dist[4][N][N];
int n, m;
int dx[] = { 0,0,1,-1 };
int dy[] = { 1,-1,0,0 };
int ret = 0x3f3f3f3f;
void bfs(int num)
{
	memset(dist[num], -1, sizeof dist[num]);
	deque<PII>q;
	for (int i = 1; i <= n; i++)
	{
		for (int j = 1; j <= m; j++)
		{
			if (a[i][j] - '0' == num)
			{
				q.push_back({ i,j });
				dist[num][i][j] = 0;
			}
		}
	}
	while (q.size())
	{
		auto t = q.front();
		q.pop_front();
		int i = t.first;
		int j = t.second;
		for (int k = 0; k < 4; k++)
		{
			int x = i + dx[k];
			int y = j + dy[k];
			if (x >= 1 || x <= n || y >= 1 || y <= m)
			{
				int w = (a[i][j] == '.' ? 1 : 0);
				if (dist[num][x][y] == -1)
				{
					dist[num][x][y] = dist[num][i][j] + w;
					if (w)
					{
						q.push_back({ x,y });
					}
					else
					{
						q.push_front({ x,y });
					}
				}
				else if (dist[num][i][j] + w < dist[num][x][y])
				{
					dist[num][x][y] = dist[num][i][j] + w;
				}

			}
		}
	}

}
int main()
{
	cin >> n >> m;
	for (int i = 1; i <= n; i++)
	{
		for (int j = 1; j <= m; j++)
		{
			cin >> a[i][j];
		}
	}
	bfs(1);
	bfs(2);
	bfs(3);
	for (int i = 1; i <= n; i++)
	{
		for (int j = 1; j <= m; j++)
		{
			if (a[i][j] == '#')
			{
				continue;
			}
			int x = dist[1][i][j];
			int y = dist[2][i][j];
			int z = dist[3][i][j];
			if (x == -1 || y == -1 || z == -1)
			{
				continue;
			}
			if (a[i][j] == '.')
			{
				ret = min(x + y + z - 2, ret);
			}
			else
			{
				ret = min(x + y + z, ret);
			}
		}
		if (ret == 0x3f3f3f3f)
		{
			cout << -1 << endl;
		}
		else
		{
			cout << ret << endl;
		}
	}
	return 0;
}