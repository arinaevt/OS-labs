#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>
#include <stdio.h>
#include "contract.h"

typedef float cos_derivative_func(float a, float dx);
typedef int gcd_func(int a, int b);

static cos_derivative_func *p_cosder;
static gcd_func *p_gcd;
static void* current_lib = NULL;

static float cos_der_stab(float a, float dx){
    (void)a;
    (void)dx;
    return 0.0f;
}

static int gcd_stab(int a, int b){
    (void)a;
    (void)b;
    return 0;
}

void print_str(char *str){
    write(STDOUT_FILENO, str, strlen(str));
}

void load_lib(int lib_num){
    if(current_lib){
        dlclose(current_lib);
        current_lib = NULL;
    }
    char lib_name[10];
    snprintf(lib_name, sizeof(lib_name), "./lib%d.so", lib_num);

    current_lib = dlopen(lib_name, RTLD_LOCAL | RTLD_NOW);

    if(current_lib != NULL){
        p_cosder = dlsym(current_lib, "cos_derivative");
        p_gcd = dlsym(current_lib, "gcd");

        if(p_cosder == NULL){
            char msg[] = "error: failed ro load function cos_derivative(a, dx)\n";
            write(STDERR_FILENO, msg, sizeof(msg) - 1);
            p_cosder = cos_der_stab;
        }

        if(p_gcd == NULL){
            char msg[] = "error: failed ro load function gcd(a, b)\n";
            write(STDERR_FILENO, msg, sizeof(msg) - 1);
            p_gcd = gcd_stab;
        }
    } else{
        char msg[] = "error: failed to load library\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        p_cosder = cos_der_stab;
        p_gcd = gcd_stab;
    }
}

int main(){
    char line[256];
    int pos = 0;
    char c;
    int cur_lib = 1;

    load_lib(cur_lib);

    print_str("Lib1 has been loaded\n\n");

    while(1){
        ssize_t bytes = read(STDIN_FILENO, &c, 1);
        if(bytes < 0){
            break;
        }
        if(c == '\n'){
            line[pos] = '\0';
            char *ptr = line;
            int f = strtol(ptr, &ptr, 10);

            if(f == 0){
                cur_lib = cur_lib % 2 + 1;
                load_lib(cur_lib);
                char msg[128];
                snprintf(msg, sizeof(msg), "Library has been changed. Current library: lib%d\n\n", cur_lib);
                print_str(msg);
            } else if(f == 1){
                float a = strtof(ptr, &ptr);
                float dx = strtof(ptr, &ptr);
                float res = p_cosder(a, dx);

                char answer[128];
                snprintf(answer, sizeof(answer), "cos_derivative = %.6f\n\n", res);
                print_str(answer);
            } else if(f == 2){
                int a = strtol(ptr, &ptr, 10);
                int b = strtol(ptr, &ptr, 10);
                int res = p_gcd(a, b);
                char answer[128];
                snprintf(answer, sizeof(answer), "gcd = %d\n\n", res);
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

    if(current_lib){
        dlclose(current_lib);
    }
    return 0;
}