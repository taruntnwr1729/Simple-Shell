/*
 * simple-shell.c  --  SimpleShell: a small Unix shell written from scratch in C
 *
 * Features
 *   - Prompt / read / parse / execute loop (runs until Ctrl-C, Ctrl-D or "exit")
 *   - Runs external commands with arguments via fork() + execvp() + waitpid()
 *   - Arbitrary-length pipelines:  cat a.c | grep print | wc -l
 *   - "history" built-in (only the commands typed at the prompt)
 *   - On termination prints, for every command in the history:
 *       PID(s), start time, duration and exit status
 *   - Small extras so the shell is usable: "cd" and "exit" built-ins
 *
 * Restrictions (by assignment): no quotes / backslashes; tokens are separated
 * by whitespace only.
 *
 * Build:  gcc -Wall -Wextra -o simple-shell simple-shell.c
 */

#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define PROMPT   "simple-shell$ "
#define MAX_ARGS 128   /* max tokens (incl. NULL terminator) per command   */
#define MAX_CMDS 32    /* max commands in a single pipeline                */

/* ------------------------------------------------------------------ */
/*  History bookkeeping                                                */
/* ------------------------------------------------------------------ */

typedef struct {
    char   *cmd;               /* the command line exactly as typed (trimmed)   */
    pid_t   pids[MAX_CMDS];    /* PID of every process forked for this command  */
    int     npids;             /* 0 for built-ins (no process is created)       */
    time_t  start_time;        /* wall-clock time the command was started       */
    double  duration;          /* seconds taken to execute the command          */
    int     status;            /* exit status of the last command in the line   */
} HistEntry;

static HistEntry *history   = NULL;
static size_t     hist_len  = 0;
static size_t     hist_cap  = 0;

/* Set by the SIGINT handler; checked by the main loop. */
static volatile sig_atomic_t got_sigint = 0;

static void on_sigint(int sig)
{
    (void)sig;
    got_sigint = 1;   /* only set a flag: async-signal-safe */
}

/* Append a command to the history. Returns its index or -1 on failure. */
static int history_add(const char *cmd)
{
    if (hist_len == hist_cap) {
        size_t new_cap = hist_cap ? hist_cap * 2 : 64;
        HistEntry *tmp = realloc(history, new_cap * sizeof *tmp);
        if (tmp == NULL) {
            perror("simple-shell: realloc");
            return -1;
        }
        history  = tmp;
        hist_cap = new_cap;
    }

    HistEntry *e = &history[hist_len];
    memset(e, 0, sizeof *e);
    e->cmd = strdup(cmd);
    if (e->cmd == NULL) {
        perror("simple-shell: strdup");
        return -1;
    }
    e->start_time = time(NULL);
    return (int)hist_len++;
}

static void print_history(FILE *out)
{
    for (size_t i = 0; i < hist_len; i++)
        fprintf(out, "%5zu  %s\n", i + 1, history[i].cmd);
}

/* Details for every history entry; printed when the shell terminates. */
static void print_summary(void)
{
    printf("\n=================== Command Execution Summary ===================\n");
    if (hist_len == 0) {
        printf("(no commands were entered)\n");
        return;
    }

    for (size_t i = 0; i < hist_len; i++) {
        const HistEntry *e = &history[i];
        char tbuf[32];
        struct tm tm;

        localtime_r(&e->start_time, &tm);
        strftime(tbuf, sizeof tbuf, "%Y-%m-%d %H:%M:%S", &tm);

        printf("[%zu] %s\n", i + 1, e->cmd);
        printf("      PID(s)      : ");
        if (e->npids == 0) {
            printf("n/a (shell built-in / no process created)");
        } else {
            for (int j = 0; j < e->npids; j++)
                printf("%s%d", j ? ", " : "", (int)e->pids[j]);
        }
        printf("\n");
        printf("      Start time  : %s\n", tbuf);
        printf("      Duration    : %.6f s\n", e->duration);
        printf("      Exit status : %d\n", e->status);
    }
    printf("=================================================================\n");
}

static void free_history(void)
{
    for (size_t i = 0; i < hist_len; i++)
        free(history[i].cmd);
    free(history);
    history = NULL;
    hist_len = hist_cap = 0;
}

/* ------------------------------------------------------------------ */
/*  Parsing                                                            */
/* ------------------------------------------------------------------ */

