#include <iostream>

using namespace std;

int main()
{
	int n;
	cin >> n; //21
	int i = 1;
	int sum = 0;
	while(i <= n)
	{
		//判断i是否是和7无关的数字 
		if((i % 7 != 0) && (i % 10 != 7) && (i / 10 != 7)) 
		{
			sum += i * i;
		}
		i++;	
	} 
	cout << sum <<endl;
	return 0;
}


//#include <iostream>
//
//using namespace std;
//
//int main()
//{
//	int a, b, c;
//	//只处理一组数据 
//	cin >> a >> b >> c;
//	cout << (a + b) / c << endl;
//	return 0;
//}
