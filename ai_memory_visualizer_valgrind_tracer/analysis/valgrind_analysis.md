# Valgrind Analysis

## Command used

    valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./<program>

- `--leak-check=full`: report every leaked block with the line that allocated it.
- `--show-leak-kinds=all`: show definitely / indirectly / possibly lost and still reachable.
- `--track-origins=yes`: for uninitialised values, show where the memory was created.

---

## Clean programs (control group)

| Program | Valgrind result | Why (link to memory maps) |
|---|---|---|
| stack_vars | 0 errors, no heap in use | Only stack variables; every frame is popped normally. |
| recursion | 0 errors, no heap in use | 4 frames of `factorial`, each popped on return. No malloc. |
| heap_alias | 0 errors, all heap blocks freed | The single 16-byte block is freed once; `p` and `q` are set to NULL and never dereferenced after free. |

These confirm the memory maps from Task 0: correct lifetimes produce no warnings.

---

## programs/buggy.c - each reported issue

### Issue 1 - Invalid write of size 4 (heap buffer overflow, off-by-one)

**Valgrind reports:** `Invalid write of size 4 ... at main (buggy.c:17)`,
`Address ... is 0 bytes after a block of size 16 alloc'd ... at main (buggy.c:16)`.

- **Type:** invalid write (heap overflow).
- **Memory object:** heap block of 16 bytes allocated at line 16 for `arr`
  (4 ints, valid indices 0..3).
- **Misuse:** line 17 writes `arr[4]`. Index 4 is at offset 16, which is
  the first byte *after* the block, so "0 bytes after a block of size 16".
  The write size is 4 because `sizeof(int)` = 4.
- **Why no crash when run normally:** the byte belongs to malloc's padding /
  metadata, still mapped memory, so the OS does not fault. The corruption
  is silent, which is why Valgrind is needed.

### Issue 2 - Conditional jump or move depends on uninitialised value(s)

**Valgrind reports:** `Conditional jump or move depends on uninitialised value(s) ... at main (buggy.c:21)`,
`Uninitialised value was created by a heap allocation ... at main (buggy.c:20)`.

- **Type:** use of uninitialised memory.
- **Memory object:** 4-byte heap block pointed to by `u` (line 20).
  `malloc` does not initialise memory, so `*u` holds garbage.
- **Misuse:** line 21 uses `*u` to decide the `if` branch, so program
  behavior depends on garbage.
- **Important detail:** Valgrind does *not* complain at line 20 (the
  malloc) or when the garbage is merely copied. It reports only when the
  value affects a decision (line 21). Line 20 appears only as the
  *origin*, thanks to `--track-origins=yes`.

### Issue 3 - Invalid read of size 4 (use-after-free through an alias)

**Valgrind reports:** `Invalid read of size 4 ... at main (buggy.c:27)`,
`Address ... is 0 bytes inside a block of size 16 free'd ... by main (buggy.c:26)`,
`Block was alloc'd at ... main (buggy.c:16)`.

- **Type:** use-after-free.
- **Memory object:** the same 16-byte heap block from line 16.
- **Misuse:** line 25 makes `alias` an alias of `arr` (same address).
  Line 26 frees the block through `arr`, so the block's **lifetime ends**.
  `alias` still holds the old address, so it is now **dangling**. Line 27 reads
  `alias[0]`, i.e. offset 0 of the freed block, so "0 bytes inside a block
  of size 16 free'd".
- **Link to memory maps:** this is exactly the aliasing situation shown in
  `heap_alias.c` (Task 0, Step 4), except here the dangling alias is
  actually dereferenced.

### Issue 4 - 40 bytes in 1 blocks are definitely lost

**Valgrind reports:** `40 bytes in 1 blocks are definitely lost in loss record ... at main (buggy.c:30)`.

- **Type:** memory leak due to lost ownership.
- **Memory object:** heap block of 40 bytes (`10 * sizeof(int)`) at line 30.
- **Misuse:** line 31 overwrites `leak`, the **only** pointer to the
  block, with NULL. After that, no variable holds the address, so the block can
  never be freed. Its lifetime never ends, but nobody owns it.
- **Why "definitely" lost:** at exit Valgrind scans memory and finds
  **no pointer at all** to the block. ("Still reachable" would mean a
  pointer still existed at exit.)

### Summary table

| # | Valgrind message | Line | Object | Misuse |
|---|---|---|---|---|
| 1 | Invalid write of size 4 | 17 | 16-byte block (`arr`) | write 0 bytes past end (off-by-one) |
| 2 | Conditional jump ... uninitialised | 21 (origin 20) | 4-byte block (`u`) | branch on never-written heap value |
| 3 | Invalid read of size 4 | 27 | 16-byte block (freed at 26) | use-after-free via dangling alias |
| 4 | 40 bytes definitely lost | 30 | 40-byte block (`leak`) | leak due to lost ownership (line 31) |

---

## AI explanation that was incorrect

### AI claim 1
> "Valgrind reports the uninitialised value error at line 20, because
> `malloc` returns uninitialised memory."

**Why it is incorrect:** Allocating uninitialised memory is legal and is
not an error. Valgrind only reports when an uninitialised value is *used*
in a way that changes behavior: a conditional jump, a system call, or an
address. The error is at **line 21** (`if (*u > 0)`). Line 20 is only shown as the
*origin* of the value, and only because of `--track-origins=yes`. Without that
flag, line 20 would not appear at all.

### AI claim 2
> "`alias[0]` is safe because only `arr` was freed, not `alias`."

