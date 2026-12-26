#include <stdio.h>
#include <string.h>
#include <stdbool.h>

int main(){
    
    char a[50];
    char *args[20];
    int i;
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
            for(i = 0; i < 19; i++){
                if(args[i] != NULL){
                    printf("[%s]\n", args[i]);
                }
                else{
                    break;
                }
            }
        }
    }
    return 0;
}