//#include<iostream>
//#include<string>
//using namespace std;
//int main(int argc, char* argv[])
//{
//
//	string a = "hello world";
//
//	string b = a;
//
//	if (a.c_str() == b.c_str())
//
//	{
//
//		cout << "true" << endl;
//
//	}
//
//	else cout << "false" << endl;
//
//	string c = b;
//
//	c = "";
//
//	if (a.c_str() == b.c_str())
//
//	{
//
//		cout << "true" << endl;
//
//	}
//
//	else cout << "false" << endl;
//
//	a = "";
//
//	if (a.c_str() == b.c_str())
//
//	{
//
//		cout << "true" << endl;
//
//	}
//
//	else cout << "false" << endl;
//
//	return 0;
//
//}
//
//int main()
//{
//
//	string str("Hello Bit.");
//
//	str.reserve(111);
//
//	str.resize(5);
//
//	str.reserve(50);
//
//	cout << str.size() << ":" << str.capacity() << endl;
//
//	return 0;
//
//}
// 
//int main(int argc, char* argv[])
//{
//
//	string strText = "How are you?";
//
//	string strSeparator = " ";
//
//	string strResult;
//
//	int size_pos = 0;
//	int size_prev_pos = 0;
//
//	while ((size_pos = strText.find_first_of(strSeparator, size_pos)) != string::npos)
//	{
//
//		strResult = strText.substr(size_prev_pos, size_pos - size_prev_pos);
//
//		cout << strResult << " ";
//
//		size_prev_pos = ++size_pos;
//
//	}
//
//	if (size_prev_pos != strText.size())
//
//	{
//
//		strResult = strText.substr(size_prev_pos, size_pos - size_prev_pos);
//
//		cout << strResult << " ";
//
//	}
//
//	cout << endl;
//
//	return 0;
//
//}
#include <iostream>
#include<string>
using namespace std;

//int main() {
//    string s;
//    cin >> s;
//    int pos = s.rfind(' ');
//    if (pos == string::npos)
//        return s.size();
//    return s.size() - pos - 1;
//}
//class Solution {
//public:
//    bool isPalindrome(string s) {
//        string tmp;
//        for (auto a : s)
//        {
//            if (isalpha(a))
//            {
//                if (isupper(a))
//                {
//                    a = tolower(a);
//                }
//                tmp += a;
//            }
//        }
//        int left = 0;
//        int right = tmp.size() - 1;
//        while (left < right)
//        {
//            if (tmp[left] != tmp[right])
//            {
//                return false;
//            }
//            left++;
//            right--;
//        }
//        return true;
//    }
//};
//int main()
//{
//    string s;
//    cin >> s;
//    Solution solution;
//    cout << solution.isPalindrome(s);
//}
class Solution {
public:
    void MyReaverse(string& s, int left, int right)
    {
        for ( left, right; left < right; ++left, --right) {

            swap(s[left], s[right]);

        }
    }
    string reverseStr(string s, int k) {
        int pos = 0;
        while ((pos + 2 * k - 1) < s.size())
        {
            MyReaverse(s, pos, pos + k - 1);
            pos = pos + 2 * k;
        }
        if (pos + k > s.size())
        {
            MyReaverse(s, pos, s.size() - 1);
        }
        else
        {
            MyReaverse(s, pos, pos + k - 1);
        }
        return s;
    }
};
int main()
{
    string s;
    int k;
    cin >> s >> k;
    Solution solution;
    cout << solution.reverseStr(s,k);
}