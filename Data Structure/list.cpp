    #include <iostream>
#include <list>
    using namespace std;
    const int N = 1e5 + 10;
    int e[N], ne[N], h = 0, id = 0;
    void push_front(int x)
    {

        id++;
        e[id] = x;
        ne[id] = ne[h];
        ne[h] = id;
    }
    void print()
    {
        for (int i = ne[h]; i > 0; i = ne[i])
        {
            cout << e[i] << " ";
        }
        cout << endl;
    }
    int find(int x)
    {
        for (int i = ne[h]; i > 0; i = ne[i])
        {
            if (x == e[i])
            {   
                return i;
            }
        }
        return 0;
    }
    void  insert(int p ,int x)
    {
        id++;
        e[id] = x;
        ne[id] = ne[p];
        ne[p] = id;
    }
    void erase(int p)
    {
        if (ne[p])
            ne[p] = ne[ne[p]];
    }
    int main() {
        for (int i = 1; i < 10; i++)
        {
            push_front(i);
        }
        print();
        insert(4, 6);
        print();
        erase(3);
        print();
        cout << find(2);
    }