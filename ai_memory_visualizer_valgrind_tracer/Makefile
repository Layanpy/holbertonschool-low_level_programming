.RECIPEPREFIX = >
CC = gcc
CFLAGS = -Wall -Werror -Wextra -pedantic -std=gnu89 -g
PROGS = stack_vars recursion heap_alias buggy crash

all: $(PROGS)

buggy: programs/buggy.c
> $(CC) -std=gnu89 -g -O0 $< -o $@

%: programs/%.c
> $(CC) $(CFLAGS) $< -o $@

clean:
> rm -f $(PROGS)
