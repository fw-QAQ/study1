#include<iostream>
#include<cassert>
#include<deque>
using namespace std;
namespace bit
{
    template<class T, class Con = deque<T>>
    class stack
    {
    public:

        stack() = default;

        void push(const T& x)
        {
            _c.push_back(x);
        }

        void pop()
        {
            assert(!_c.empty());
            _c.pop_back();
        }

        T& top()
        {
            return _c.back();
        }

        const T& top()const
        {
            
            return _c.back();
            
        }

        size_t size()const
        {
            return _c.size();
        }

        bool empty()const
        {
            return _c.empty();
        }

    private:
        Con _c;
    };



    template<class T, class Con = deque<T>>

    class queue

    {

    public:

        queue() = default;

        void push(const T& x)
        {
            _c.push_back(x);
        }

        void pop()
        {
            _c.pop_front();
        }

        T& back()
        {
            return _c.back();
        }

        const T& back()const
        {
            return _c.back();
        }
        T& front()
        {
            return _c.front();
        }

        const T& front()const
        {
            return _c.front();
        }

        size_t size()const
        {
            return _c.size();
        }
        bool empty()const
        {
            return _c.empty();
        }

    private:

        Con _c;

    };
};
int main()
{
    bit::stack<int>a;
    bit::queue<int>b;
    return 0;
}