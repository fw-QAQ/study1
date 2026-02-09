#define _CRT_SECURE_NO_WARNINGS 1
#include<iostream>
#include<string>
#include<stdio.h>
using namespace std;
int main() 
{
	int arr[10] = {0,1 ,2,3,4,5,6,7,8,9}
	int* p = &arr[0];
	for (int i = 0; i < 10; i++)
	{
		cout << *p << " ";
		p++;
	}
	return 0;
}
