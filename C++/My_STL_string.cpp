#include<iostream>
#include<string>
#include<cassert>
#include<cstdio>
using namespace std;
namespace bit
{
    class string
    {
        friend istream& operator>>(istream& _cin, bit::string& s)
        {
            
        }
    public:
        typedef char* iterator;
    public:
        string(const char* str = "")
        {
            if (nullptr == str)
            {
                assert(false);
                return;
            }
            _str = new char[strlen(str) + 1];
            strcpy(_str, str);
        }
        string(const string& s)
            : _str(nullptr) 
            , _size(0)
            , _capacity(0)
        {
            string strTmp(s._str);       
            std::swap(_str,strTmp._str);     
        }
        string& operator=(string& s)
        {
            swap(s);
            return *this;
        }
        ~string()
        {
            if (nullptr != _str)
            {
                _capacity = 0;
                _size = 0;
                delete[] _str;
                _str = nullptr;
            }
        }
            //////////////////////////////////////////////////////////////

            // iterator

        iterator begin()
        {
            return _str;
        }

        iterator end()
        {
            return _str + _size;
        }


            /////////////////////////////////////////////////////////////

            // modify

        void push_back(char c)
        {
            if (_size == _capacity)
            {
                size_t New_capacity = _capacity == 0 ? 4 : _capacity * 2;
                reserve(New_capacity);
            }
            _str[_size] = c;
            _str[++_size] = '\0';
        }
        string& operator+=(char c)
        {
            push_back(c);
            return *this;
        }
        void append(const char* str)
        {
            assert(str);
            size_t len = strlen(str);
            if (_size + len > _capacity)
            {
                reserve(_size + len);
            }
            strcpy(_str + _size, str);
            _size += len;
        }
        string& operator+=(const char* str)
        {
            append(str);
            return *this;
        }
        void clear()
        {
            _size = 0;
            _str[0] = '\0';
        }
        void swap(string& s)
        {
            std::swap(_str, s._str);
            std::swap(_size, s._size);
            std::swap(_capacity, s._capacity);
        }
        const char* c_str()const
        {
            return _str;
        }
        /////////////////////////////////////////////////////////////
        // capacity
        size_t size()const
        {
            return _size;
        }
        size_t capacity()const
        {
            return _capacity;
        }
        bool empty()const
        {
            return _size == 0;
        }
        void resize(size_t n, char c = '\0')
        {
            if (n <= _size)
            {
                _size = n;
                _str[_size] = '\0';
            }
        }
        void reserve(size_t n)
        {
            if (n <= _capacity)
                return;
            char* tmp = new char[n + 1];
            strcpy(tmp, _str);
            delete[] _str;
            _str = tmp;
            _capacity = n;
        }
        /////////////////////////////////////////////////////////////

        // access

        char& operator[](size_t index)
        {
            assert(index < _size);
            return _str[index];
        }
        const char& operator[](size_t index)const
        {
                assert(index < _size);
                return _str[index];
        }
        /////////////////////////////////////////////////////////////

        //relational operators

        bool operator<(const string& s)const
        {
            return strcmp(_str, s._str) < 0;
        }

        bool operator<=(const string& s)const
        {
            return !((*this) > s);
        }
        bool operator>(const string& s)const
        {
            return s<(*this) ;
        }

        bool operator>=(const string& s)const
        {
            return !(*this < s);
        }

        bool operator==(const string& s)const
        {
            return strcmp(_str, s._str) == 0;
        }

        bool operator!=(const string& s)const
        {
            return (*this) != s;
        }

        // 返回c在string中第一次出现的位置
        size_t find(char c, size_t pos = 0) const
        {
            while (pos < _size)
            {
                if (_str[pos] == c)
                {
                    return pos;
                }
                pos++;
            }
            return false;
        }
        // 返回子串s在string中第一次出现的位置

        size_t find(
            const char* s,
            size_t pos
        )const
        {
            assert(s);
            size_t len = strlen(s);
            if (len == 0)
                return pos;
            for (size_t i = pos; i <= _size - len; i++)
            {

                size_t j = 0;


                while (
                    j < len &&
                    _str[i + j] == s[j]
                    )
                {
                    j++;
                }
                if (j == len)
                {
                    return i;
                }

            }
            return -1;
        }

        // 在pos位置上插入字符c/字符串str，并返回该字符的位置

        string& insert(size_t pos, char c)
        {
            assert(pos <= _size);
            reserve(_size + 1);
            for (size_t i = _size + 1; i > pos; i--)
            {
                _str[i] = _str[i - 1];
            }
            _str[pos] = c;
            _size++;
            return *this;
        }

        string& insert(size_t pos, const char* str)
        {
            assert(pos <= _size);
            size_t len = strlen(str);
            reserve(_size + len);
            memmove(
                _str + pos + len,
                _str + pos,
                _size - pos + 1
            );
            memcpy(
                _str + pos,
                str,
                len
            );
            _size += len;
            return *this;
        }



        // 删除pos位置上的元素，并返回该元素的下一个位置

        string& erase(size_t pos, size_t len)
        {
                assert(pos < _size);
                if (pos + len >= _size)
                {
                    _str[pos] = '\0';
                    _size = pos;
                }
                else
                {

                    strcpy(
                        _str + pos,
                        _str + pos + len
                    );


                    _size -= len;

                }
                return *this;
        }

    private:
        char* _str;
        size_t _capacity;
        size_t _size;
    }

    ; }
    istream& bit::operator>>(istream& _cin, bit::string& s)
    {
        char buffer[1024];
        _cin >> buffer;
        s._str = buffer;
        return _cin;
    }
    istream& bit::operator>>(istream& _cin, bit::string& s)
    {

        s.clear();
        char ch;
        while (_cin.get(ch))
        {
            if (ch == ' ')
                break;
            s.push_back(ch);
        }
        return _cin;
    }