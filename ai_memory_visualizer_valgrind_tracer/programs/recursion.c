#include <stdio.h>

/**
 * factorial - computes n! recursively
 * @n: the number
 * Return: n!
 */
int factorial(int n)
{
	printf("factorial(%d): &n=%p\n", n, (void *)&n);
	if (n <= 1)
		return (1);
	return (n * factorial(n - 1));
}

/**
 * main - shows one stack frame per recursive call
 * Return: 0
 */
int main(void)
{
	printf("4! = %d\n", factorial(4));
	return (0);
}
