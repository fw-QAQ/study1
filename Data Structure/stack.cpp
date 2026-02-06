#include <iostream>
const int N = 1e6 + 10; 
using namespace std;
typedef unsigned long long ULL;
ULL stk[N];
int main()
{
	int n;
	cin >> n;
	int top;
	while (n--)
	{
		top = 0;
		 
		int m;
		cin >> m;
		while (m--)
		{
			string op;
			cin >> op;
			if (op == "push")
			{
				ULL x;
				cin >> x;
				stk[++top] = x;
			}
			else if(op == "pop")
			{   
				if (top == 0)
				{
					cout << "Empty" << endl;
				}
				else
					top--;
			}
			else if(op == "query")
			{
				if (top == 0)
				{
					cout << "Anguei!" << endl;
				}
				else
				{
					cout << stk[top] << endl;
				}
			}
			else
			{
				cout << top << endl;
			}

		}



	}

	return 0;
}