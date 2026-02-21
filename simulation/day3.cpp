#include <iostream>
#include <vector>
//using namespace std;
//class Solution {
//public:
//    vector<vector<int>> subsets(vector<int>& nums)
//    {
//        vector<vector<int>> ret;
//        int n = nums.size();
//        for (int st = 0; st < (1 << n); st++)
//        {
//            vector<int>tmp;
//            for (int i = 0; i < n; i++)
//            {
//                if ((st >> i) & 1)
//                {
//                    tmp.push_back(nums[i]);
//                }
//                ret.push_back(tmp);
//            }
//        }
//        return ret;
//    }
//};
//const int N = 10010;
//int a[N], b[N];
//int n;
//int check1()
//{
//    a[1] = 0;
//	for (int i = 2; i <= n; i++)
//	{
//		a[i] = b[i - 1] - a[i - 1] - a[i - 2];
//		if (a[i]<0||a[i]>1)
//		{
//			return 0;
//		}
//	}
//	if (a[n + 1] == 0)
//	{
//		return 1;
//	}
//	else
//	{
//		return 0;
//	}
//}
//int check2()
//{
//	a[1] = 1;
//	for (int i = 2; i <= n; i++)
//	{
//		a[i] = b[i - 1] - a[i - 1] - a[i - 2];
//		if (a[i] < 0 || a[i]>1)
//		{
//			return 0;
//		}
//	}
//	if (a[n + 1] == 0)
//	{
//		return 1;
//	}
//	else
//	{
//		return 0;
//	}
//}
//int main()
//{
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> b[i];
//	}
//	int ret = check1();
//	ret += check2();
//	cout << ret;
//	return 0;
//}
//const int N = 1e4 + 10;
//int x, y;
//int day[] = { 0,31,29,31,30,31,30,31,31,30,31,30,31 };
//int main()
//{
//	cin >> x >> y;
//	int ret = 0;
//	for (int i = 1; i <= 12; i++)
//	{
//		for (int j = 1; j <= day[i]; j++)
//		{
//			int k = (j % 10) * 1000 + (j / 10 )* 100 + (i % 10) * 10 + i / 10;
//			int num = k * 10000 + i * 100 + j;
//			if (x <= num && y >= num)
//			{
//				ret++;
//			}
//		}
//	 }
//
//	cout << ret << endl;
//	return 0;
//}
//int n;
//int a[N], b[N], g[N], k[N];
//int x, y;
//int find(int x,int y)
//{
//	int ans = 0;
//	for (int i = n; i >=1; i--)
//	{
//		if (a[i] <= x && x <= a[i] + g[i] && b[i] <= y && y <= b[i] + k[i])
//		{
//			ans = i;
//			return ans;
//		}
//	}
//	return -1;
//}
//int main()
//{
//	cin >> n;
//	for (int i = 1; i <= n; i++)
//	{
//		cin >> a[i] >> b[i] >> g[i] >> k[i];
//	}
//	cin >> x >> y;
//	cout << find(x,y) << endl;
//
//
//	return 0;
//}
//long long a[N], c[N];
//int la, lc;
//int main()
//{
//	string x;
//	long long b;
//	cin >> x >>b;
//	la = x.size();
//	lc = la;
//	for (int i = 0; i < la; i++)
//	{
//		a[la - 1 - i] = x[i] - '0';
//	}
//
//	for (int i = la - 1; i >=0; i--)
//	{
//		if (i > 0)
//		{
//			a[i - 1] += (a[i] % b) * 10;
//			c[i] = a[i] / b;
//		}
//		else
//		{
//			c[i] = a[i] / b;
//	     }
//	}
//	while (lc > 1 && c[lc - 1] == 0)
//	{
//		lc--;
//	}
//	for (int i = lc - 1; i >= 0; i--)
//	{
//		cout << c[i];
//	}
//	return 0;
//}
//int main()
//{
//	string x, y;
//	cin >> x >> y;
//	la = x. size();
//	lb = y.size();
//	lc = la + lb;
//	for (int i = 0; i < la; i++)
//	{
//		a[i] = x[la - 1 - i] - '0';
//	}
//	for (int i = 0; i < lb; i++)
//	{
//		b[i] = y[lb - 1 - i] - '0';
//	}
//	for (int i = 0; i < la; i++)
//	{
//		for (int j = 0; j < lb; j++)
//		{
//			c[i+j] += a[i] * b[j];
//		}
//	}
//	for(int i = 0; i<lc;i++)
//	{
//		c[i + 1] += c[i] / 10;
//		c[i] %= 10;
//	}
//	if (c[lc])
//	{
//		lc++;
//	}
//	while (lc > 1 && c[lc - 1] == 0)
//	{
//	   lc--;
//	}
//	for (int i = lc - 1; i >= 0; i--)
//	{
//		cout << c[i];
//	}
//	
//	return 0;
//}

