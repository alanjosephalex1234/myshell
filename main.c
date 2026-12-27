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
    int counter;
    int i, split;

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
                    for(i = 0; i < counter; i++){
                        if(strcmp(args[i], "|") == 0){
                            right = &args[i + 1];
                            args[i] = NULL;
                            split = i + 1;
                        }
                    }
                    if(right != NULL && (right[0] == NULL || args[0] == NULL)){
                        printf("Missing command!\n");
                    }
                    else if(right != NULL){
                        int pfd[2];
                        pipe(pfd);
                        pid_t p1 = fork();
                        if(p1 == 0){
                            dup2(pfd[1], STDOUT_FILENO);
                            close(pfd[0]);
                            close(pfd[1]);
                            redirect(args, split - 1);
                            signal(SIGINT, SIG_DFL);
                            execvp(args[0], args);
                            perror(args[0]);
                            exit(1);
                        }
                        pid_t p2 = fork();
                        if(p2 == 0){
                            dup2(pfd[0], STDIN_FILENO);
                            close(pfd[0]);
                            close(pfd[1]);
                            redirect(right, (counter - split));
                            signal(SIGINT, SIG_DFL);
                            execvp(right[0], right);
                            perror(right[0]);
                            exit(1);
                        }
                        close(pfd[0]);
                        close(pfd[1]);
                        wait(NULL);
                        wait(NULL);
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