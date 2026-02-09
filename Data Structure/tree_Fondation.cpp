#include <iostream>
#include <queue>
const int N = 1e5 + 10;
using namespace std;
int h[N], e[N * 2], ne[N * 2];
bool st[N];
int id;
int n;
void add(int x, int y)
{
    id++;
    e[id] = y;
    ne[id] = h[x];
    h[x] = id;
}
void dfs(int u)
{
    cout << u << " ";
    st[u] = true;
    for (int i = h[u]; i; i = ne[i])
    {
        int j = e[i];
        if (!st[j])
        {
            dfs(j);
        }
    }
}
void bfs()
{
    queue <int>q;
    q.push(1);
    st[1] = true;
    while (q.size())
    {
        int u = q.front();
        q.pop();
        cout << u << " ";
        for (int i = h[u]; i; i = ne[i])
        {

            int j = e[i];
            if (!st[j])
            {
                q.push(j);
                st[j] = true;
            }
        }

    }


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
    bfs();
    return 0;
}