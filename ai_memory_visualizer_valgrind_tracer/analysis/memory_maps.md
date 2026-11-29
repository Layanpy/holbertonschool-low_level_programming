# Memory Maps Analysis

All addresses below come from real runs of the programs (compiled with
`-Wall -Werror -Wextra -pedantic -std=gnu89 -g`, run without Valgrind).
Addresses change between runs because of ASLR, but the *relationships*
between them (ordering, distances, equality) are what matter.

- Stack addresses start with `0x7ff...` (high memory, grows downward).
- Heap addresses start with `0x55...` (low memory, near the program image).

---

## Program 1: programs/stack_vars.c

### Real output

    main: &x=0x7ffef646a43c &y=0x7ffef646a440 &r=0x7ffef646a444
    add: &a=0x7ffef646a40c &b=0x7ffef646a408 &sum=0x7ffef646a414
    r = 7

### Step 1 - main() entry
**Stack**

| Frame | Variable | Type | Address | Value |
|---|---|---|---|---|
| main | x | int | 0x7ffef646a43c | 3 |
| main | y | int | 0x7ffef646a440 | 4 |
| main | r | int | 0x7ffef646a444 | uninitialized (garbage) |

**Heap:** empty - this program never calls malloc.

### Step 2 - add(x, y) entry
A new frame is pushed **below** main's frame (lower addresses).
`a` and `b` are **copies** of `x` and `y`, at different addresses.

| Frame | Variable | Type | Address | Value |
|---|---|---|---|---|
| main | x | int | 0x7ffef646a43c | 3 |
| main | y | int | 0x7ffef646a440 | 4 |
| main | r | int | 0x7ffef646a444 | garbage |
| add | a | int | 0x7ffef646a40c | 3 (copy of x) |
| add | b | int | 0x7ffef646a408 | 4 (copy of y) |
| add | sum | int | 0x7ffef646a414 | garbage, then 7 |

### Step 3 - add() returns
- The value 7 is returned (copied) to main and stored in `r`.
- `a`, `b`, `sum`: **lifetime ENDS**. Their addresses are no longer valid.

| Frame | Variable | Value |
|---|---|---|
| main | r | 7 |

### Step 4 - main() returns
`x`, `y`, `r`: lifetime ends. Program exits.

### Lifetimes

| Object | Storage | Begins | Ends |
|---|---|---|---|
| x, y, r | stack (main) | main entry | main return |
| a, b, sum | stack (add) | add entry | add return |

---

## Program 2: programs/recursion.c

### Real output

    factorial(4): &n=0x7ffe5fd740ec
    factorial(3): &n=0x7ffe5fd740cc
    factorial(2): &n=0x7ffe5fd740ac
    factorial(1): &n=0x7ffe5fd7408c
    4! = 24

### Stack at deepest point (inside factorial(1))

| Frame (top = newest) | n | Address of n |
|---|---|---|
| factorial(1) | 1 | 0x7ffe5fd7408c |
| factorial(2) | 2 | 0x7ffe5fd740ac |
| factorial(3) | 3 | 0x7ffe5fd740cc |
| factorial(4) | 4 | 0x7ffe5fd740ec |
| main | - | - |

**Observation:** each call has its **own** `n` at a **different** address.
Each address is exactly `0x20` (32 bytes) lower than the previous one,
which is the size of one factorial() frame. This proves:
1. The stack grows downward.
2. Four separate `n` variables exist at the same time.

### Unwinding (returns)

| Step | Frame popped | Returns | n's lifetime |
|---|---|---|---|
| 1 | factorial(1) | 1 | ends |
| 2 | factorial(2) | 2 * 1 = 2 | ends |
| 3 | factorial(3) | 3 * 2 = 6 | ends |
| 4 | factorial(4) | 4 * 6 = 24 | ends |

**Heap:** empty.

---

## Program 3: programs/heap_alias.c

