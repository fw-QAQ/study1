


#include <iostream>
#include <algorithm> 

using namespace std;

const int N = 110;

struct S
{
	string name;
	int y;//年
	int m;//月
	int d;//日
	int id;//顺序
}arr[N];

bool cmp(struct S s1, struct S s2)
{
	//日期 
	//输入顺序 
	if(s1.y != s2.y)
		return s1.y < s2.y;
	else if(s1.m != s2.m)
		return s1.m < s2.m;
	else if(s1.d != s2.d)
		return s1.d < s2.d;
	else
		return s1.id > s2.id;
}

int main()
{
	int n;
	cin >> n;//真实的学生个数
	//输入这n个学生的信息
	for(int i = 0; i < n; i++)
	{
		cin >> arr[i].name >> arr[i].y >> arr[i].m >> arr[i].d;
		arr[i].id = i;
	}
	//排序 - 自定义排序 
	sort(arr, arr + n, cmp);
	//输出 
	for(int i = 0; i < n; i++)
	{
		cout << arr[i].name << endl;
	}
	
	return 0;
}






