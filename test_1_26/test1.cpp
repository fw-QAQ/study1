#define _CRT_SECURE_NO_WARNINGS 1
#include<iostream>
#include<string>
#include<stdio.h>
using namespace std;

int main() 
{
	int arr[10] = { 1,2,3,4,5,1,2,3,4,6 };
	int temp1[10] = { 0 };
	int temp2[10] = { 0 };
	for (int i = 0; i < 10; i++)
	{
		if(arr[i]%2 == 0)
			{
			temp1[i] = arr[i];
		}
		else
		{
			temp2[i] = arr[i];
		}
	}
	int a, b;
	for (int i = 0; i < 10; i++)
	{
		a ^= temp1[i];
		b ^= temp2[i];
	}
	cout << a << " " << b << endl;
	return 0;
}
