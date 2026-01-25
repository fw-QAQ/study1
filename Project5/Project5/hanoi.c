#include <stdio.h>

static int  mov_output(int from, int to) {
	char a, b;
	if (from == 1) { a = 'A'; }
	else if (from == 2) { a = 'B'; }
	else { a = 'C'; }
	if (to == 1) { b = 'A'; }
	else if (to == 2) { b = 'B'; }
	else { b = 'C'; }
	printf("%c--> %c\n", a, b);
	return 0;
}
int hanoi(int n, int from, int to, int left) {
	if (n == 1) {
		mov_output(from, to);
	}
	else {
		hanoi(n - 1, from, left, to);
		mov_output(from, to);
		hanoi(n - 1, left, to, from);
	}
	return 0;
}