/* Strip leading/trailing whitespace in place; returns pointer into s. */
static char *trim(char *s)
{
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n')
        s++;
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' '  || s[len - 1] == '\t' ||
                       s[len - 1] == '\r' || s[len - 1] == '\n'))
        s[--len] = '\0';
    return s;
}

/* Split a segment on whitespace into argv[]. Returns argc, or -1 if too long. */
static int tokenize(char *seg, char *argv[])
{
    int   argc = 0;
    char *save = NULL;

    for (char *tok = strtok_r(seg, " \t\r\n", &save); tok != NULL;
         tok = strtok_r(NULL, " \t\r\n", &save)) {
        if (argc >= MAX_ARGS - 1)
            return -1;
        argv[argc++] = tok;
    }
    argv[argc] = NULL;
    return argc;
}

/*
 * Split a command line on '|' and tokenize each piece.
 * Returns the number of commands in the pipeline, or -1 on a syntax error.
 */
static int parse_pipeline(char *line, char *argvs[][MAX_ARGS])
{
    char *segs[MAX_CMDS];
    int   n = 0;

    segs[n++] = line;
    for (char *p = line; *p; p++) {
        if (*p == '|') {
            *p = '\0';
            if (n == MAX_CMDS) {
                fprintf(stderr, "simple-shell: too many commands in pipeline (max %d)\n",
                        MAX_CMDS);
                return -1;
            }
            segs[n++] = p + 1;
        }
    }

    for (int i = 0; i < n; i++) {
        int argc = tokenize(segs[i], argvs[i]);
        if (argc < 0) {
            fprintf(stderr, "simple-shell: too many arguments (max %d)\n", MAX_ARGS - 1);
            return -1;
        }
        if (argc == 0) {
            fprintf(stderr, "simple-shell: syntax error: empty command near '|'\n");
            return -1;
        }
    }
    return n;
}

/* ------------------------------------------------------------------ */
/*  Built-ins                                                          */
/* ------------------------------------------------------------------ */

enum { BI_NONE = 0, BI_CD, BI_HISTORY, BI_EXIT };

static int builtin_id(const char *name)
{
    if (strcmp(name, "cd") == 0)      return BI_CD;
    if (strcmp(name, "history") == 0) return BI_HISTORY;
    if (strcmp(name, "exit") == 0)    return BI_EXIT;
    return BI_NONE;
}

