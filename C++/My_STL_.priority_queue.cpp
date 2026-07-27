#include<iostream>
#include<cassert>
#include<queue>
using namespace std;
namespace bit

{

#include<vector>

#include<functional>

    template <class T, class Container = vector<T>, class Compare = less<T> >
    class priority_queue
    {

    public:

        priority_queue() = default;

        template <class InputIterator>
        priority_queue(InputIterator first, InputIterator last)
        {
            while (first != last)
            {
                T a = *first;
                first++;
                c.push_back(a);
                AdjustUp();
            }
        }
        void AdjustUp()
        {
            int children = c.size() - 1;
            if (children <= 0)
            {
                return;
            }
            int parent = (children - 1) / 2;
            while (children > 0)
            {
                if (comp(c[children], c[parent]))
                {
                    swap(c[children], c[parent]);
                }
                children = parent;
                parent = (children - 1) / 2;
            }
        }
        void AdjustDown()
        {
            int parent = 0;

            int child = parent * 2 + 1;


            while (child < c.size())
            {

                if (child + 1 < c.size()&& comp(c[child + 1], c[child]))
                {
                    child++;
                }

                if (comp(c[child], c[parent]))
                {
                    swap(c[child], c[parent]);

                    parent = child;

                    child = parent * 2 + 1;
                }
                else
                {
                    break;
                }
            }
        }
        bool empty() const
        {
            return c.empty();
        }

        size_t size() const
        {
            return c.size();
        }

        const T& top() const
        {
            return c[0];
        }

        void push(const T& x)
        {
            c.push_back(x);
            AdjustUp();
        }

        void pop()
        {
            swap(c[0], c[c.size() - 1]);
            c.pop_back();
            AdjustDown();
        }

    private:
        Container c;
        Compare comp;
    };
};