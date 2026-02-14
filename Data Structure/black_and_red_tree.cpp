#define _CRT_SECURE_NO_WARNINGS 1
#include <iostream>
#include <queue>
#include <cstring>
#include <set>
#include <cmath>
using namespace std;
typedef long long  LL;
const LL INF = 1e10 + 10;
int m;
set <LL>mp;
int main()
{
	cin >> m;
	mp.insert(INF);
	mp.insert(-INF);
	while (m--)
	{
		LL op, length;
		cin >> op >> length;
		if (op == 1)
		{
			if (mp.count(length) == 0)
			{
				mp.insert(length);
			}
			else
			{
				cout << "Already Exist" << endl;
			}
		}
		else if (op == 2)
		{
			if (mp.size() == 2)
			{
				cout << "Empty" << endl;
			}
			else
			{
				auto it = mp.lower_bound(length);

				auto temp = it;
				temp--;
				LL a = abs(*it - length);
				LL b = abs(*temp - length);
				if (a >= b)
				{
					cout << *temp << endl;
					mp.erase(temp);
				}
				else
				{
					cout << *it << endl;
					mp.erase(it);
				}

			}
		}

	}
	return 0;
}
//const int INF = 1e7;
//set <int>mp;
//int n;
//int main()
//{
//	cin >> n;
//	int ret;
//	cin >> ret;
//	mp.insert(ret);
//	mp.insert(INF);
//	mp.insert(-INF);
//	for (int i = 1; i < n; i++)
//	{
//		int x;
//		cin >> x;
//		auto it = mp.lower_bound(x);
//		auto temp = it;
//		temp--;
//		if (*it == x)
//		{
//			continue;
//		}
//		else
//		{
//			ret += min(abs(*it - x), abs(x - *temp));
//		}
//		mp.insert(x);
//
//	}
//	cout << ret << endl;
//	return 0;
//}



//int n,p;
//typedef long long LL;
//map <string, int>mp;
//bool check(char ch)
//{
//	if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9'))
//	{
//		return true;
//	}
//	else
//	{
//		return false;
//	}
//}
//int main()
//{
//	cin >> n >> p;
//	for (int i = 1; i <= n; i++)
//	{
//		string s;
//		int x;
//		cin >> s >> x;
//		mp[s] = x;
//
//	}
//
//	LL ret = 0;
//	char ch;
//	string s = "";
//	while (scanf("%c", &ch)!= EOF)
//	{
//		if (check(ch))
//		{
//			s += ch;
//		}
//		else
//		{
//			ret = (ret + mp[s]) % p;
//			s = "";
//		}
//		
//	}
//
//	cout << ret << endl;
//	return 0;
//
//}
//const int N = 23,INF = 0x3f3f3f3f;
//int h[N];
//void init()
//{
//	memset(h, 0x3f, sizeof(h));
//}
//int f(int x)
//{
//	int id = (x % N + N) % N;
//	while (h[id] != INF && h[id] != x)
//	{
//		id++;
//		if (id == N)
//		{
//			id = 0; 
//		}
//	}
//	return id;
//}
//void insert(int x)
//{
//	int idx = f(x);
//	h[idx] = x;
//}
//bool find(int x)
//{
//	int id = f(x);
//	return h[id] == x;
//}
//
//int main()
//{
//	init();
//
//
//
//
//	return 0;
//} 