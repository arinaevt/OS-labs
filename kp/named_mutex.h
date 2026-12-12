#ifndef NAMED_MUTEX_H
#define NAMED_MUTEX_H

#include <stddef.h>
#include <semaphore.h>

typedef struct {
    char *name;
    size_t name_size;
    char *full_name;
    size_t full_name_size;
    sem_t *sem;
} NamedMutex;

typedef struct{
    NamedMutex *mutexes;
    size_t mutexes_size;
    int count;
    int capacity;
} MutexArr;

MutexArr *mutex_arr_create();
NamedMutex *mutex_arr_get(MutexArr *arr, const char *name);
void mutex_arr_destroy(MutexArr *arr);

#endif