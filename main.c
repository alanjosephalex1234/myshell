#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdlib.h>

int main(){
    
    char a[50];
    char *args[20];
    int counter;

    while(true){
        counter = 0;
        printf("> ");
        if(fgets(a, sizeof(a), stdin) == NULL){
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
                pid_t pid = fork();
                if(pid == 0){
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
    return 0;
}