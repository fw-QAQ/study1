
// proj1.cpp
#include <iostream>
using namespace std;

class MyClass {
public:
   MyClass(int len) 
   { 
      array = new int[len];
      arraySize = len;
      for(int i = 0; i < arraySize; i++)
         array[i] = i+1;
   }

   ~MyClass()
   {
// ERROR   **********found**********
       delete[] array;
   }

   void Print() const
   {
      for(int i = 0; i < arraySize; i++)
// ERROR   **********found**********
         cout << array[i] << ' ';

       cout << endl;
    }
private:
   int *array;
   int arraySize;
};
int main()
{
// ERROR   **********found**********
   MyClass obj(10);

   obj.Print();
   return 0;
}

