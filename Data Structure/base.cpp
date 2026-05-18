#define _CRT_SECURE_NO_WARNINGS 1
#include <iostream>
#include<algorithm>
using namespace std;
typedef long long LL;
LL qmul(LL a, LL b, LL p)
{
	LL sum = 0;
	while (b)
	{
		if (b & 1)
		{
			sum = (sum + a)%p;
		}
		a = (a + a) % p;
		b >>= 1;
	}
	return sum;
}
LL a, b, p;
int main()
{
	cin >> a >> b >> p;
	cout << qmul(a,b,p)<< endl;

	return 0;
}
//LL a, b, p;
//LL qpow(LL a, LL b, LL p)
//{
//	LL ret = 1;
//	while (b)
//	{
//		if (b & 1)
//		{
//			ret = ret * a % p;
//		}
//			a = a * a % p;
//			b >>= 1;
//	}
//	return ret;
//}
//
//int main()
//{
//	cin >> a >> b >> p;
//	printf("%lld^%lld mod %lld = %lld", a, b, p, qpow(a, b, p));
//
//	return 0;
//}
//const int N = 5e4 + 10;
//struct node 
//{
//	int x;
//	int y;
//	int z;
//	bool operator<(const node& a)const
//	{
//		return x > x.x;
//	}
//}a[N];
//int ret[N];
//bool cmp(node& x, node& y)
//{
//	return x.x< y.x;
//}
//int main()
//{
//	int n;
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i].x >> a[i].y;
//		a[i].x = i;
//	}
//	sort(a + 1, a + 1 + n, cmp);
//	int num = 1;
//	priority_queue<node>heap;
//	ret[a[1].z] = 1;
//	heap.push({ a[1].y,1 });
//	int tmp = 0;
//	int t = 0;
//	for (int i = 1; i <= n; i++)
//	{
//		int l = a[i].x;
//		int r = a[i].y;
//		if (l <= heap.top().x)
//		{
//			num++;
//			ret[a[i].z] = num;
//			heap.push({ r,num });
//		}
//		else
//		{
//			node t = heap.top();
//			heap.pop();
//			ret[a[i].z] = t.y;
//			heap.push({ r,t.y });
//		}
//	}
//	cout << num << endl;
//	for (int i = 1; i <= n; i++)
//		cout << ret[i] << endl;
//
//	return 0;
//}
