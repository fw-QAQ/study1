#include <stdio.h>
#pragma warning (disable:4996)
void NONO();

void fun(int x[], int n)
{
	int i;
	for(i = 0;i <n;i++)
	{
		if(i % 2 == 0)
		{
			x[i] %= 2;
		}
		else
		{
			x[i] %= 3;
		}
	}
}

void main()
{  
  int i, x[] = {11, 24, 16, 79, 60, 2};
  
  fun(x, 6);
  for(i=0;i<6;i++)
	  printf("%d,",x[i]);
  
  NONO();
}

void NONO()
{
	FILE *fp=fopen("in.dat", "r");
	FILE *fw=fopen("out.dat", "w");
	int a[200], i=0, b;

	while(!feof(fp)) 
	{
		fscanf(fp,"%d",&b);
		for(i=0;i<b;i++)
			fscanf(fp,"%d",&a[i]);
		fun(a, b);
		for(i=0;i<b;i++)
			fprintf(fw,"%d ",a[i]);
		fprintf(fw,"\n");
	}
	
	fclose(fp); fclose(fw);
}