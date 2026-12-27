#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <fcntl.h>

int main(){

    char a[100];
    char cwd[1024];
    char *args[20];
    int counter;
    int fd;
    int i;

    while(true){
        counter = 0;
        getcwd(cwd, sizeof(cwd));
        printf("%s> ", cwd);
        if (fgets(a, sizeof(a), stdin) == NULL){
            printf("\n");
            break;
        }
        else{
            a[strcspn(a, "\n")] = '\0';

            if(strcmp(a, "exit") == 0){
                break;
            }
            char *word = strtok(a, " ");
            while(word != NULL){
                if(counter < 19){
                    args[counter] = word;
                    counter++;
                }
                word = strtok(NULL, " ");
            }
            args[counter] = NULL;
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
                            execvp(args[0], args);
                            perror(args[0]);
                            exit(1);
                        }
                        pid_t p2 = fork();
                        if(p2 == 0){
                            dup2(pfd[0], STDIN_FILENO);
                            close(pfd[0]);
                            close(pfd[1]);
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
                            char *file = NULL;
                            char *infile = NULL;
                            int append = 0;
                            for(i = 0; i < counter; i++){
                                if(strcmp(args[i], ">") == 0){
                                    file = args[i + 1];
                                    args[i] = NULL;
                                    if(file == NULL){
                                        printf("Missing file name!\n");
                                        exit(1);
                                    }
                                }
                                else if(strcmp(args[i], ">>") == 0){
                                    file = args[i + 1];
                                    args[i] = NULL;
                                    append = 1;
                                    if(file == NULL){
                                        printf("Missing file name!\n");
                                        exit(1);
                                    }
                                }
                                else if(strcmp(args[i], "<") == 0){
                                    infile = args[i + 1];
                                    args[i] = NULL;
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
    }
    return 0;
}