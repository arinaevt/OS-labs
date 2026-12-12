#ifndef RUNNER_H
#define RUNNER_H

#include "graph.h"
#include <sys/types.h>

typedef struct{
    int success;
    int exit_code;
    pid_t pid;
} JobResult;

pid_t start_job(Job *job);
int wait_job(pid_t pid, JobResult *result);
void kill_job(pid_t pid);

#endif