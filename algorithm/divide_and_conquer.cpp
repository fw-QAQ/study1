#include <iostream>
using namespace std;
int k, x, y;
void dfs(int a, int b, int len, int x, int y)
{
	if (len == 1)
	{
		return;
	}
	len /= 2;
	if (x < a + len && y < b + len)
	{
		cout << a + len << " " << b + len << " " << 1 << endl;
		dfs(a, b, len, x, y);
		dfs(a, b + len, len, a + len - 1, b + len);
		dfs(a + len, b, len, a + len, b + len - 1);
		dfs(a + len, b + len, len, a + len, b + len);
	}
	else if (x >= a + len && y >= b + len)
	{
		cout << a + len - 1<< " " << b + len -1<< " " << 4 << endl;
		dfs(a, b, len, a + len - 1,b + len - 1);
		dfs(a, b + len, len, a + len - 1, b + len);
		dfs(a + len, b, len, a + len, b + len - 1);
		dfs(a + len, b + len, len, x, y);
	}
	else if (x >= a + len )
	{
		cout << a + len - 1 << " " << b + len  << " " << 3<< endl;
		dfs(a, b, len, a + len - 1, b + len - 1);
		dfs(a, b + len, len, a + len - 1, b + len);
		dfs(a + len, b, len, x, y);
		dfs(a + len, b + len, len, a + len, b + len);
	}
	else
	{
		cout << a + len<< " " << b + len - 1 << " " << 2<< endl;
		dfs(a, b, len, a + len - 1, b + len - 1);
		dfs(a, b + len, len, x,y);
		dfs(a + len, b, len, a + len, b + len - 1);
		dfs(a + len, b + len, len, a + len, b + len);
	}
}
int main()
{
	cin >> k >> x >> y;
	k = (1 << k);
	dfs(1, 1, k, x, y);

	return 0;
}
//const int N = 2e5 + 10;
//int n;
//int a[N];
//int dfs(int left, int right)
//{
//	if (left == right)
//	{
//		return a[right];
//	}
//	int mid = (left + right) / 2;
//	int a1 = dfs(left, mid);
//	int b = dfs(mid + 1, right);
//	int ret = max(a1, b);
//	int sum = a[mid], lmax = a[mid];
//	for (int i = mid - 1; i >= left; i++)
//	{
//		sum += a[i];
//		lmax = max(lmax, sum);
//	}
//	sum = a[mid + 1]; int rmax = a[mid + 1];
//	for (int i = mid + 2; i <= right; i--)
//	{
//		sum += a[i];
//		lmax = max(rmax, sum);
//	}
//	ret = max(ret, lmax + rmax);
//	return ret;
//}
//int main()
//{
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//	}
//	cout << dfs(1, n);
//	
//	return 0;
//}


//#define _CRT_SECURE_NO_WARNINGS
//#include<iostream>
//#include<algorithm>
//#include<ctime>
//using namespace std;
//const int N = 5e6 + 10;
//int n;
//int a[N];
//int k;
//int get_random(int left, int right)
//{
//	return a[rand() % (right - left + 1) + left];
//}
//int quick_select(int left, int right, int k)
//{
//	if (left >= right)
//	{
//		return a[left];
//	}
//	int p = get_random(left, right);
//	int l = left - 1, i = left, r = right + 1 ;
//	while (i < r)
//	{
//		if (a[i] < p)
//		{
//			swap(a[++l], a[i++]);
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
//	int a = l - left + 1;
//	int b = r - l - 1;
//	int c = right - r + 1;
//	if (k <= a)
//	{
//		return quick_select(left, l, k);
//	}
//	else if (k <=a + b)
//	{
//		return p;
//	}
//	else
//	{
//		k = k - a - b;
//		return quick_select(r, right, k);
//	}
//}
//int main()
//{
//	srand(time(0));
//	scanf("%d%d,", &n, &k);
//	k++; 
//	for (int i = 1; i <= n; i++)
//	{
//		scanf("%d",&a[i]);
//	}
//	printf("%d\n",quick_select(1, n, k));
//
//	return 0;
//}
//const int N = 5e5 + 10;
//int n;
//int a[N];
//int tmp[N];
//typedef long long LL;
//LL merge(int left, int right)
//{
//	if (left >= right)
//	{
//		return 0;;
//	}
//	LL ret = 0;
//	int mid = (left + right) / 2;
//	ret +=merge(left, mid);
//	ret +=merge(mid + 1, right);
//	int cur1 = left;
//	int cur2 = mid + 1;
//	int i = left;
//	while (cur1 <= mid && cur2 <= right)
//	{
//		if (a[cur1] <= a[cur2])
//		{
//			tmp[i++] = a[cur1++];
//		}
//		else
//		{
//			ret += mid - cur1+ 1;
//			tmp[i++] = a[cur2++];
//		}
//	}
//	while (cur1 <= mid)
//	{
//		tmp[i++] = a[cur1++];
//	}
//	while (cur2 <= right)
//	{
//		tmp[i++] = a[cur2++];
//	}
//	for (int j = left; j <= right; j++)
//	{
//		a[j] = tmp[j];
//	}
//	return ret;
//}
//int main()
//{
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//	}
//	cout << merge(1, n) << endl;
//
//	return  0;
//}   