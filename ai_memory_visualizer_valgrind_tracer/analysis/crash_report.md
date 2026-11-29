# Crash Report - programs/crash.c

## 1. Description of the crash

- **Program:** `programs/crash.c`, compiled with `-Wall -Werror -Wextra -pedantic -std=gnu89 -g`.
- **Observed behavior:** the program terminates with `Segmentation fault`
  (signal 11, SIGSEGV, shell exit code 139). The line `sum = ...` is
  **never printed**, because the crash happens while computing the argument of `printf`.
- **Faulting instruction:** line 51, `sum += head->value;` in `sum_list()`.
- **Faulting address:** `0x0`. Valgrind reports
  `Invalid read of size 4 ... at sum_list (crash.c:51)` and
  `Address 0x0 is not stack'd, malloc'd or (recently) free'd`.
- **Category of undefined behavior:** **NULL pointer dereference**
  (a read through a pointer whose value is NULL).

The segmentation fault is not the bug. It is the OS reacting to an access to
page 0, which is never mapped. The bug is the logic that produced a NULL
pointer and then dereferenced it.

## 2. Memory layout at the moment of the crash

**Heap** (created by `build_list(3)`, line 28, `sizeof(node_t)` = 16 bytes each:
4 for `value`, 4 padding, 8 for `next`)

| Node | value | next |
|---|---|---|
| node A (head) | 1 | -> node B |
| node B | 2 | -> node C |
| node C | 3 | **NULL** (end of list) |

**Stack**

| Frame | Variable | Value at crash |
|---|---|---|
| main | list | address of node A (still valid) |
| sum_list | head | **NULL** |
| sum_list | count | 5 |
| sum_list | i | 3 |
| sum_list | sum | 6 (1 + 2 + 3) |

## 3. Root cause analysis - full causal chain

1. `main` builds a list of **3** nodes (line 65), but asks `sum_list` to read
   **5** nodes (line 66). This mismatch is the root cause.
2. `sum_list` trusts `count` and never checks whether `head` is NULL (loop at line 49).
3. Iterations of the loop:

| i | head points to | line 51 reads | sum after | line 52 sets head to |
|---|---|---|---|---|
| 0 | node A | 1 | 1 | node B |
| 1 | node B | 2 | 3 | node C |
| 2 | node C | 3 | 6 | node C->next = **NULL** |
| 3 | **NULL** | `NULL->value` -> **crash** | - | - |

4. At `i = 3`, line 51 evaluates `head->value`, which means: read 4 bytes at
   address `head + offsetof(node_t, value)` = `0x0 + 0` = `0x0`.
5. Address `0x0` is in an unmapped page, so the CPU raises a page fault. The kernel
   sends SIGSEGV, and the program dies.

## 4. Why the memory access is invalid

- NULL is **not the address of any object**. Dereferencing it is undefined behavior
  in C. On Linux, the page at address 0 is deliberately left unmapped so that
  such bugs crash immediately instead of silently reading garbage.
- The access is a **read of size 4** (`int value`), which matches Valgrind.
- The offset is 0 because `value` is the first member of the struct. Valgrind
  says "Address 0x0", not 0x8.

## 5. Stack, heap, or both?

**Both are involved, but the invalid address is in neither:**

- The NULL value originated in the **heap**, in the `next` field of node C,
  set at line 32 when the list was built.
- It was copied into the **stack** variable `head` in `sum_list`'s frame at line 52.
- The dereference at line 51 targets address `0x0`, which is neither stack nor heap.
  This is why Valgrind says "not stack'd, malloc'd or (recently) free'd".
- There is **no heap corruption, no use-after-free, and no stack overflow**.
  All 3 heap nodes are valid and still reachable from `list` in `main` at
  the time of the crash. Valgrind's leak summary shows them as
  *still reachable*, not *definitely lost*, because `main` never returned.

## 6. AI-proposed causes and fixes - critical evaluation

Prompt given to the AI: the source code plus "this program segfaults, why and how to fix?"

