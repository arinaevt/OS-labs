#include "planner.h"
#include "runner.h"
#include "named_mutex.h"
#include "basic.h"
#include <semaphore.h>
#include <unistd.h>

static int is_job_ready(Graph *graph, int job_idx){
    Job *job = &graph->jobs[job_idx];

    if(job->is_running || job->is_completed) return 0;

    for(int i = 0; i < job->depends_count; i++){
        int dep_idx = job->depends_on[i];
        if(dep_idx < 0) continue;
        if(!graph->jobs[dep_idx].is_completed){
            return 0;
        }
    }

    return 1;
}

static void post_mutex(Job *job, MutexArr *arr){
    if(job->mutex_held && job->mutex_name != NULL){
        NamedMutex *m = mutex_arr_get(arr, job->mutex_name);
        if(m){
            sem_post(m->sem);
            job->mutex_held = 0;
        }
    }
}

int run_dag(Graph *graph){
    int n = graph->jobs_count;

    sem_t parallel_sem;
    if(sem_init(&parallel_sem, 0, graph->max_concurrent) < 0){
        char msg[] = "error: parallel semaphore";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        return -1;
    }

    MutexArr *mutex_arr = mutex_arr_create();
    if(!mutex_arr){
        sem_destroy(&parallel_sem);
        return -1;
    }

    pid_t *active_pids = (pid_t*)my_alloc(n * sizeof(pid_t));
    if(!active_pids){
        sem_destroy(&parallel_sem);
        mutex_arr_destroy(mutex_arr);
        return -1;
    }
    size_t active_pids_size = n * sizeof(pid_t);
    for(int i = 0; i < n; i++){
        active_pids[i] = -1;
    }

    int completed_count = 0;
    int failed = 0;

    print_str("RUN DAAAAG\nThe maximum number of parallel processes: ");
    print_int(graph->max_concurrent);
    print_str("\n");

    while(completed_count < n && !failed){
        int did_smth = 0;

        for(int i = 0; i < n; i++){
            Job *job = &graph->jobs[i];
            if(job->is_running && job->pid > 0){
                JobResult result;
                int status = wait_job(job->pid, &result);

                if(status == 1){
                    job->is_running = 0;
                    job->is_completed = 1;
                    active_pids[i] = -1;
                    completed_count++;
                    did_smth = 1;

                    sem_post(&parallel_sem);
                    post_mutex(job, mutex_arr);

                    if(result.success){
                        print_str("Job ");
                        print_str(job->id);
                        print_str(" is completed\n");
                    } else{
                        print_str("Job ");
                        print_str(job->id);
                        print_str(" finished with error");
                        print_int(result.exit_code);
                        print_str("\n\n");

                        print_str("Interrupting the execution of DAG\n");
                        
                        failed = 1;
                        for(int j = 0; j < n; j++){
                            if(active_pids[j] > 0){
                                print_str("Killing the job ");
                                print_str(graph->jobs[j].id);
                                kill_job(active_pids[j]);
                                post_mutex(&graph->jobs[j], mutex_arr);
                            }
                        }
                        break;
                    }


                }
            }
        }

        if(failed) break;

        for(int i = 0; i < n; i++){
            if(!is_job_ready(graph, i)) continue;
            Job *job = &graph->jobs[i];

            if(job->mutex_name != NULL){
                NamedMutex *m = mutex_arr_get(mutex_arr, job->mutex_name);
                if(!m){
                    failed = 1;
                    break;
                }

                if(sem_trywait(m->sem) != 0){
                    continue;
                }
                job->mutex_held = 1;
            }

            if(sem_trywait(&parallel_sem) != 0){
                if(job->mutex_held){
                    post_mutex(job, mutex_arr);
                }
                continue;
            }

            print_str("job '");
            print_str(job->id);
            print_str("' start\n");
            
            pid_t pid = start_job(job);
            if(pid > 0){
                job->pid = pid;
                job->is_running = 1;
                active_pids[i] = pid;
                did_smth = 1;
            } else{
                sem_post(&parallel_sem);
                if(job->mutex_held){
                    post_mutex(job, mutex_arr);
                }
                failed = 1;
                break;
            }
            
        }

        if(!did_smth && !failed){
            usleep(10000);
        }
    }

    sem_destroy(&parallel_sem);
    mutex_arr_destroy(mutex_arr);
    my_free(active_pids, active_pids_size);


    if(failed){
        print_str("DAG was interrupted due to an error\n");
        return -1;
    } else{
        print_str("All jobs have been completed successfully\n");
        return 0;
    }
}