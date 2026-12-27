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

void redirect(char **cmd, int count);
int split_line(char *a, char **args);

int main(){

    char *a;
    char cwd[1024];
    char prompt[2048];
    char *args[20];
    int counter, wordcount;
    int i;

    signal(SIGINT, SIG_IGN);

    while(true){
        counter = 0;
        getcwd(cwd, sizeof(cwd));
        snprintf(prompt, sizeof(prompt),"%s> ", cwd);
        a = readline(prompt);
        if(a == NULL){
            printf("\n");
            break;
        }
        else{
            if(strcmp(a, "exit") == 0){
                break;
            }
            add_history(a);
            
            counter = split_line(a, args);

            if(args[0] != NULL){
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
                    char **right = NULL;
                    char **cmds[20];
                    int ncmds = 1;
                    cmds[0] = &args[0];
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
                    else if(right != NULL){
                        int prev = 0;
                        for(int k = 0; k < ncmds; k++){
                            int pfd[2];
                            if(k != (ncmds - 1)){
                                pipe(pfd);
                            }
                            pid_t p1 = fork();
                            if(p1 == 0){
                                if(k != 0){
                                    dup2(prev, STDIN_FILENO);
                                    close(prev);
                                }
                                if(k != (ncmds - 1)){
                                    dup2(pfd[1], STDOUT_FILENO);
                                    close(pfd[0]);
                                    close(pfd[1]);
                                }
                                wordcount = 0;
                                while(cmds[k][wordcount] != NULL){
                                    wordcount++;
                                }
                                redirect(cmds[k], wordcount);
                                signal(SIGINT, SIG_DFL);
                                execvp(cmds[k][0], cmds[k]);
                                perror(cmds[k][0]);
                                exit(1);
                            }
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
                        for(int k = 0; k < ncmds; k++){
                            wait(NULL);
                        }
                    }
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
        free(a);
    }
    return 0;
}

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

int split_line(char *a, char **args){
    int j = 0;
    int counter = 0;
    while(a[j] != '\0'){
        while(a[j] == ' '){
            j++;
        }
        if(a[j] == '\0'){
            break;
        }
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
    args[counter] = NULL;
    return counter;
}