| # | AI suggestion | Verdict | Reason |
|---|---|---|---|
| 1 | "`count` (5) is larger than the list length (3), so the loop walks past the end of the list." | **Correct** | This is the root cause; confirmed by the loop trace in section 3. |
| 2 | "The crash happens at line 52, `head = head->next`." | **Incorrect** | At `i = 2`, line 52 reads `nodeC->next`, which is a valid read that returns NULL. The first invalid access is the **next** statement executed, line 51 at `i = 3`. Valgrind confirms `crash.c:51`. |
| 3 | "The heap memory is corrupted or was freed too early (use-after-free)." | **Incorrect** | The program never calls `free`. All nodes are intact. The faulting address is `0x0`, not inside any freed block. Valgrind would say "inside a block ... free'd" for a use-after-free. |
| 4 | "Fix: check the return value of `malloc`." | **Incorrect / irrelevant** | `malloc` is already checked (line 29), and all allocations succeeded. The NULL comes from the legitimate end of the list, not from a failed allocation. |
| 5 | "It may be a stack overflow." | **Speculative and wrong** | There is no recursion and no large local array. The stack depth is only 2 frames. A stack overflow would fault near the stack limit, not at address 0. |
| 6 | "Add `head != NULL` to the loop condition." | **Correct fix** | It stops the traversal at the real end of the list. See below. |

## 7. Suggested fix (optional - NOT applied, code left unmodified)

    for (i = 0; i < count && head != NULL; i++)
    {
        sum += head->value;
        head = head->next;
    }

Additionally, `main` should free the list before returning, to avoid leaking the
3 nodes (48 bytes) once the crash is fixed.

## Appendix - raw Valgrind output
    ==1370== Memcheck, a memory error detector
    ==1370== Copyright (C) 2002-2017, and GNU GPL'd, by Julian Seward et al.
    ==1370== Using Valgrind-3.18.1 and LibVEX; rerun with -h for copyright info
    ==1370== Command: ./crash
    ==1370== Parent PID: 100
    ==1370== 
    ==1370== Invalid read of size 4
    ==1370==    at 0x109217: sum_list (crash.c:51)
    ==1370==    by 0x109263: main (crash.c:66)
    ==1370==  Address 0x0 is not stack'd, malloc'd or (recently) free'd
    ==1370== 
    ==1370== 
    ==1370== Process terminating with default action of signal 11 (SIGSEGV): dumping core
    ==1370==  Access not within mapped region at address 0x0
    ==1370==    at 0x109217: sum_list (crash.c:51)
    ==1370==    by 0x109263: main (crash.c:66)
    ==1370==  If you believe this happened as a result of a stack
    ==1370==  overflow in your program's main thread (unlikely but
    ==1370==  possible), you can try to increase the size of the
    ==1370==  main thread stack using the --main-stacksize= flag.
    ==1370==  The main thread stack size used in this run was 8388608.
    ==1370== 
    ==1370== HEAP SUMMARY:
    ==1370==     in use at exit: 48 bytes in 3 blocks
    ==1370==   total heap usage: 3 allocs, 0 frees, 48 bytes allocated
    ==1370== 
    ==1370== 48 bytes in 3 blocks are still reachable in loss record 1 of 1
    ==1370==    at 0x4848899: malloc (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
    ==1370==    by 0x1091B1: build_list (crash.c:28)
    ==1370==    by 0x10924E: main (crash.c:65)
    ==1370== 
    ==1370== LEAK SUMMARY:
    ==1370==    definitely lost: 0 bytes in 0 blocks
    ==1370==    indirectly lost: 0 bytes in 0 blocks
    ==1370==      possibly lost: 0 bytes in 0 blocks
    ==1370==    still reachable: 48 bytes in 3 blocks
    ==1370==         suppressed: 0 bytes in 0 blocks
    ==1370== 
    ==1370== For lists of detected and suppressed errors, rerun with: -s
    ==1370== ERROR SUMMARY: 1 errors from 1 contexts (suppressed: 0 from 0)
