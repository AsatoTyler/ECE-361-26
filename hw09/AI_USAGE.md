- **Tools used:** Gemini
- **For what:** Used to write the `tests/test_ht.c` unit test suite (including the Table 2 longest-chain cases), configure the `Makefile`.
- **One thing a model got wrong:**
When generating the initial `Makefile` I forgot to specify how I wanted the compiler to do a memcheck, so gemini used valgrind instead of -fsanitize, which didn't work correctly. Once I changed the memcheck to -fsanitize it functioned correctly.