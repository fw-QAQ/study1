#include <iostream>
#include <algorithm>
using namespace std;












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
