#include <stdio.h>
#include <stdlib.h>

/**
 * main - contains intentional memory bugs for Valgrind analysis
 * Return: 0
 */
int main(void)
{
	int *arr;
	int *u;
	int *leak;
	int *alias;

	/* Bug 1: invalid write (off-by-one, heap overflow) */
	arr = malloc(4 * sizeof(int));
	arr[4] = 42;

	/* Bug 2: use of uninitialised heap memory */
	u = malloc(sizeof(int));
	if (*u > 0)
		printf("positive\n");

	/* Bug 3: use-after-free through an alias */
	alias = arr;
	free(arr);
	printf("alias[0] = %d\n", alias[0]);

	/* Bug 4: memory leak due to lost ownership */
	leak = malloc(10 * sizeof(int));
	leak = NULL;

	free(u);
	return (0);
}
