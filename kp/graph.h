#ifndef GRAPH_H
#define GRAPH_H

#include "parser.h"
#include <sys/types.h>

typedef struct{
    char *id;
    size_t id_size;

    char *command;
    size_t command_size;

    char *mutex_name;
    size_t mutex_size;

    int *depends_on;
    int depends_count;
    size_t depends_size;

    int *depended_by;
    int depended_by_count;
    size_t depended_by_size;

    int is_completed;
    int is_running;
    pid_t pid;
    int mutex_held;
} Job;

typedef struct{
    Job *jobs;
    size_t jobs_size;
    int jobs_count;

    int max_concurrent;

    int *topo_order;
    size_t topo_order_size;
    int topo_order_count;
} Graph;

int find_job_index(Graph *graph, const char *id);
void print_graph(Graph *graph);
void free_graph(Graph *graph);

Graph *build_graph(JsonValue *root);

#endif