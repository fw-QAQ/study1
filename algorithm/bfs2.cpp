//#include<iostream>
//#include<vector>
//#include<algorithm>
//#include<queue>
//using namespace std;
#include<iostream>
#include<unordered_map>
#include<algorithm>
#include<cstring>
#include<queue>
using namespace std;
string s;
string aim = "123804765";


int dx[] = { 0,0,1,-1 };
int dy[] = { 1,-1,0,0 };
int i, j;
unordered_map<string, int>dist;
void bfs()
{
	queue<string>q;
	q.push(s);
	dist[s] = 0;
	
	while (q.size())
	{
		string t = q.front();
		q.pop();
		int pos = 0;
		while (t[pos] != '0')
		{
			pos++;
		}
		i = pos / 3;
		j = pos % 3;
		for (int k = 0; k < 4; k++)
		{
			int x = i + dx[k];
			int y = j + dy[k];
			string next = t;
			if (x < 0 || x >= 3 || y < 0 || y >= 3)
			{
				continue;
			}
			int p = 3 * x + y;
			swap(next[pos], next[p]);
			if (dist.count(next))
			{
				continue;
			}
			dist[next] = dist[t] + 1;
			q.push(next);
			if (next == aim)
			{
				return;
			}
		}
	}
}
int main()
{
	cin >> s;
	bfs();
	cout << dist[aim] << endl;
	return 0;
}
//#include<iostream>
//#include<queue>
//#include<algorithm>
//#include<cstring>
//using namespace std;
//int t, x, y;
//const int N = 1e5 + 10;
//int dist[N];
//int n = 1e5;
//void bfs()
//{
//	queue<int>q;
//	q.push(x);
//	dist[x] = 0;
//	while (q.size())
//	{
//		auto t = q.front();
//		q.pop();
//		int a = t + 1;
//		int b = t - 1;
//		int c = t * 2;
//		if (a <= n && dist[a] == -1)
//		{
//			dist[a] = dist[t] + 1;
//			q.push(a);
//		}
//		if (b > 0 && dist[b] == -1)
//		{
//			dist[b] = dist[t] + 1;
//			q.push(b);
//		}
//		if (c <= n && dist[c] == -1)
//		{
//			dist[c] = dist[t] + 1;
//			q.push(c);
//		}
//		if (a == y || b == y || c == y)
//		{
//			return;
//		}
//	}
//}
//int main()
//{
//	cin >> t;
//	while (t--)
//	{
//		cin >> x >> y;
//		memset(dist, -1, sizeof dist);
//		bfs();
//		cout << dist[y] << endl;
//	}
//
//	return 0;
//}