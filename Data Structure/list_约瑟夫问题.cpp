#include <iostream>
const int N = 1e5 + 10;
int  e[N],ne[N],pre[N],h=0,id = 0;
using namespace std;
bool st[N];
int main()
{
	int n, m;
	cin >> n >> m;
	for (int i = 1; i < n; i++)
	{
		ne[i] = i + 1;
	}
	ne[n] = 1;
	int t = n;
	for (int i = 1; i <= n; i++)
	{
		for (int j = 1; j < m; j++)
		{
			t = ne[t];
		}
		cout << ne[t]<<" ";
		ne[t]  = ne[ne[t]];
	}

	return 0;
}