#include "Array.h"
#include<fstream>

//交换数组a中前后位置对称的元素的值
template<class Type, int m>
void Array<Type,m>::Contrary() {  //补充函数体
    //********333********
	int left = 0;
	int right = m - 1;
	while (left < right)
	{
		Type tmp = a[left];
		a[left] = a[right];
		a[right] = tmp;
		left++;
		right--;
	}

   //********666********
}

int main(){
	int s1[5]={1,2,3,4,5};
	double s2[6]={1.2,2.3,3.4,4.5,5.6,8.4};
	Array<int,5> d1(s1,5);  
	Array<double,8> d2(s2,6);  
    int i;
	d1.Contrary(); d2.Contrary();
	cout<<d1.Length()<<' '<<d2.Length()<<endl;
	for(i=0;i<4;i++) cout<<d1[i]<<", "; cout<<d1[4]<<endl;
	for(i=0;i<7;i++) cout<<d2[i]<<", "; cout<<d2[7]<<endl;
    
	writeToFile("");   //不用考虑此语句的作用
    return 0;
}

void writeToFile(const char *path)
{
	char filename[30];
	strcpy(filename,path);
	strcat(filename,"out.dat");
	ofstream fout(filename);


	int s1[5]={11,22,33,44,55};
	double s2[6]={4.2,6.3,7.4,8.5,9.6,12.4};
	Array<int,5> d1(s1,5);  
	Array<double,8> d2(s2,6); 
	int i;
	d1.Contrary(); d2.Contrary();
	for(i=0;i<4;i++) fout<<d1[i]<<", "; fout<<d1[4]<<endl;
	for(i=0;i<7;i++) fout<<d2[i]<<", "; fout<<d2[7]<<endl;

	fout.close();

}