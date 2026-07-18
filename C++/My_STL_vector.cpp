#include<iostream>
#include<string>
#include<cassert>
#include<cstdio>
using namespace std;
namespace bit
{

    template<class T>
    class vector
    {
    public:
        typedef T* iterator;

        typedef const T* const_iterator;

        iterator begin()
        {
            return _start;
        }

        iterator end()
        {
            return _finish;
        }

        const_iterator cbegin()const
        {
            return _start;
        }

        const_iterator cend() const
        {
            return _finish;
        }
            // construct and destroy
        vector()
            :_start(nullptr)
            ,_finish(nullptr)
            ,_endOfStorage(nullptr)
        {

        }
        vector(int n, const T& value = T())
        {
            _start = new T[n];
            for (size_t i = 0; i < n; i++)
            {
                _start[i] = value;
            }
            _finish = _start + n;
            _endOfStorage = _start + n;
        }

        template<class InputIterator>

        vector(InputIterator first, InputIterator last)
        {
            _start = nullptr;
            _finish = nullptr;
            _endOfStorage = nullptr;
            while (first != last)
            {
                push_back(*first);
                first++;
            }
        }

        vector(const vector<T>& v)
        {
            _start = nullptr;
            _finish = nullptr;
            _endOfStorage = nullptr;
            reserve(v.capacity());
            for (auto e : v)
            {
                push_back(e);
            }
        }

        vector<T>& operator= (vector<T> v)
        {
            swap(v);
            return *this;
        }

        ~vector()
        {
            delete[] _start;
            _start = nullptr;
            _finish = nullptr;
            _endOfStorage = nullptr;
        }

            // capacity

        size_t size() const
        {
            return _finish-_start;
        }

        size_t capacity() const
        {
            return _endOfStorage - _start;
        }

        void reserve(size_t n)
        {
            if (n <= capacity())
            {
                return;
            }
            size_t oldsize = size();
            iterator tmp = new T[n];
            for (size_t i = 0; i < oldsize; i++)
            {
                tmp[i] = _start[i];
            }
            delete[] _start;
            _start = tmp;
            _finish = _start + oldsize;
            _endOfStorage = _start + n;
        }

        void resize(size_t n, const T& value = T())
        {
            if (n < size())
            {
                _finish = _start + n;
            }
            else
            {
                reserve(n);
                while (size() < n)
                {
                    *_finish = value;
                    _finish++;
                }
            }
        }

        T& operator[](size_t pos)
        {
            assert(pos < size());
            return *(_start + pos);
        }

        const T& operator[](size_t pos)const
        {
            assert(pos < size());
            return *(_start + pos);
        }


        void push_back(const T& x)
        {
            if (_finish == _endOfStorage)
            {
                int new_capactiy = capacity() == 0 ? 4 : capacity() * 2;
                reserve(new_capactiy);
            }
            *_finish = x;
            _finish++;
        }

        void pop_back()
        {
            assert(size() > 0);
            _finish--;
        }

        void swap(vector<T>& v)
        {
            if ((*this) != v)
            {
                std::swap(_start, v._start);
                std::swap(_finish, v._finish);
                std::swap(_endOfStorage, v._endOfStorage);
            }
        }

        iterator insert(iterator pos, const T& x)
        {
            assert(pos >= _start && pos <= _finish);
            if (_finish == _endOfStorage)
            {
                size_t offset = pos - _start;
                reserve(capacity() == 0 ? 4 : capacity() * 2);
                pos = _start + offset;
            }
            iterator end = _finish;
            while (end != pos)
            {
                *end = *(end - 1);
                end--;

            }
            *pos = x;
            _finish++;
            return pos;
        }

        iterator erase(iterator pos)
        {
            assert(pos >= _start && pos <= _finish);
            iterator cur = pos;
            while (cur + 1 != _finish)
            {
                *cur = *(cur + 1);
                cur++;
            }
            _finish--;
            return pos;
        }

    private:
        iterator _start; // 指向数据块的开始
        iterator _finish; // 指向有效数据的尾
        iterator _endOfStorage; // 指向存储容量的尾
    };

}
int main()
{
    bit::vector<int>a;
    a.push_back(1);
    return 0;
}