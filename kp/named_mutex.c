#include "named_mutex.h"
#include "basic.h"
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

#define PREFIX "/dag_"

MutexArr *mutex_arr_create(){
    MutexArr *arr = (MutexArr*)my_alloc(sizeof(MutexArr));
    if(!arr){
        return NULL;
    }

    arr->capacity = 4;
    arr->count = 0;
    size_t size = arr->capacity * sizeof(NamedMutex);
    arr->mutexes = (NamedMutex *)my_alloc(size);
    if(!arr->mutexes){
        my_free(arr, sizeof(MutexArr));
        return NULL;
    }
    arr->mutexes_size = size;
    memset(arr->mutexes, 0, size);

    return arr;
}

NamedMutex *mutex_arr_get(MutexArr *arr, const char* name){
    if(!arr || !name){
        return NULL;
    }

    for(int i = 0; i < arr->count; i++){
        if(strcmp(arr->mutexes[i].name, name) == 0){
            return &arr->mutexes[i];
        }
    }

    if(arr->count >= arr->capacity){
        int new_capacity = arr->capacity * 2;
        size_t new_size = new_capacity * sizeof(NamedMutex);
        NamedMutex *new_mutexes = (NamedMutex *)my_alloc(new_size);
        if(!new_mutexes){
            return NULL;
        }
        memset(new_mutexes, 0, new_size);
        memcpy(new_mutexes, arr->mutexes, arr->mutexes_size);
        my_free(arr->mutexes, arr->mutexes_size);
        arr->mutexes = new_mutexes;
        arr->mutexes_size = new_size;
        arr->capacity = new_capacity;
    }

    NamedMutex *m = &arr->mutexes[arr->count];

    m->name = my_strdup(name, &m->name_size);
    if(!m->name) return NULL;

    size_t prefix_len = strlen(PREFIX);
    size_t name_len = strlen(name);
    size_t full_len = prefix_len+ name_len + 1;
    m->full_name = (char*)my_alloc(full_len);
    if(!m->full_name){
        my_free(m->name, m->name_size);
        return NULL;
    }
    m->full_name_size = full_len;
    strcpy(m->full_name, PREFIX);
    strcat(m->full_name, name);

    sem_unlink(m->full_name);

    m->sem = sem_open(m->full_name, O_CREAT | O_EXCL, 0644, 1);
    if(m->sem == SEM_FAILED){
        char msg[]= "error: Mutex create\n";
        write(STDERR_FILENO, msg, sizeof(msg) -1);
        my_free(m->name, m->name_size);
        my_free(m->full_name, m->full_name_size);
        return NULL;
    }

    arr->count++;

    print_str("New mutex '");
    print_str(name);
    print_str("' created\n");

    return m;
}

void mutex_arr_destroy(MutexArr *arr){
    if(!arr){
        return;
    }

    for(int i = 0; i < arr->count; i++){
        NamedMutex *m = &arr->mutexes[i];
        if(m->sem && m->sem != SEM_FAILED){
            sem_close(m->sem);
            sem_unlink(m->full_name);
        }
        if(m->name){
            my_free(m->name, m->name_size);
        }
        if(m->full_name){
            my_free(m->full_name, m->full_name_size);
        }
    }

    if(arr->mutexes){
        my_free(arr->mutexes, arr->mutexes_size);
    }
    
    my_free(arr, sizeof(MutexArr));
}