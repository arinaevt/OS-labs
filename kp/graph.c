#include "graph.h"
#include "basic.h"
#include <string.h>
#include <unistd.h>

int find_job_index(Graph *graph, const char *id){
    for(int i = 0; i < graph->jobs_count; i++){
        if(strcmp(graph->jobs[i].id, id) == 0){
            return i;
        }
    }
    return -1;
}

void print_graph(Graph *graph){
    print_str("Graph is built\n\n");
    print_str("Max count of concurrent jobs: ");
    print_int(graph->max_concurrent);
    print_str("\nCount of jobs: ");
    print_int(graph->jobs_count);
    print_str("\n\n");
    
    for(int i = 0; i < graph->jobs_count; i++){
        Job *job = &graph->jobs[i]; 
        print_str("\n[");
        print_int(i);
        print_str("] ");
        print_str(job->id);
        print_str("\n");

        print_str("    Command: ");
        if(job->command != NULL){
            print_str(job->command);
            print_str("\n");
        } else{
            print_str("NO\n");
        }

        print_str("    Mutex: ");
        if(job->mutex_name != NULL){
            print_str(job->mutex_name);
            print_str("\n");
        } else{
            print_str("NO\n");
        }

        print_str("    Depends on: ");
        if(job->depends_count > 0){
            for(int j = 0; j < job->depends_count; j++){
                int idx = job->depends_on[j];
                if(idx >= 0){
                    print_str(" ");
                    print_str(graph->jobs[idx].id);
                } else{
                    print_str("??? ");
                }
            }
            print_str("\n");
        } else{
            print_str("no one\n");
        }
    }
}

void free_graph(Graph *graph){
    if(!graph){
        return;
    }
    for(int i = 0; i < graph->jobs_count; i++){
        Job *job = &graph->jobs[i];
        if(job->id) my_free(job->id, job->id_size);
        if(job->command) my_free(job->command, job->command_size);
        if(job->mutex_name) my_free(job->mutex_name, job->mutex_size);
        if(job->depends_on) my_free(job->depends_on, job->depends_size);
        if(job->depended_by) my_free(job->depended_by, job->depended_by_size);
    }

    if(graph->jobs) my_free(graph->jobs, graph->jobs_size);
    if(graph->topo_order) my_free(graph->topo_order, graph->topo_order_size);
    my_free(graph, sizeof(Graph));
}

Graph *build_graph(JsonValue *root){
    if(!root || !json_is_object(root)){
        char msg[] = "error: root is not an object\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        return NULL;
    }

    Graph *graph = (Graph*)my_alloc(sizeof(Graph));
    if(!graph){
        return NULL;
    }
    memset(graph, 0, sizeof(Graph));

    JsonValue *max_conc_json = json_object_get(root, "max_concurrent");
    if(max_conc_json && json_is_number(max_conc_json)){
        graph->max_concurrent = json_as_number(max_conc_json);
    } else{
        graph->max_concurrent = 1;
    }

    JsonValue *jobs_json = json_object_get(root, "jobs");
    if(!jobs_json || !json_is_array(jobs_json)){
        char msg[] = "error: 'jobs' is not an array\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        return NULL;
    }

    graph->jobs_count = json_array_size(jobs_json);

    size_t jobs_alloc_size = graph->jobs_count * sizeof(Job);
    graph->jobs = (Job*)my_alloc(jobs_alloc_size);
    graph->jobs_size = jobs_alloc_size;
    memset(graph->jobs, 0, jobs_alloc_size);

    for(int i = 0; i < graph->jobs_count; i++){
        JsonValue *job_json = json_array_get(jobs_json, i);
        Job *job = &graph->jobs[i];

        JsonValue *id_json = json_object_get(job_json, "id");
        JsonValue *command_json = json_object_get(job_json, "command");
        JsonValue *mutex_json = json_object_get(job_json, "mutex");

        if(id_json && json_is_string(id_json)){
            job->id = my_strdup(json_as_string(id_json), &job->id_size);
        } else{
            char msg[] = "error: job without 'id'\n";
            write(STDERR_FILENO, msg, sizeof(msg) - 1);
            free_graph(graph);
            return NULL;
        }

        if(command_json && json_is_string(command_json)){
            job->command = my_strdup(json_as_string(command_json), &job->command_size);
        } else{
            char msg[] = "error: job without 'command'\n";
            write(STDERR_FILENO, msg, sizeof(msg) - 1);
        }

        if(mutex_json && json_is_string(mutex_json)){
            job->mutex_name = my_strdup(json_as_string(mutex_json), &job->mutex_size);
        }
    }

    for(int i = 0; i < graph->jobs_count; i++){
        JsonValue *job_json = json_array_get(jobs_json, i);
        Job *job = &graph->jobs[i];

        JsonValue*deps_json = json_object_get(job_json, "depends_on");
        if(deps_json && json_is_array(deps_json)){
            int dep_count = json_array_size(deps_json);
            job->depends_count = dep_count;

            if(dep_count > 0){
                size_t deps_size = dep_count * sizeof(int);
                job->depends_on = (int*)my_alloc(deps_size);
                job->depends_size = deps_size;

                for(int j = 0; j < dep_count; j++){
                    JsonValue *dep = json_array_get(deps_json, j);
                    if(dep && json_is_string(dep)){
                        int idx = find_job_index(graph, json_as_string(dep));
                        if(idx >= 0){
                            job->depends_on[j] = idx;
                            graph->jobs[idx].depended_by_count++;
                        } else{
                            char msg[] = "error: depend on unknown job\n";
                            write(STDERR_FILENO, msg, sizeof(msg) - 1);
                            job->depends_on[j] = -1;
                        }
                    } else{
                        job->depends_on[j] = -1;
                    }
                }
            }
        }
    }

    for(int i = 0; i < graph->jobs_count; i++){
        Job *job = &graph->jobs[i];
        if(job->depended_by_count > 0){
            size_t sz = job->depended_by_count * sizeof(int);
            job->depended_by = (int*)my_alloc(sz);
            job->depended_by_size = sz;
            job->depended_by_count = 0;
        }
    }

    for(int i = 0; i < graph->jobs_count; i++){
        Job *job = &graph->jobs[i];
        for(int j = 0; j < job->depends_count; j++){
            int from = job->depends_on[j];
            if(from >= 0){
                int pos = graph->jobs[from].depended_by_count++;
                graph->jobs[from].depended_by[pos] = i;
            }
        }
    }
    return graph;
}