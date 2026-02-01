#include <iostream>
#include <algorithm>
using namespace std;
int arr[55];
bool cum(int a, int b)
{
    return a > b;
}
int main() {
    int N;
    cin >> N;
    for (int i = 0; i < N; i++)
    {
        cin >> arr[i];
    }
    sort(arr, arr + N, cum);
    for (int i = 0; i < 5; i++)
    {
        cout << arr[i] << " ";
    }
    cout << endl;
    return 0;
}