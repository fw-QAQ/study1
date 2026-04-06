#include<iostream>
#include<vector>
#include<algorithm>
using namespace std;
const int N = 20;
int c[N];
int n, w;
int s[N];
int cnt;
int ret = N;
void dfs(int pos)
{
	if (cnt >= ret)
	{
		return;
	}
	if (pos > n)
	{
		ret = cnt;
		return;
	}
	for (int i = 1; i <= cnt; i++)
	{
		if (s[i] + c[pos] > w)
		{
			continue;
		}
		s[i] += c[pos];
		dfs(pos + 1);
		s[i] -= c[pos];
	}
	cnt++;
	s[cnt] = c[pos];
	dfs(pos + 1);
	s[cnt] = 0;
	cnt--;
}
bool cmp(int a, int b)
{
	return a > b;

}
int main()
{
	cin >> n >> w;
	for (int i = 1; i <= n; i++)
	{
		cin >> c[i];
	}
	sort(c + 1, c + n + 1, cmp);
	dfs(1);
	cout << ret << endl;
	return 0;
}
//#include<iostream>
//#include<vector>
//using namespace std;
//const int N = 210;
//int k,  n;
//bool st[N];
//int path, ret;
//void dfs(int pos, int begain)
//{
//	if (pos == k)
//	{
//		if (path == n)
//		{
//			ret++;
//		}
//		return;
//	}
//	for (int i = begain; i <= n; i++)
//	{
//		if ((path + i * (k - pos)) > n)
//		{
//			return;
//		}
//		path += i;
//		dfs(pos + 1, i);
//		path -= i;
//	}
//}
//int main()
//{
//	cin >> n >> k;
//	dfs(0, 1);
//
//	cout << ret << endl;
//	return 0;
//}