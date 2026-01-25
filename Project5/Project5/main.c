#include "hanoi.h"

int main (){
	int n = 64; // Number of disks
	hanoi(n, 1, 3, 2); // Move disks from peg 1 to peg 3 using peg 2 as auxiliary
	return 0;
}