static int builtin_cd(char *argv[])
{
    const char *target = argv[1];

    if (target == NULL) {
        target = getenv("HOME");
        if (target == NULL) {
            fprintf(stderr, "simple-shell: cd: HOME not set\n");
            return 1;
        }
    } else if (argv[2] != NULL) {
        fprintf(stderr, "simple-shell: cd: too many arguments\n");
        return 1;
    }

    if (chdir(target) != 0) {
        fprintf(stderr, "simple-shell: cd: %s: %s\n", target, strerror(errno));
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/*  Launching processes                                                */
/* ------------------------------------------------------------------ */

static int status_to_code(int st)
{
    if (WIFEXITED(st))   return WEXITSTATUS(st);
    if (WIFSIGNALED(st)) return 128 + WTERMSIG(st);
    return 1;
}

static void close_all(int *fds, int count)
{
    for (int i = 0; i < count; i++)
        close(fds[i]);
}

/*
 * launch: run a pipeline of n commands (n == 1 is a plain command).
 * Every command gets its own child process; consecutive commands are
 * connected with pipe(). Fills in e->pids, e->npids and e->status.
 * Returns 0 on success, -1 if something went wrong while setting up.
 */
static int launch(char *argvs[][MAX_ARGS], int n, HistEntry *e)
{
    int nfds = 2 * (n - 1);
    int fds[2 * MAX_CMDS];
    int ok = 0;

    /* Create all pipes up front. */
    for (int i = 0; i < n - 1; i++) {
        if (pipe(&fds[2 * i]) < 0) {
            perror("simple-shell: pipe");
            close_all(fds, 2 * i);
            e->status = 1;
            return -1;
        }
    }

    /* Flush before fork so buffered output isn't duplicated in children. */
    fflush(stdout);
    fflush(stderr);

    for (int i = 0; i < n; i++) {
        pid_t pid = fork();

        if (pid < 0) {
            perror("simple-shell: fork");
            ok = -1;
            break;
        }

        if (pid == 0) {
            /* ---- child ---- */
            if (i > 0 && dup2(fds[2 * (i - 1)], STDIN_FILENO) < 0) {
                perror("simple-shell: dup2");
                _exit(1);
            }
            if (i < n - 1 && dup2(fds[2 * i + 1], STDOUT_FILENO) < 0) {
                perror("simple-shell: dup2");
                _exit(1);
            }
            close_all(fds, nfds);   /* the dup'ed copies are all we need */

            int bi = builtin_id(argvs[i][0]);
            if (bi == BI_HISTORY) {         /* e.g.  history | grep ls */
                print_history(stdout);
                fflush(stdout);
                _exit(0);
            } else if (bi != BI_NONE) {     /* cd / exit inside a pipe: no effect */
                _exit(0);
            }

            execvp(argvs[i][0], argvs[i]);
            /* Only reached if exec failed. */
            fprintf(stderr, "simple-shell: %s: %s\n", argvs[i][0], strerror(errno));
            _exit(errno == ENOENT ? 127 : 126);
        }

        /* ---- parent ---- */
        e->pids[e->npids++] = pid;
    }

    /* Parent must close its copies of the pipe ends, otherwise readers never see EOF. */
    close_all(fds, nfds);

    /* Wait for every child that was started. */
    for (int i = 0; i < e->npids; i++) {
        int st;
        pid_t r;

        do {
            r = waitpid(e->pids[i], &st, 0);
        } while (r < 0 && errno == EINTR);   /* interrupted by Ctrl-C: keep waiting */

        if (r < 0) {
            perror("simple-shell: waitpid");
            ok = -1;
            continue;
        }
        if (i == n - 1)                      /* status of the last command in the line */
            e->status = status_to_code(st);
    }

    if (ok < 0 && e->npids < n)
        e->status = 1;
    return ok;
}

/* ------------------------------------------------------------------ */
/*  main loop                                                          */
/* ------------------------------------------------------------------ */

static double elapsed(const struct timespec *a, const struct timespec *b)
{
    return (double)(b->tv_sec - a->tv_sec) + (double)(b->tv_nsec - a->tv_nsec) / 1e9;
}

int main(void)
{
    char   *line = NULL;
    size_t  cap  = 0;
    int     quit = 0;

    /*
     * Install SIGINT handler WITHOUT SA_RESTART so that a Ctrl-C at the prompt
     * interrupts getline() and lets us leave the loop and print the summary.
     * (exec() resets handled signals to default, so children still die on ^C.)
     */
    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = on_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGINT, &sa, NULL) < 0) {
        perror("simple-shell: sigaction");
        return EXIT_FAILURE;
    }

    while (!quit && !got_sigint) {
        printf(PROMPT);
        fflush(stdout);

        errno = 0;
        ssize_t nread = getline(&line, &cap, stdin);
        if (nread < 0) {
            if (errno == EINTR) {           /* Ctrl-C while waiting for input */
                if (got_sigint)
                    break;
                clearerr(stdin);
                continue;
            }
            if (errno != 0)
                perror("simple-shell: getline");
            printf("\n");                   /* EOF (Ctrl-D) */
            break;
        }

        char *cmd = trim(line);
        if (*cmd == '\0')
            continue;                       /* blank line: just re-prompt */

        int idx = history_add(cmd);         /* record the command as typed */
        if (idx < 0)
            continue;

        /* Parse (destroys `line`, but history already holds its own copy). */
        char *argvs[MAX_CMDS][MAX_ARGS];
        int   n = parse_pipeline(cmd, argvs);

        struct timespec t0, t1;
        clock_gettime(CLOCK_MONOTONIC, &t0);
        history[idx].start_time = time(NULL);

        if (n < 0) {
            history[idx].status = 1;        /* syntax error */
        } else if (n == 1 && builtin_id(argvs[0][0]) != BI_NONE) {
            switch (builtin_id(argvs[0][0])) {
            case BI_CD:
                history[idx].status = builtin_cd(argvs[0]);
                break;
            case BI_HISTORY:
                print_history(stdout);
                break;
            case BI_EXIT:
                quit = 1;
                break;
            }
        } else {
            launch(argvs, n, &history[idx]);
        }

        clock_gettime(CLOCK_MONOTONIC, &t1);
        history[idx].duration = elapsed(&t0, &t1);
    }

    if (got_sigint)
        printf("\n");                       /* move past the "^C" on the terminal */

    print_summary();

    free(line);
    free_history();
    return EXIT_SUCCESS;
}
