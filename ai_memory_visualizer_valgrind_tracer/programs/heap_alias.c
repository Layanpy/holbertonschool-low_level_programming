#include <stdio.h>
#include <stdlib.h>

/**
 * main - shows heap allocation, pointer aliasing and free
 * Return: 0 on success, 1 on failure
 */
int main(void)
{
	int *p;
	int *q;
	int i;

	p = malloc(4 * sizeof(int));
	if (p == NULL)
		return (1);
	printf("after malloc: &p=%p p=%p\n", (void *)&p, (void *)p);

	q = p;
	printf("after q = p:  &q=%p q=%p\n", (void *)&q, (void *)q);

	for (i = 0; i < 4; i++)
		q[i] = i * 10;
	printf("p[2] via p = %d (written through q)\n", p[2]);

	free(p);
	printf("after free:   p=%p q=%p (both dangling)\n", (void *)p, (void *)q);

	p = NULL;
	q = NULL;
	printf("after NULL:   p=%p q=%p\n", (void *)p, (void *)q);
	return (0);
}
