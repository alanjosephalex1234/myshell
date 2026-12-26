#include <stdio.h>
#include <string.h>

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
            printf("[%s]\n", a);
        }
    }
    return 0;
}