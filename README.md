# Simple Shell — Course Project Submission

**Course:** Operating Systems / Systems Programming  
**Student Name:** Tarun Tanwar and Parth Sugandh  
**Student ID:** 2025514 and 2025367
**Date:** October 4, 2026  



## Project Structure & Files

```
.
├── simple-shell.c    # Primary source code containing main loop, parser, and pipeline execution
├── Makefile          # Build instructions
└── README.md 
|__ fib.c
|__ helloworld.c        
```

---

## 4. Compilation Instructions

The code is written in standard C99 using POSIX.1-2008 extension macros (`_POSIX_C_SOURCE 200809L`).

### Option 1: Using Makefile (Recommended)

To compile the executable:
```bash
make
```

To remove build artifacts:
```bash
make clean
```

### Option 2: Direct Compilation with GCC / Clang

```bash
gcc -std=c99 -Wall -Wextra -D_POSIX_C_SOURCE=200809L simple-shell.c -o simple-shell
```

---

### Running the Shell
```bash
./simple-shell
```

### Example Commands
1. **Basic Command Execution**:
   ```bash
   simple-shell$ ls -la
   ```
2. **Multi-Stage Pipeline Execution**:
   ```bash
   simple-shell$ cat simple-shell.c | grep include | wc -l
   ```
3. **Built-in Navigation & History**:
   ```bash
   simple-shell$ cd ..
   simple-shell$ history
   simple-shell$ history | grep ls
   ```
4. **Exiting**:
   Enter `exit`, press `Ctrl+D` (EOF), or send `SIGINT` (`Ctrl+C`).

---

## 6. Sample Execution Diagnostic Output

Upon session exit, `simple-shell` generates a structured diagnostic log detailing all executed commands:

```
#========= Command Execution Summary ============#
[1] ls -la
      PID(s)      : 84210
      Start time  : 2026-10-04 13:10:00
      Duration    : 0.002841 s
      Exit status : 0
[2] cat simple-shell.c | grep include | wc -l
      PID(s)      : 84211, 84212, 84213
      Start time  : 2026-10-04 13:10:05
      Duration    : 0.004120 s
      Exit status : 0
[3] cd ..
      PID(s)      : n/a (shell built-in / no process created)
      Start time  : 2026-10-04 13:10:12
      Duration    : 0.000042 s
      Exit status : 0
##==============================##===================================##
```

---
