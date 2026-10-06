# SimpleShell Design Document

**Course:** CSE 231: Operating System

**Assignment:** Assignment 2 - SimpleShell

---

## 1. Group Details & Contributions

* **Group ID:** `67`

* **GitHub Repository:** `https://github.com/taruntnwr1729/Simple-Shell` (Private Repository)



### Member Work Split

* **[Member 1 Tarun Tanwar] (`[2025514]`):** Main shell execution loop, `Ctrl+C` signal handling, history tracking, and calculating command runtimes and summary statistics when exiting.


* **[Member 2 Parth Sugandh] (`[2025367]`):** Parsing user inputs and pipeline split (`|`), launching external programs, built-in commands (`cd`, `history`, `exit`), and creating test files (`fib.c`, `helloworld.c`).


---

## 2. How SimpleShell Works

The shell operates in a simple loop: it shows a prompt, waits for you to type a command, executes it, and repeats until you quit.


### Key Components

* **User Prompt & Reading Input:**
* Displays the `simple-shell$ ` prompt.

* Reads the typed input line using `getline()` and trims unnecessary spaces or newlines.

* **Parsing Commands & Pipes:**
* If a command contains pipe symbols (`|`), it breaks the line into individual sub-commands (e.g., `cat fib.c | wc -l`).

* Breaks each sub-command into individual words/arguments separated by spaces.

* **Running Commands:**
* **Built-in Commands:** Handles commands like `cd` (change directory), `history` (show command list), and `exit` directly inside the shell process.


* **Programs & Tools:** For commands like `ls`, `grep`, `./fib`, or `./helloworld`, the shell creates child processes using `fork()` and executes them using `execvp()`.


* **Pipes:** Connects the output of one program directly into the input of the next using standard Unix pipes.




* **History & Performance Stats:**
* Every typed command is saved into a history list.

* Records process IDs (PIDs), start times, execution duration (in seconds), and exit codes.

* When you press `Ctrl+C` or type `exit`, the shell prints a summary table showing these metrics for every run command.

---

## 3. Limitations & Unsupported Features

To keep the shell straightforward and meet assignment rules, the following standard shell features are not included:

* **No Quotes or Backslashes (`"..."`, `'...'`, `\`):**


* **No File Redirection (`>`, `<`):**
* *Example:* `ls > output.txt`
* *Reason:* SimpleShell only routes program output between the terminal and pipes, not directly to disk files.


* **No Background Jobs (`&`):**
* *Example:* `./fib 40 &`
* *Reason:* The shell runs one command line at a time and waits for all processes in that line to finish before showing the next prompt.




* **No Environment Variable Expansion (`$VAR`) or File Wildcards (`*`):**
* *Example:* `echo $HOME` or `ls *.c`
* *Reason:* Words are passed directly to programs without converting variable names or expanding wildcard patterns.