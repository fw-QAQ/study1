#include<iostream>
#include<cassert>
#include <string.h>
#include<stdio.h>
using namespace std;
template<class T>
class SharedPtr
{
    typedef SharedPtr<T> SharedPtr;
    SharedPtr(T* ptr)
        : _ptr(ptr)
        , _count(new size_t(1))
    {

    }
    SharedPtr(const SharedPtr& sp)
        : _ptr(sp._ptr)
        , _count(sp._count)
    {
        ++(*_count);
    }
    void Release()
    {
        if (--(*_count) == 0)
        {
            delete _ptr;
            delete _count;
        }
    }
    ~SharedPtr()
    {
        Release();
    }
    SharedPtr& operator=(const SharedPtr& p)
    {
        if (&p != this)
        {
            Release();
            _ptr = p._ptr;
            _count = p._count;
            ++(*_count);
        }

        return *this;
    }
    T& operator*()
    {
        return *_ptr;
    }
    T* operator->()
    {
        return _ptr;
    }
    size_t use_count() const
    {
        return *_count;
    }
private:
    T* _ptr;
    size_t* _count;
};