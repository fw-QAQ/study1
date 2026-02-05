    #include <iostream>
    #include <list>
    using namespace std;
    const int N = 1e5 + 10;
    int e[N], ne[N],pre[N], h = 0, id = 0;
    int map[N];
    int  find(int x)
    {

        return map[x];
    }
    void push_front(int x)
    {
        id++;
        e[id] = x;
        ne[id] = ne[h];
        pre[id] = h;
        pre[ne[h]]= id;
        ne[h] = id;
        map[x] = id;
    }
    void insert_back(int p, int x)
    {
        id++;
        e[id] = x;
        ne[id] = ne[p];
        pre[id] = p;
        pre[ne[p]] = id;
        ne[p] = id;
        map[x] = id;


    }
    void insert_front(int p, int x)
    {
        id++;
        e[id] = x;
        ne[id] = p;
        pre[id] = pre[p];
        ne[pre[id]] = id;
        pre[p] = id;
        map[x] = id;

    }
    void erase(int p)
    {
        map[e[p]] = 0;
        ne[pre[p]] = ne[p];
        pre[ne[p]] = pre[p];
    }
    void print()
    {
        for (int i = ne[h]; i > 0; i = ne[i])
        {
            cout << e[i] << " ";
        }
        cout << endl;
    }
    int main() {
        push_front(1);
        push_front(2);
        push_front(4);
        print();
        cout << find(3)<< endl;
        insert_back(2, 3);
        print();
        insert_front(1, 10);
        print();
        return 0;
    }