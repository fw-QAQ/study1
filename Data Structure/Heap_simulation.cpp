#include <iostream>
#include <queue>
#include <algorithm>
using namespace std;
const int N = 1e6 + 10;
int heap[N];
int n;
void up(int u)
{
	int f = u / 2;
	while (u > 1)
	{
		if (heap[f] < heap[u])
			swap(heap[f], heap[u]);
		else
			break;
		u = f;
        f = u / 2;
	}
}
void down(int f)
{
	int l = f * 2, r = f * 2 + 1;
	int child = l;
	while (child <= n)
	{
		if (r <= n && heap[r] > heap[l])
			child = r;
		if (heap[child] > heap[f])
		{
			swap(heap[child], heap[f]);
			f = child;
			child = f * 2;
		}
		else
			return;
	}

}
void pop()
{
	swap(heap[1], heap[n]);
	n--;
	down(1);
}
int top()
{
	return heap[1];
}
int size()
{
	return n;
}
int main()
{
	cin >> n;
	for (int i = 1; i <= n; i++)
	{
		cin >> heap[i];
		up(i);
	}
	return 0;
} 