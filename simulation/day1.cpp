#include <iostream>
#include <cstdio>
using namespace std;
int dx[] = { 0,1,0,-1 };
int dy[] = { 1,0,-1,0 };
int arr[13][13];
int main()
{
	int n;
	cin >> n;
	int x = 1;
	int y = 1;
	int cnt = 1;
	int pos = 0;
	while (cnt <= n * n)
	{
		arr[x][y] = cnt;
		int a = x + dx[pos];
		int b = y + dy[pos];
		if (a<1 || a>n || b<1 || b>n || arr[a][b] != 0)
		{
			pos = (pos + 1) % 4;
			a = x + dx[pos];
			b = y + dy[pos];
		}
		x = a; y = b;
		cnt++;
	}
	for (int i = 1; i <= n; i++)
	{
		for (int j = 1; j <= n; j++)
		{
			printf("%3d", arr[i][j]);
		}
		puts("");
	}
	return 0;
}




//
//#include <iostream>
//#include <cmath>
//using namespace std;
//int n;
//int main()
//{
//	cin >> n;
//
//	for (int i = n; i>=0; i--)
//	{
//		int a;
//		cin >> a;
//		if (a == 0)
//		{
//			continue;
//		}
//		if (a < 0)
//		{
//			cout << "-";
//		}
//		else 
//		{
//			if(i != n)
//			cout << "+";
//		}
//
//
//		a = abs(a);
//		if (a !=1||(a == 1 && i == 0))
//		{
//			cout << a;
//		}
//		if (i == 0)
//		{
//			continue;
//		}
//		else if (i == 1)
//		{
//			cout << 'x';
//		}
//		else
//		{
//			cout << "x^" << i;
//		}
//
//	}
//}
//int a[1000];
//int n;
//int get_rand(int left, int right)
//{
//	return a[rand() % (right - left + 1)+left];
//}
//void quick_sort(int left,int right)
//{
//	if (left >= right)
//	{
//		return;
//	}
//	int p = get_rand(left, right);
//	int l = left - 1;
//	int r = right + 1;
//	int i = left;
//	while (i < r)
//	{
//		if (a[i] < p)
//		{
//			swap(a[i++], a[++l]);
//		}
//		else if (a[i] == p)
//		{
//			i++;
//		}
//		else
//		{
//			swap(a[i], a[--r]);
//		}
//	}
//	quick_sort(left, l);
//	quick_sort(r, right);
//}
//int main()
//{
//	srand(time(0));
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//	}
//	quick_sort(1,n);
//	for (int i = 1; i <= n; i++)
//	{
//		cout << a[i]<<" ";
//	}
//
//
//	return 0;
//}
//typedef long long LL;
//LL n, c;
//const int N = 2e5 + 10;
//LL a[N];
//unordered_map <int, int>mp;
//int main()
//{
//	cin >> n >> c;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//		mp[a[i]]++;
//	}
//	LL ret = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		
//		ret += mp[a[i]+c];
//	}
//	cout << ret << endl;
//	return 0;
//}












//unordered_map <string, set<int>>mp;
//int main()
//{
//	int n;
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		int l;
//		cin >> l;
//		while (l--)
//		{
//			string s;
//			cin >> s;
//			mp[s].insert(i);
//
//
//		}
//	}
//
//
//	int m;
//	cin >> m;
//	while (m--)
//	{
//		string s;
//		cin >> s;
//		for (auto i : mp[s])
//		{
//			cout << i<<" ";
//		}
//		cout << endl;
//	}
//
//	return 0;
//}
//int t;
//int main()
//{
//	int T;
//	scanf("%d",&T);
//	while (T--)
//	{
//		int n;
//		unordered_set <int>mp;
//		cin >> n;
//		for (int i = 1; i <= n; i++)
//		{
//			int x;
//			scanf("%d", &x);
//			if (mp.count(x) == 0)
//			{
//				printf("%d ", x);
//				mp.insert(x);
//			}
//
//		}
//		printf("\n");
//	}
//	return 0;
//}
