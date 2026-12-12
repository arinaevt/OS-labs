#ifndef BASIC_H
#define BASIC_H

#include <stdio.h>
#include <stdlib.h>

size_t round_to_page(size_t size);
void *my_alloc(size_t size);
void my_free(void *ptr, size_t size);
char *my_strdup(const char *s, size_t *out_size);

void print_str(const char* s);
void print_int(int num);
char* read_file(const char* filename, size_t *out_size);

#endif