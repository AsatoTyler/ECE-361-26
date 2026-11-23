# ECE 361 Homework 8: Binary Search Tree ADT

# How to Build and test

To build program, run:
`make` in the terminal

To run the tests, run:
`make test` to compile and execute tests.

To check for memeory leaks, run:
`make memcheck` to recompile the program and check that there are no memory leaks

To clean build files, run:
`make clean` to remove all object files and test executable


# Part 2: The Crash

- **Triggering test:** Calling `bst_contains(empty, 42, &visits)` on a newly created, empty tree (`t->root == NULL`).
- **Sanitizer report (first line):** `bst.c:103:19: runtime error: member access within null pointer of type 'struct node'`
- **Why the original never noticed:** In Tutorials Point's `BinarySearchTree.c`, `main()` always inserted all seven keys into the global tree before calling `search()`, so `search()` was never executed on an empty tree where `root` is `NULL`.

# Part 3: Insertion Order and Tree Height

- **Increasing order (`seq 1 1023 | ./treestats`):**
  `n 1023, height 1023`
- **Shuffled order (`seq 1 1023 | sort -R | ./treestats`):**
  `n 1023, height 21`

Inserting keys in strictly increasing order degenerates the binary search tree into a right-leaning linked list with a height of $n$, whereas inserting them in random order keeps the tree roughly balanced with a height close to $O(\log n)$. Because a search follows a single path from the root down, worst-case visits grow linearly ($1023$) for sorted input compared to only a couple dozen visits for shuffled input.