//bool cmp(string &x, string &y)
//{
//	if (x.size() != y.size())
//	{
//		return x.size() < y.size();
//	}
//	else
//	{
//		return x < y;
//	}
//}
//void sub(int c[], int a[], int b[])
//{
//	for (int i = 0; i < lc; i++)
//	{
//		c[i] += a[i] - b[i];
//		if (c[i] < 0)
//		{
//			c[i] += 10;
//			c[i + 1]--;
//		}
//	}
//	while (lc > 1 && c[lc - 1] == 0)
//	{
//		lc--;
//	}
//
//}
//int main()
//{
//	string x, y;
//	cin >> x >> y;
//	if (cmp(x, y))
//	{
//		swap(x, y);
//		cout << '-';
//	}
//	la = x. size();
//	lb = y.size();
//	lc = max(la,lb);
//	for (int i = 0; i < la; i++)
//	{
//		a[i] = x[la - 1 - i] - '0';
//	}
//	for (int i = 0; i < lb; i++)
//	{
//		b[i] = y[lb - 1 - i] - '0';
//	}
//	sub(c, a, b);
//	for (int i = lc - 1; i >= 0; i--)
//	{
//		cout << c[i];
//	}
//	return 0;
//}
//const int N = 1e6 + 10;
//int a[N], b[N], c[N];
//int la, lb, lc;
//int main()
//{
//	string x, y;
//	cin >> x >> y;
//	la = x. size();
//	lb = y.size();
//	lc = max(la,lb);
//	for (int i = 0; i < la; i++)
//	{
//		a[i] = x[la - 1 - i] - '0';
//	}
//	for (int i = 0; i < lb; i++)
//	{
//		b[i] = y[lb - 1 - i] - '0';
//	}
//	for(int i = 0; i < lc; i++)
//	{
//		c[i] += a[i] + b[i];
//		if (c[i] >= 10)
//		{
//			c[i] %= 10;
//			c[i + 1]++;
//		}
//	}
//	if (c[lc] > 0)
//	{
//		lc++;
//	}
//	for (int i = lc - 1; i >= 0; i--)
//	{
//		cout << c[i];
//	}
//	return 0;
//}
//int p1,p2,p3,n;
//string s;
//string ret;
//
//int main()
//{
//	cin >> p1 >> p2 >> p3>>s;
//	n = s.size();
//	for (int i = 0; i < n ; i++)
//	{
//		char ch = s[i];
//		if (s[i] != '-'||i == 0||i == n-1)
//		{
//			ret += ch;
//		}
//		else 
//		{
//			if (s[i + 1] - s[i-1] > 0)
//			{
//				string t;
//				for (int j = s[i-1] + 1; j < s[i + 1]; j++)
//				{
//					char temp = j;
//					if (p1 == 2 && temp >= 'a' && temp <= 'z')
//					{
//						temp -= 32;
//					}
//					else if(p1 == 3)
//					{
//						temp = '*';
//					}
//					for (int k = 0; k < p2; k++)
//					{
//						t += temp;
//					}
//				}
//				if (p3 == 2)
//				{
//					reverse(t.begin(), t.end());
//				}
//				ret += t;
//			}
//			else
//			{
//				ret += ch;
//			}
//		}
//		
//	}
//	cout << ret << endl;
//	return 0;
//}
