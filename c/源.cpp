#include <iostream>
#include<cstdio>
using namespace std;
union un

{

	char c[5];

	int i;

};
int main()

{

	union un u = { 0 };
	printf("%zd", sizeof(u));
	return 0;

}