### Real output

    after malloc: &p=0x7ffc1a30aa08 p=0x55be9efdd2a0
    after q = p:  &q=0x7ffc1a30aa10 q=0x55be9efdd2a0
    p[2] via p = 20 (written through q)
    after free:   p=0x55be9efdd2a0 q=0x55be9efdd2a0 (both dangling)
    after NULL:   p=(nil) q=(nil)

### Step 1 - after `p = malloc(4 * sizeof(int));`
**Stack**

| Frame | Variable | Type | Address (&) | Value |
|---|---|---|---|---|
| main | p | int * | 0x7ffc1a30aa08 | 0x55be9efdd2a0 |
| main | q | int * | 0x7ffc1a30aa10 | garbage |
| main | i | int | - | garbage |

**Heap**

| Block | Address | Size | Contents | Pointed to by |
|---|---|---|---|---|
| #1 | 0x55be9efdd2a0 | 16 bytes (4 ints) | uninitialized | p |

Note: `p` itself lives on the **stack**; only the block it points to is on the **heap**.

### Step 2 - after `q = p;`
Only the **address** is copied, not the data. No new heap block.

| Variable | Address (&) | Value |
|---|---|---|
| p | 0x7ffc1a30aa08 | 0x55be9efdd2a0 |
| q | 0x7ffc1a30aa10 | 0x55be9efdd2a0 |

**Aliasing:** `p` and `q` are two different variables (different `&`)
holding the **same** value, so they are aliases of heap block #1.

### Step 3 - after the loop `q[i] = i * 10`

| Block | Contents |
|---|---|
| #1 @ 0x55be9efdd2a0 | {0, 10, 20, 30} |

Proof of aliasing: data written through `q` is read through `p`, giving `p[2] = 20`.

### Step 4 - after `free(p);`
- Heap block #1: **lifetime ENDS**. Memory is returned to the allocator.
- `p` still holds 0x55be9efdd2a0, so it is a **dangling pointer**.
- `q` still holds 0x55be9efdd2a0, so it is **also dangling** (it is an alias).
- Reading or writing `*p` or `*q` now is undefined behavior
  (use-after-free); calling `free(q)` would be a double free.

### Step 5 - after `p = NULL; q = NULL;`

| Variable | Value |
|---|---|
| p | NULL |
| q | NULL |

Both pointers are now safe: dereferencing NULL crashes immediately
instead of silently corrupting memory.

### Lifetimes

| Object | Storage | Begins | Ends |
|---|---|---|---|
| p, q, i | stack (main) | main entry | main return |
| block #1 (16 bytes) | heap | malloc | free(p) |

---

## AI Error Analysis

### Error 1 - free() and aliases

**AI claim:**
> "After `free(p)`, `p` becomes NULL. `q` is a separate pointer, so it is
> unaffected and still valid."

**Why it is wrong (two mistakes):**
1. `free()` receives a **copy** of `p`'s value. It cannot modify the
   variable `p`. Real output after free: `p=0x55be9efdd2a0`, unchanged.
2. `q` is not independent. It holds the same address as `p`, so the
   block it points to is gone too. `q` is dangling, not "valid".

**Evidence:** line `after free: p=0x55be9efdd2a0 q=0x55be9efdd2a0`.

**Correction:** `free()` ends the lifetime of the **heap block**, not of
the pointer variables. Every alias of a freed block becomes dangling and
must be set to NULL manually.

### Error 2 - recursion and the variable n

**AI claim:**
> "In the recursion, the variable `n` is updated from 4 to 3 to 2 to 1."

**Why it is wrong:** there is no single `n` being updated. Each call
creates a **new** frame with its own `n`. Real output shows four different
addresses (`...40ec`, `...40cc`, `...40ac`, `...408c`) existing at the same
time. That is why `factorial(4)` can still use `n = 4` after the deeper
calls return.

**Correction:** recursion creates one stack frame per call. All frames
stay alive until their call returns, in reverse order (last in, first out).