**Why it is incorrect:** `free()` releases the **heap block**, not a
variable. `arr` and `alias` hold the same address, so after `free(arr)` the
block they both point to is gone and both pointers are dangling. Valgrind
confirms the read at line 27 is "0 bytes inside a block of size 16 free'd".

### AI claim 3
> "`arr[4] = 42` will cause a segmentation fault."

**Why it is incorrect:** it did not crash when run normally. Writing 0 bytes
past a small heap block usually lands in memory that is still mapped (allocator
padding or metadata), so the OS does not raise SIGSEGV. The bug is silent heap
corruption, which is why only Valgrind detects it.

---

## Appendix - raw Valgrind output

### stack_vars

    ==1264== Memcheck, a memory error detector
    ==1264== Copyright (C) 2002-2017, and GNU GPL'd, by Julian Seward et al.
    ==1264== Using Valgrind-3.18.1 and LibVEX; rerun with -h for copyright info
    ==1264== Command: ./stack_vars
    ==1264== Parent PID: 100
    ==1264== 
    ==1264== 
    ==1264== HEAP SUMMARY:
    ==1264==     in use at exit: 0 bytes in 0 blocks
    ==1264==   total heap usage: 1 allocs, 1 frees, 4,096 bytes allocated
    ==1264== 
    ==1264== All heap blocks were freed -- no leaks are possible
    ==1264== 
    ==1264== For lists of detected and suppressed errors, rerun with: -s
    ==1264== ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)

### recursion

    ==1275== Memcheck, a memory error detector
    ==1275== Copyright (C) 2002-2017, and GNU GPL'd, by Julian Seward et al.
    ==1275== Using Valgrind-3.18.1 and LibVEX; rerun with -h for copyright info
    ==1275== Command: ./recursion
    ==1275== Parent PID: 100
    ==1275== 
    ==1275== 
    ==1275== HEAP SUMMARY:
    ==1275==     in use at exit: 0 bytes in 0 blocks
    ==1275==   total heap usage: 1 allocs, 1 frees, 4,096 bytes allocated
    ==1275== 
    ==1275== All heap blocks were freed -- no leaks are possible
    ==1275== 
    ==1275== For lists of detected and suppressed errors, rerun with: -s
    ==1275== ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)

### heap_alias

    ==1280== Memcheck, a memory error detector
    ==1280== Copyright (C) 2002-2017, and GNU GPL'd, by Julian Seward et al.
    ==1280== Using Valgrind-3.18.1 and LibVEX; rerun with -h for copyright info
    ==1280== Command: ./heap_alias
    ==1280== Parent PID: 100
    ==1280== 
    ==1280== 
    ==1280== HEAP SUMMARY:
    ==1280==     in use at exit: 0 bytes in 0 blocks
    ==1280==   total heap usage: 2 allocs, 2 frees, 4,112 bytes allocated
    ==1280== 
    ==1280== All heap blocks were freed -- no leaks are possible
    ==1280== 
    ==1280== For lists of detected and suppressed errors, rerun with: -s
    ==1280== ERROR SUMMARY: 0 errors from 0 contexts (suppressed: 0 from 0)

### buggy

    ==1281== Memcheck, a memory error detector
    ==1281== Copyright (C) 2002-2017, and GNU GPL'd, by Julian Seward et al.
    ==1281== Using Valgrind-3.18.1 and LibVEX; rerun with -h for copyright info
    ==1281== Command: ./buggy
    ==1281== Parent PID: 100
    ==1281== 
    ==1281== Invalid write of size 4
    ==1281==    at 0x1091CB: main (buggy.c:17)
    ==1281==  Address 0x4a8c050 is 0 bytes after a block of size 16 alloc'd
    ==1281==    at 0x4848899: malloc (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
    ==1281==    by 0x1091BE: main (buggy.c:16)
    ==1281== 
    ==1281== Conditional jump or move depends on uninitialised value(s)
    ==1281==    at 0x1091E7: main (buggy.c:21)
    ==1281==  Uninitialised value was created by a heap allocation
    ==1281==    at 0x4848899: malloc (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
    ==1281==    by 0x1091DA: main (buggy.c:20)
    ==1281== 
    ==1281== Invalid read of size 4
    ==1281==    at 0x109210: main (buggy.c:27)
    ==1281==  Address 0x4a8c040 is 0 bytes inside a block of size 16 free'd
    ==1281==    at 0x484B27F: free (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
    ==1281==    by 0x10920B: main (buggy.c:26)
    ==1281==  Block was alloc'd at
    ==1281==    at 0x4848899: malloc (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
    ==1281==    by 0x1091BE: main (buggy.c:16)
    ==1281== 
    ==1281== 
    ==1281== HEAP SUMMARY:
    ==1281==     in use at exit: 40 bytes in 1 blocks
    ==1281==   total heap usage: 4 allocs, 3 frees, 4,156 bytes allocated
    ==1281== 
    ==1281== 40 bytes in 1 blocks are definitely lost in loss record 1 of 1
    ==1281==    at 0x4848899: malloc (in /usr/libexec/valgrind/vgpreload_memcheck-amd64-linux.so)
    ==1281==    by 0x109231: main (buggy.c:30)
    ==1281== 
    ==1281== LEAK SUMMARY:
    ==1281==    definitely lost: 40 bytes in 1 blocks
    ==1281==    indirectly lost: 0 bytes in 0 blocks
    ==1281==      possibly lost: 0 bytes in 0 blocks
    ==1281==    still reachable: 0 bytes in 0 blocks
    ==1281==         suppressed: 0 bytes in 0 blocks
    ==1281== 
    ==1281== For lists of detected and suppressed errors, rerun with: -s
    ==1281== ERROR SUMMARY: 4 errors from 4 contexts (suppressed: 0 from 0)
