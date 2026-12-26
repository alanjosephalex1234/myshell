#include <stdio.h>
#include <string.h>
#include <stdbool.h>

int main(){
    
    char a[50];

    while(true){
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
                printf("[%s]\n", word);
                word = strtok(NULL, " ");
            }
        }
    }
    return 0;
}