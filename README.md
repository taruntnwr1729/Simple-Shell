# Simple Shell — Course Project Submission

**Course:** Operating Systems / Systems Programming  
**Student Name:** Tarun Tanwar and Parth Sugandh  
**Student ID:** 2025514 and 2025367
**Date:** October 4, 2026  

---

## 1. Executive Summary

This project implements `simple-shell`, a lightweight POSIX-compliant UNIX shell written in C. It supports essential shell behaviors, including pipeline execution, process lifecycle management via system calls (`fork`, `execvp`, `waitpid`), signal handling for `SIGINT` (`Ctrl+C`), built-in shell commands, and detailed post-execution diagnostic tracking.

---

## 2. Key Architecture & Features

### Process Execution & Pipeline Management
* **UNIX Pipelines (`|`)**: Supports connecting multiple process pipelines up to `MAX_CMDS` (32) commands using `pipe()` and `dup2()`.
* **Process Spawning**: Uses `fork()` to create child processes for individual pipeline stages, correctly closing unused file descriptor copies in both parent and children to ensure timely `EOF` propagation.
* **Exit Status Propagation**: Tracks process PIDs in execution order and records the exit code of the trailing command in a pipeline.

### Built-in Commands
* `cd [path]`: Dynamically alters the shell's working directory via `chdir()`. Defaults to the `$HOME` directory if no argument is provided.
* `history`: Displays all commands entered during the active session. Works properly when piped to external programs (e.g., `history | grep cd`).
* `exit`: Terminates the shell gracefully and triggers the execution diagnostic report.

### Signal Handling & Diagnostics
* **Graceful Termination (`SIGINT`)**: Replaces standard interrupt handling (`sigaction` without `SA_RESTART`) to interrupt blocking input (`getline`), clean up active resources, and output session execution diagnostics prior to termination.
* **Execution Summary**: Records start time (`time()`), duration using high-precision monotonic clock (`CLOCK_MONOTONIC`), spawned PIDs, and exit status for every command.

---

## 3. Project Structure & Files

```
.
├── simple-shell.c    # Primary source code containing main loop, parser, and pipeline execution
├── Makefile          # Build instructions
└── README.md         # Submission documentation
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

## 5. Usage & Examples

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

## 7. Memory & Error Handling

* Dynamically allocates and grows memory for history storage using `realloc()`.
* Cleans up allocated strings and frees dynamic memory blocks on session shutdown via `free_history()`.
* Properly checks system call error statuses (`fork`, `pipe`, `dup2`, `chdir`, `sigaction`) and outputs appropriate diagnostic errors using `perror()`.
