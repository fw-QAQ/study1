#define _CRT_SECURE_NO_WARNINGS 1
#include <iostream>
#include<unordered_map>
using namespace std;
 

//const int  N = 1e6 + 10,M = 2e3 + 10;
//int mp[N];
//int a[N];
//int main()
//{
//	int n, m;
//	cin >> n >> m;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i];
//	}
//	int left = 1, right = 1,ret = n,kind = 0,begin = 1;
//	while (right <= n)
//	{
//		if (mp[a[right]] == 0)
//		{
//			kind++;
//		}
//		mp[a[right]]++;
//		while (kind == m)
//		{
//			int len = right - left + 1;
//			if (ret > len)
//			{
//				ret = len;
//				begin = left;
//			}
//			if (mp[a[left]]-- == 1)
//			{
//				kind--;
//			}
//			left++;
//		}
//		
//		right++;
//	}
//	cout << begin << " " << begin + ret - 1;
//}
//const int N = 1010;
//int n;
//int a[N];
//unordered_map<int, int>mp;
//int main()
//{
//	cin >> n;
//	for (int i = 1; i<= n; n++)
//	{
//		cin >> a[i];
//	}
//	int right = 1, left = 1,ret = 0;
//	while (right <= n)
//	{
//		mp[a[right]]++;
//		while (mp[a[right]] > 1)
//		{
//			mp[a[left]]--;
//		}
//		ret = max(ret, right - left + 1);
//		right++;
//	}
//	cout << ret << endl;
//	return 0;
//}


//int main()
//{
//	int n,m;
//	cin >> n >>m;
//	while(m--)
//	{
//		int x1, y1, x2, y2;
//		cin >> x1 >> y1 >> x2 >> y2;
//		arr1[x1][y1] += 1;
//		arr1[x1][y2 + 1] -= 1;
//		arr1[x2 + 1][y1] -= 1;
//		arr1[x2 + 1][y2 + 1] += 1;
//	}
//	for (int i = 1; i <= n; i++)
//	{
//		for (int j = 1; j <= n; j++)
//		{
//			arr1[i][j] = arr1[i - 1][j] + arr1[i][j - 1] + arr1[i][j] - arr1[i - 1][j - 1];
//			cout << arr1[i][j] << " ";
//		}
//		cout << endl;
//	}
//	return 0;
//}

