#include <stdio.h>
#include <stdlib.h>

/**
 * struct node - singly linked list node
 * @value: stored integer
 * @next: pointer to the next node
 */
typedef struct node
{
	int value;
	struct node *next;
} node_t;

/**
 * build_list - builds a list of n heap nodes: 1 -> 2 -> ... -> n
 * @n: number of nodes
 * Return: pointer to the head node
 */
node_t *build_list(int n)
{
	node_t *head = NULL;
	node_t *node;
	int i;

	for (i = n; i > 0; i--)
	{
		node = malloc(sizeof(node_t));
		if (node == NULL)
			exit(1);
		node->value = i;
		node->next = head;
		head = node;
	}
	return (head);
}

/**
 * sum_list - sums the first count values of the list
 * @head: head of the list
 * @count: how many nodes to read
 * Return: the sum
 */
int sum_list(node_t *head, int count)
{
	int sum = 0;
	int i;

	for (i = 0; i < count; i++)
	{
		sum += head->value;
		head = head->next;
	}
	return (sum);
}

/**
 * main - builds a 3-node list then reads 5 nodes
 * Return: 0
 */
int main(void)
{
	node_t *list;

	list = build_list(3);
	printf("sum = %d\n", sum_list(list, 5));
	return (0);
}
