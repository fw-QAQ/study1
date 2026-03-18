#define _CRT_SECURE_NO_WARNINGS 1
#include <iostream>
#include<algorithm>
using namespace std;
typedef long long LL;
const int N = 1e6 + 10;
int n;
struct node
{
	int l, r;
}a[N];
bool cmp(node& x, node& y)
{
	return x.l < y.l;
}
int main()
{
	cin >> n;
	for (int i = 1; i <=n; i++)
	{
		cin >> a[i].l >> a[i].r;
	}
	sort(a + 1, a + 1 + n, cmp);
	int ret = 1;
	int r = a[1].r;
	for (int i = 2; i <= n; i++)
	{
		int left = a[i].l, right = a[i].r;
		if (left < r)
		{
			r = min(r, right);
		}
		else
		{
			ret++;
			r = right;
		}
	}
	cout << ret << endl;
	return 0;
}
//const int N = 1e4 + 10;
//priority_queue<LL, vector<LL>, greater<LL>>heap;
//int main()
//{
//	LL n;
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		LL x;
//		cin >> x;
//		heap.push(x);
//	}
//	LL ret = 0;
//	while(heap.size()>1)
//	{
//		LL x = heap.top();
//		heap.pop();
//		LL y = heap.top();
//		heap.pop();
//		ret += (x + y);
//		heap.push(x + y);
//
//	}
//
//	cout << ret << endl;
//	return 0;
//}
