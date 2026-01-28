#define _CRT_SECURE_NO_WARNINGS 1
#include<iostream>
#include<string>
using namespace std;
bool isprimer(int n)
{
	if (n == 2) 
	{
		return true;
     }
	else
	{
		for (int i = 2; i < n; i++)
		{
			if (n % i == 0)
			{
				return false;

			}
		}
		return true;
	}

}
int main() 
{
	int n;
	cin >> n;
	for (int i = 2; i <= n; i++)
	{
		if (isprimer(i))
		{
			cout << i << " ";
	     }


	}
	return 0;
}
int missingNumber(int nums[], int n) {
	int ret = 0;
	for (int i = 0; i < n; i++)
	{
		ret ^= nums[i];
	}
	for (int j = 0; j <= n; j++)
	{
		ret ^= j;
	}

	return ret;
}