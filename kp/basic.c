#include "basic.h"
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <string.h>

size_t round_to_page(size_t size){
    long page_size = sysconf(_SC_PAGE_SIZE);
    return ((size + page_size - 1) / page_size) * page_size;
}

void *my_alloc(size_t size){
    if(size == 0) return NULL;
    size_t alloc_size = round_to_page(size);
    void *ptr = mmap(NULL, alloc_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if(ptr == MAP_FAILED){
        char msg[] = "error: failed to allocate memory\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        return NULL;
    }
    return ptr;
}

void my_free(void *ptr, size_t size){
    if(ptr && size){
        size_t alloc_size = round_to_page(size);
        munmap(ptr, alloc_size);
    }
}

char *my_strdup(const char *s, size_t *out_size){
    if(!s){
        if(out_size){
            *out_size = 0;
        }
        return NULL;
    }
    size_t len = strlen(s) + 1;
    char *copy = (char*)my_alloc(len);
    if(copy){
        strcpy(copy, s);
        if(out_size){
            *out_size = len;
        }
    }
    return copy;
}

void print_str(const char* s){
    write(STDOUT_FILENO, s, strlen(s));
}

void print_int(int num){
    char buf[20];
    int pos = 0;
    
    if (num == 0) {
        buf[pos++] = '0';
    } else {
        if (num < 0) {
            buf[pos++] = '-';
            num = -num;
        }
        char temp[20];
        int i = 0;
        while (num > 0) {
            temp[i++] = '0' + (num % 10);
            num /= 10;
        }
        for (int j = i - 1; j >= 0; j--) {
            buf[pos++] = temp[j];
        }
    }
    
    write(STDOUT_FILENO, buf, pos);
}

char* read_file(const char* filename, size_t *out_size){
    int fd = open(filename, O_RDONLY);
    if(fd < 0){
        char msg[] = "error: failed to open file\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        return NULL;
    }

    struct stat st;
    if(fstat(fd, &st) < 0){
        char msg[] = "error: failed to fstat file\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        close(fd);
        if(out_size){
            *out_size = 0;
        }
        return NULL;
    }

    size_t size = st.st_size;
    char *buffer = (char *)my_alloc(size + 1);
    if(!buffer){
        close(fd);
        if(out_size){
            *out_size = 0;
        }
        return NULL;
    }

    ssize_t bytes_read = read(fd, buffer, size);
    if(bytes_read < 0){
        char msg[] = "error: failed to read file to buffer\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        my_free(buffer, size + 1);
        close(fd);
        if(out_size){
            *out_size = 0;
        }
        return NULL;
    }

    buffer[bytes_read] = '\0';
    close(fd);

    if(out_size){
        *out_size = size + 1;
    }

    return buffer;
}
