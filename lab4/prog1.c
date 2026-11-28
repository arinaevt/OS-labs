#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "contract.h"

void print_str(char *str){
    write(STDOUT_FILENO, str, strlen(str));
}

int main(){
    char line[256];
    int pos = 0;
    char c;

    while(1){
        ssize_t bytes = read(STDIN_FILENO, &c, 1);
        if(bytes < 0){
            break;
        }
        if(c == '\n'){
            line[pos] = '\0';
            char *ptr = line;
            int f = strtol(ptr, &ptr, 10);

            if(f == 1){
                float a = strtof(ptr, &ptr);
                float dx = strtof(ptr, &ptr);
                float res = cos_derivative(a, dx);

                char answer[128];
                snprintf(answer, sizeof(answer), "cos_derivative = %.6f\n\n", res);
                print_str(answer);
            } else if(f == 2){
                int a = strtol(ptr, &ptr, 10);
                int b = strtol(ptr, &ptr, 10);
                int res = gcd(a, b);
                char answer[128];
                snprintf(answer, sizeof(answer), "\ngcd = %d\n", res);
                print_str(answer);
            } else{
                print_str("No, you can't\n\n");
            }
            pos = 0;
        } else{
            if(pos < sizeof(line) - 1){
                line[pos++] = c;
            }
        }
    }

    return 0;
}