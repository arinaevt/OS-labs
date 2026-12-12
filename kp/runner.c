#include "runner.h"
#include "basic.h"
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>

pid_t start_job(Job *job){
    pid_t pid = fork();

    if(pid < 0){
        char msg[] = "error: failed in fork()\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        return -1;
    }

    if(pid == 0){
        execl("/bin/sh", "sh", "-c", job->command, (char*)NULL);

        char msg[] = "error: failed in execl\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(127);
    }

    return pid;
}

int wait_job(pid_t pid, JobResult *result){
    int status;
    pid_t waited = waitpid(pid, &status, WNOHANG);

    if(waited == 0){
        return 0;
    }
    if(waited < 0){
        result->success = 0;
        result->exit_code = -1;
        result->pid = pid;
        return -1;
    }

    result->pid = pid;
    if(WIFEXITED(status)){
        result->exit_code = WEXITSTATUS(status);
        result->success = (result->exit_code == 0) ? 1 : 0;
    } else if(WIFSIGNALED(status)){
        result->exit_code = -WTERMSIG(status);
        result->success = 0;
    } else{
        result->exit_code = 1;
        result->success = 0;
    }

    return 1;
}

void kill_job(pid_t pid){
    if(pid > 0){
        kill(pid, SIGTERM);
    }
}