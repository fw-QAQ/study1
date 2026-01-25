#include <stdio.h>
static void sort(int* arr, int len) {
	int min_pos = 0;
	for (int i = 0; i < len - 1; i++) {
		for (int j = i; j < len; j++) {
			if (arr[j] < arr[min_pos]) {
				min_pos = j;
			}
		}
		int temp = arr[i];
		arr[i] = arr[min_pos];
		arr[min_pos] = temp;
		min_pos = i + 1;
	}
}

static int factorial(int n) {
	if (n <= 1) {
		return 1;
	} else {
		return n * factorial(n - 1);
	}
}

