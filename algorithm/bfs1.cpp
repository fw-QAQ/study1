#include<iostream>
#include<vector>
#include<algorithm>
using namespace std;

//#include<iostream>
//#include<queue>
//#include<algorithm>
//#include<cstring>
//using namespace std;
//typedef pair<int, int> PII;
//const int N = 35;
//int n, m, x, y;
//char a[N][N];
//int dist[N][N];
//int dx[] = { 0,0,1,-1 };
//int dy[] = { 1,-1,0,0 };
//
//void bfs()
//{
//	memset(dist, -1, sizeof dist);
//	queue<PII>q;
//	q.push({ x,y });
//	dist[x][y] = 0;
//	while (q.size())
//	{
//		auto t = q.front();
//		q.pop();
//		int i = t.first;
//		int j = t.second;
//		for (int k = 0; k < 4; k++)
//		{
//			int x = i + dx[k];
//			int y = j + dy[k];
//			if (x < 1 || x  > n || y < 1 || y > m)
//			{
//				continue;
//			}
//			if (a[x][y] == '*')
//			{
//				continue;
//			}
//			if (dist[x][y] != -1)
//			{
//				continue;
//			}
//			dist[x][y] = dist[i][j] + 1;
//			if (a[x][y] == 'e')
//			{
//				continue;
//			}
//			q.push({ x,y });
//		}
//	}
//}
//
//int main()
//{
//	cin >> n >> m;
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= m; j++)
//		{
//			cin >> a[i][j];
//			if (a[i][j] == 'k')
//			{
//				x = i;
//				y = j;
//			}
//		}
//	}
//	bfs();
//	int cnt = 0, ret = 1e9;
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= m; j++)
//		{
//			if (a[i][j] == 'e' && dist[i][j] != -1)
//			{
//				cnt++;
//				ret = min(dist[i][j], ret);
//			}
//
//
//		}
//	}
//	if (cnt == 0)
//	{
//		cout << -1 << endl;
//	}
//	else
//	{
//		cout << cnt << " " << ret << endl;
//	}
//
//
//	return 0;
//}
//#include<iostream>
//#include<queue>
//#include<algorithm>
//#include<cstring>
//using namespace std;
//const int N = 410;
//int x, y, n, m;
//int dx[] = { 1,2,2,1,-1,-2,-2,-1 };
//int dy[] = { 2,1,-1,-2,-2,-1,1,2 };
//int dist[N][N];
//typedef pair<int, int> PII;
//void bfs()
//{
//	memset(dist, -1, sizeof dist);
//	queue<PII>p;
//	p.push({ x,y });
//	dist[x][y] = 0;
//	while (p.size())
//	{
//		auto t = p.front();
//		p.pop();
//		int i = t.first;
//		int j = t.second;
//		for (int k = 0; k < 8; k++)
//		{
//			int x = i + dx[k];
//			int y = j + dy[k];
//			if (x < 1 || x > n || y < 1 || y > m)
//			{
//				continue;
//			}
//			if (dist[x][y] != -1)
//			{
//				continue;
//			}
//			dist[x][y] = dist[i][j] + 1;
//			p.push({ x,y });
//		}
//
//	}
//
//}
//
//int main()
//{
//	cin >> n >> m >> x >> y;
//	bfs();
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= m; j++)
//		{
//			cout << dist[i][j] << " ";
//		}
//		cout << endl;
//	}
//
//
//	return 0;
//} 