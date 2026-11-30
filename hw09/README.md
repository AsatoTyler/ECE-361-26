# ECE 361 Homework 9: Hast Table

# How to Build and test

To build program, run:
`make` in the terminal

To run the tests, run:
`make test` to compile and execute tests.

To check for memeory leaks, run:
`make memcheck` to recompile the program and check that there are no memory leaks

To clean build files, run:
`make clean` to remove all object files and test executable

# Table 2

In row 3, every key is a multiple of 10 and 1000 is also divisible by 10, so `key % 1000` only ever lands on the 100 bucket indices that are multiples of 10, packing all 1000 keys into 100 buckets with 10 keys each. Changing the bucket count to 1009 fixes this because 1009 is prime (and shares no common factors with 10), so the 1000 keys map to 1000 distinct remainders modulo 1009 and every chain has length at most 1.