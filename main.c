// myshell: a small command-line shell.
// It reads a line, splits it into words and runs the command.
//
// Build: gcc -Wall -Wextra main.c -o myshell -lreadline
#include <stdio.h>
#include <readline/readline.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <fcntl.h>
#include <signal.h>
#include <readline/history.h>

// redirect: handles >, >> and < for one command (used inside a child)
// split_line: cuts the typed line into words, returns how many
void redirect(char **cmd, int count);
int split_line(char *a, char **args);

int main(){

    char *a;
    char cwd[1024];
    char prompt[2048];
    char *args[20];
    int counter, wordcount;
    int i;

    // The shell itself ignores Ctrl+C. Children turn it back on.
    signal(SIGINT, SIG_IGN);

    // Main loop: one round for every line typed
    while(true){
        counter = 0;
        // Show the current folder in the prompt
        getcwd(cwd, sizeof(cwd));
        snprintf(prompt, sizeof(prompt),"%s> ", cwd);
        a = readline(prompt);
        // NULL means Ctrl+D (end of input), so quit
        if(a == NULL){
            printf("\n");
            break;
        }
        else{
            if(strcmp(a, "exit") == 0){
                break;
            }
            // Lets the up arrow bring back old lines
            add_history(a);
            
            counter = split_line(a, args);

            if(args[0] != NULL){
                // cd has to run in the shell itself. A child changing folder
                // would not change the shell's folder.
                if(strcmp(args[0], "cd") == 0){
                    if(args[1] == NULL){
                        if(chdir(getenv("HOME")) == -1){
                            perror(args[0]);
                        }
                    }
                    else{
                        if(chdir(args[1]) == -1){
                            perror(args[0]);
                        }
                    }
                }
                else{
                    // cmds[k] points to the first word of command number k
                    char **right = NULL;
                    char **cmds[20];
                    int ncmds = 1;
                    cmds[0] = &args[0];
                    // Each | becomes NULL, which ends the command before it.
                    // The next command starts in the slot after it.
                    for(i = 0; i < counter; i++){
                        if(strcmp(args[i], "|") == 0){
                            cmds[ncmds] = &args[i + 1];
                            ncmds++;
                            right = &args[i + 1];
                            args[i] = NULL;
                        }
                    }
                    if(right != NULL && (right[0] == NULL || args[0] == NULL)){
                        printf("Missing command!\n");
                    }
                    // At least one pipe: run every command, joined in a chain
                    else if(right != NULL){
                        // prev = read end of the pipe from the previous command
                        int prev = 0;
                        for(int k = 0; k < ncmds; k++){
                            int pfd[2];
                            // pfd[0] is for reading, pfd[1] is for writing.
                            // The last command needs no new pipe.
                            if(k != (ncmds - 1)){
                                pipe(pfd);
                            }
                            pid_t p1 = fork();
                            if(p1 == 0){
                                // Not the first: read input from the previous pipe
                                if(k != 0){
                                    dup2(prev, STDIN_FILENO);
                                    close(prev);
                                }
                                // Not the last: send output into the new pipe
                                if(k != (ncmds - 1)){
                                    dup2(pfd[1], STDOUT_FILENO);
                                    close(pfd[0]);
                                    close(pfd[1]);
                                }
                                // Count this command's words, then apply >, >> or <.
                                // This comes after the pipe setup, so a file wins over a pipe.
                                wordcount = 0;
                                while(cmds[k][wordcount] != NULL){
                                    wordcount++;
                                }
                                redirect(cmds[k], wordcount);
                                // Replace the child with the program.
                                // The lines after execvp run only if it fails.
                                signal(SIGINT, SIG_DFL);
                                execvp(cmds[k][0], cmds[k]);
                                perror(cmds[k][0]);
                                exit(1);
                            }
                            // The parent closes the ends it no longer needs, otherwise
                            // the reader never sees the end of its input
                            else{
                                if(k != 0){
                                    close(prev);
                                }
                                if(k != (ncmds - 1)){
                                    close(pfd[1]);
                                    prev = pfd[0];
                                }
                            }
                        }
                        // Wait for all the commands to finish
                        for(int k = 0; k < ncmds; k++){
                            wait(NULL);
                        }
                    }
                    // No pipe: a single command
                    else{
                        pid_t pid = fork();
                        if(pid == 0){
                            redirect(args, counter);
                            signal(SIGINT, SIG_DFL);
                            execvp(args[0], args);
                            perror(args[0]);
                            exit(1);
                        }
                        else{
                            wait(NULL);
                        }
                    }
                }
            }
        }
        // readline gave us new memory for the line, so free it
        free(a);
    }
    return 0;
}

// Looks for >, >> and < in the first `count` words of cmd.
// The symbol is replaced with NULL so the program never sees it.
void redirect(char **cmd, int count){
    char *file = NULL;
    char *infile = NULL;
    int append = 0;
    int i, fd;
    for(i = 0; i < count; i++){
        if(strcmp(cmd[i], ">") == 0){
            file = cmd[i + 1];
            cmd[i] = NULL;
            if(file == NULL){
                printf("Missing file name!\n");
                exit(1);
            }
        }
        else if(strcmp(cmd[i], ">>") == 0){
            file = cmd[i + 1];
            cmd[i] = NULL;
            append = 1;
            if(file == NULL){
                printf("Missing file name!\n");
                exit(1);
            }
        }
        else if(strcmp(cmd[i], "<") == 0){
            infile = cmd[i + 1];
            cmd[i] = NULL;
            if(infile == NULL){
                printf("Missing file name!\n");
                exit(1);
            }
        }
    }
    // Point output (the screen) at the file
    if(file != NULL){
        if(append == 1){
            fd = open(file, O_WRONLY | O_CREAT | O_APPEND, 0644);
        }
        else{
            fd = open(file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        }
        if(fd == -1){
            perror(file);
            exit(1);
        }
        dup2(fd, STDOUT_FILENO);
        close(fd);
    }
    // Point input (the keyboard) at the file
    if(infile != NULL){
        fd = open(infile, O_RDONLY);
        if(fd == -1){
            perror(infile);
            exit(1);
        }
        dup2(fd, STDIN_FILENO);
        close(fd);
    }
}

// Splits the line in place: saves where each word starts in args[],
// then writes '\0' where the word ends. Text in "quotes" stays one word.
int split_line(char *a, char **args){
    int j = 0;
    int counter = 0;
    while(a[j] != '\0'){
        // Skip spaces
        while(a[j] == ' '){
            j++;
        }
        if(a[j] == '\0'){
            break;
        }
        // Quoted word: runs until the closing quote
        else if(a[j] == '"'){
            j++;
            if(counter < 19){
                args[counter] = &a[j];
                counter++;
            }
            while(a[j] != '"' && a[j] != '\0'){
                j++;
            }
            if(a[j] == '"'){
                a[j] = '\0';
                j++;
            }
        }
        // Normal word: runs until the next space
        else{
            if(counter < 19){
                args[counter] = &a[j];
                counter++;
            }
            while(a[j] != ' ' && a[j] != '\0'){
                j++;
            }
            if(a[j] == ' '){
                a[j] = '\0';
                j++;
            }
        }
    }
    // execvp needs the list to end with NULL
    args[counter] = NULL;
    return counter;
}