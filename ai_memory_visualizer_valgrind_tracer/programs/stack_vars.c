#include <stdio.h>

/**
 * add - adds two integers
 * @a: first integer
 * @b: second integer
 * Return: the sum
 */
int add(int a, int b)
{
	int sum;

	sum = a + b;
	printf("add: &a=%p &b=%p &sum=%p\n", (void *)&a, (void *)&b, (void *)&sum);
	return (sum);
}

/**
 * main - shows stack frames and local variables
 * Return: 0
 */
int main(void)
{
	int x = 3;
	int y = 4;
	int r;

	printf("main: &x=%p &y=%p &r=%p\n", (void *)&x, (void *)&y, (void *)&r);
	r = add(x, y);
	printf("r = %d\n", r);
	return (0);
}
