#include <iostream>
#include <vector>
using namespace std;
//const int N = 15;
//int n;
//bool st[N];
//vector<int>path;
//void dfs()
//{
//	if (path.size() == n)
//	{
//		for (auto num : path)
//		{
//			cout << "    " << num;
//		}
//		cout << endl;
//		return;
//	}
//	for (int i = 1; i <= n; i++)
//	{
//		if (!st[i])
//		{
//			st[i] = true;
//			path.push_back(i);
//			dfs();
//			path.pop_back();
//			st[i] = false;
//		}
//	}
//}
//int main()
//{
//	cin >> n;
//	dfs();
//
//	return 0;
//}
//const int N = 20;
//int n, k;
//vector<int>path;
//bool st[N];
//void dfs()
//{
//	if (path.size() == k)
//	{
//		for (auto num : path)
//		{
//			cout << num << " ";
//		}
//		cout << endl;
//		return;
//	}
//	for (int i = 1; i <= n; i++)
//	{
//		if (!st[i])
//		{
//			path.push_back(i);
//			st[i] = true;
//			dfs();
//			path.pop_back();
//			st[i] = false;
//		}
//	}
//
//}
//int main()
//{
//	cin >> n >> k;
//	dfs();
//	return 0;
//}
//int n;
//int m;
//vector<int>a;
//void dfs(int begin)
//{
//	if (a.size()== m)
//	{
//		for (auto num : a)
//		{
//			cout << num <<" ";
//		}
//		cout << endl;
//		return;
//	}
//	for (int i = begin; i <= n; i++)
//	{
//		a.push_back(i);
//		dfs(i + 1);
//		a.pop_back();
//	}
//}
//int main()
//{
//	cin >> n >> m;
//	dfs(1, 1);
//
//
//	return 0;
//}
//int n;
//string path;
//void dfs(int pos)
//{
//	if (pos > n)
//	{
//		cout << path << endl;
//		return;
//	}
//	path += 'N';
//	dfs(pos + 1);
//	path.pop_back();
//	path += 'Y';
//	dfs(pos + 1);
//	path.pop_back();;
//
//}
//int main()
//{
//	cin >> n;
//	dfs(1);
//	return 0;
//}