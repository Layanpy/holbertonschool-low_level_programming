.RECIPEPREFIX = >
CC = gcc
CFLAGS = -Wall -Werror -Wextra -pedantic -std=gnu89 -g
PROGS = stack_vars recursion heap_alias

all: $(PROGS)

%: programs/%.c
> $(CC) $(CFLAGS) $< -o $@

clean:
> rm -f $(PROGS)
