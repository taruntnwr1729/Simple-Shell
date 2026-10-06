# SimpleShell Design Document

**Course:** CSE 231: Operating System

**Assignment:** Assignment 2 - SimpleShell

---

## 1. Group Details & Contributions

* **Group ID:** `67`

* **GitHub Repository:** `https://github.com/taruntnwr1729/Simple-Shell` (Private Repository)



### Member Work Split

* **Tarun Tanwar (`2025514`):** Main shell execution loop, `Ctrl+C` signal handling, history tracking, and calculating command runtimes and summary statistics when exiting.


* **Parth Sugandh (`2025367`):** Parsing user inputs and pipeline split (`|`), launching external programs, built-in commands (`cd`, `history`, `exit`), and creating test files (`fib.c`, `helloworld.c`).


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

### Commands & Features the Shell CANNOT Execute

While the prompt's input list is fully supported, the parser and architecture of `simple-shell` impose strict limitations. The following types of commands will **fail, hang, or behave incorrectly**:

#### 1. File Redirection Operators (`>`, `<`, `>>`, `2>`)

* **Example**: `cat fib.c > output.txt` or `grep main < fib.c`
* **Reason**: The parser lacks detection for `<` or `>`. These symbols are passed as literal arguments to `cat` or `grep`, causing errors like `cat: '>': No such file or directory`.

#### 2. Quoted Strings Containing Spaces

* **Example**: `echo "hello world"` or `grep "int main" fib.c`
* **Reason**: `strtok_r()` splits strictly on whitespace (` \t\r\n`) without quote awareness. The arguments become `["echo", "\"hello", "world\""]`, printing literal quotes split into separate tokens rather than a single string argument.

#### 3. Environment Variable Expansion (`$VAR`)

* **Example**: `echo $HOME` or `cd $PATH`
* **Reason**: No variable expansion step exists. `$HOME` is passed literally as the string `"$HOME"`.

#### 4. Wildcards / File Globbing (`*`, `?`)

* **Example**: `ls *.c` or `rm *.o`
* **Reason**: Wildcards are not expanded by the shell (globbing is not implemented). `ls` receives `*.c` as a literal filename argument.

#### 5. Background Execution (`&`)

* **Example**: `./fib 40 &`
* **Reason**: The shell always waits synchronously (`waitpid`) for all launched child processes to complete.

#### 6. Logical Control & Command Chaining (`&&`, `||`, `;`)

* **Example**: `make && ./helloworld` or `ls ; pwd`
* **Reason**: Operators like `&&`, `||`, and `;` are not recognized as command separators and are treated as invalid program names or literal arguments.

