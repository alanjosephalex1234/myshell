# myshell

A small command-line shell written in C, built and run on Ubuntu (WSL).

## Features

- Runs programs with arguments (`ls -l`)
- `cd` (plain `cd` goes to your home folder) and `exit` (or Ctrl+D)
- The prompt shows the current folder
- Redirection: `>`, `>>`, `<`
- Pipes, including several in a row (`ls | sort | wc -l`)
- Double quotes keep words together (`echo "two  words"`)
- Arrow keys and history (using readline)
- Ctrl+C stops the running command, not the shell

## Build and run

```bash
sudo apt install libreadline-dev
gcc -Wall -Wextra main.c -o myshell -lreadline
./myshell
```

## How it works

1. Read a line with `readline`.
2. Split it into words (`split_line`).
3. If the command is `cd`, the shell does it itself.
4. Otherwise it creates a child process with `fork`, sets up any pipes and
   redirection, and runs the program with `execvp`.
5. The shell waits for the children to finish, then asks for the next line.

## Limitations

- Up to 19 words per line; extra words are not handled properly
- `|`, `>`, `>>` and `<` need spaces around them
- A quoted symbol on its own (`"|"` or `">"`) is still treated as the symbol
- An empty command between pipes (`ls | | wc`) is not reported properly
- No `~`, `*`, `$VARIABLES`, `;`, `&&` or background `&`
- `cd` cannot be used with pipes or redirection

## What I learnt

- `fork` creates a child copy of the shell, then the code inside the copy is replaced by ls using `execvp`, while the parent waits for the child to finish using `wait` function.
- If `cd` is done by a child, only the directory of the child changes while the parent shell remains where it was.
- A pipe has two ends, one to write into (pfd[1]) and one end to read from (pfd[0]). One program writes into the writing end, which another program can read through the reading end. This is done using the dup2 function which quietly replaces the input (keyboard) with the pipe's reading end and the output (screen) with the pipe's writing end. So the first program's output goes into the pipe's writing end and the second program's input comes from the pipe's reading end.
- Figuring out the pipe's numbering conventions (read being 0 and write being 1 was confusing at first, finding out that standard output is conveyed by 1 and standard input by 0 is what made it click) and figuring out how it works was the biggest challenge I faced while building this project.