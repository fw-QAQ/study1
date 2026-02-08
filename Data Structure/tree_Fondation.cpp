#include <iostream>
const int N = 1e5 + 10;
using namespace std;
int h[N], e[N * 2], ne[N * 2]; 
int id;
int n;
void add(int x, int y)
{
    id++;
    e[id] = y;
    ne[id] = h[x];
    h[x] = id;
}

int main() {
    int a, b;
    cin >> n;
    for (int i = 1; i <= n; i++)
    {
        cin >> a >> b;
        add(a, b);
		add(b, a);
    }
    return 0;
} 