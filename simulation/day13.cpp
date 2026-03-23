#include<iostream>
#include<algorithm>
#include<unordered_map>
using namespace std;

const int N = 1010;
int n, m;
int  a[N], b[N];

int pos;
int disc[4 * N];

int w[N * 4];
bool st[N * 4];
unordered_map<int, int>id;
int main()
{
	cin >> n >> m;
	for (int i = 1; i <= m; i++)
	{
		cin >> a[i] >> b[i];
		disc[++pos] = a[i];
		disc[++pos] = a[i] + 1;
		disc[++pos] = b[i];
		disc[++pos] = b[i] + 1;
	}
	sort(disc + 1, disc + 1 + pos);
	pos = unique(disc + 1, disc + 1 + pos) - (disc + 1);
	for (int i = 1; i <= pos; i++)
	{
		int x = disc[i];
		id[x] = i;
	}
	for (int i = 1; i <= m; i++)
	{
		int l = id[a[i]], r = id[b[i]];
		for (int j = l; j <= r; j++)
		{
			w[j] = i;
		}
	}
	int ret = 0;
	for (int i = 1; i <= pos; i++)
	{
		int  x = w[i];
		if (!x || st[x])
		{
			continue;
		}
		ret++;
		st[x] = true;
	}
	cout << ret << endl;

	return 0;
}
//int n;
//const int N = 2e4 + 10;
//unordered_map<int, int>id;
//int a[N],b[N], disc[N * 2];
//int pos;
//int f[N * 2];
//int main()
//{
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i]>> b[i] ;
//		disc[++pos] = a[i];
//		disc[++pos] = b[i];
//	}
//	sort(disc + 1, disc + 1 + pos);
//	pos = unique(disc + 1, disc + 1 + pos) - (disc + 1);//去重
//
//	for (int i = 1; i <= pos; i++)
//	{
//		int x = disc[i];
//		id[x] = i;//这里x代表映射之前的数值，cnt代表映射之后的数值
//	}
//	for (int i = 1; i <= n; i++)
//	{
//		int l = id[a[i]], r = id[b[i]];
//		f[l]++;
//		f[r]--;//构建差分数组
//	}
//	//还原出差分数组
//	for (int i = 1; i <=pos; i++)
//	{
//		f[i] += f[i - 1];
//	}
//	int ret = 0;
//	for (int i = 1; i <= pos; i++)
//	{
//		int j = i;
//		while (j <= pos && f[j] > 0)
//		{
//			j++;
//		}
//		ret += disc[j] - disc[i];
//		i = j;
//	}
//	cout << ret << endl;
//	return 0;
//}
//模板
//#include <iostream>
//#include<algorithm>
//using namespace std;
//const int N = 1e5 + 10;
//int n;
//int a[N];
//int pos;
//int disc[N];
//int find(int x)
//{
//	int left = 0;
//	int right = pos;
//	while (left < right)
//	{
//		int mid = (left + right) / 2;
//		if (disc[mid] <= x)
//		{
//			left = mid + 1;
//		}
//		else
//		{
//			right = mid;
//		}
//	}
//	return left;
//}
//int main()
//{
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//		disc[++pos] = a[i];
//	}
//	sort(disc + 1, disc + 1 + pos);
//	pos = unique(disc + 1, disc + 1 + pos) - (disc + 1);
//	for (int i = 1; i <= n; i++)
//	{
//		cout << a[i] << "离散化之后：" << find(a[i]) << endl;
//	}
//	return 0;
//}
//哈希表去重
//#include <iostream>
//#include<algorithm>
//#include<unordered_map>
//using namespace std;
//const int N = 1e5 + 10;
//int n;
//int a[N];
//int pos;
//int disc[N];
//unordered_map<int, int>id;
//int main()
//{
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//		disc[++pos] = a[i];
//	}
//	sort(disc + 1, disc + 1 + pos);
//	int cnt = 1;
//	for (int i = 1; i <= pos; i++)
//	{
//		int x = disc[i];
//		if (id.count(x))
//		{
//			continue;
//		}
//		cnt++;
//		id[x] = cnt;
//	}
//	
//	for (int i = 1; i <= n; i++)
//	{
//		cout << a[i] << "离散化之后：" << id[a[i]] << endl;
//	}
//	return 0;
//}