#include "validator.h"
#include "basic.h"
#include <unistd.h>
#include <string.h>


int dfs(Graph *graph, int v, int *color, int *topo_stack, int *topo_pos){
    color[v] = GRAY;

    for(int i = 0; i < graph->jobs[v].depended_by_count; i++){
        int to = graph->jobs[v].depended_by[i];

        if(color[to] == GRAY){
            return -1;
        }
        if(color[to] == WHITE){
            if(dfs(graph, to, color, topo_stack, topo_pos) < 0){
                return -1;
            }
        }
    }

    topo_stack[(*topo_pos)++] = v;
    color[v] = BLACK;
    return 0;
}

int check_acyclic_and_sort(Graph *graph){
    int n = graph->jobs_count;

    int *color = my_alloc(sizeof(int) * n);
    size_t color_size = n * sizeof(int);
    memset(color, WHITE, color_size);

    int *topo_stack = (int*)my_alloc(sizeof(int) * n);
    size_t topo_stack_size = sizeof(int) * n;
    int topo_pos = 0;

    for(int i = 0; i < n; i++){
        if(color[i] == WHITE){
            if(dfs(graph, i, color, topo_stack, &topo_pos) < 0){
                my_free(color, color_size);
                my_free(topo_stack, topo_stack_size);
                return -1;
            }
        }
    }
    
    graph->topo_order = (int*)my_alloc(topo_stack_size);
    graph->topo_order_size = topo_stack_size;
    graph->topo_order_count = n;

    for(int i = 0; i < n; i++){
        graph->topo_order[i] = topo_stack[n - 1 - i];
    }

    my_free(color, color_size);
    my_free(topo_stack, topo_stack_size);

    return 0;
}

int check_connectivity(Graph *graph){
    int n = graph->jobs_count;
    if(n == 0) return 0;

    int *visited = (int*)my_alloc(n * sizeof(int));
    size_t visited_size = n * sizeof(int);
    memset(visited, 0, visited_size);

    int* queue = (int*)my_alloc(n * sizeof(int));
    size_t queue_size = n * sizeof(int);
    int head = 0;
    int tail = 0;

    queue[tail++] = 0;
    visited[0] = 1;
    int visited_count = 1;

    while(head < tail){
        int v = queue[head++];
        for(int j = 0; j < graph->jobs[v].depends_count; j++){
            int to = graph->jobs[v].depends_on[j];
            if(to >= 0 && !(visited[to])){
                visited[to] = 1;
                queue[tail++] = to;
                visited_count++;
            }
        }

        for(int j = 0; j < graph->jobs[v].depended_by_count; j++){
            int to = graph->jobs[v].depended_by[j];
            if(!visited[to]){
                visited[to] = 1;
                queue[tail++] = to;
                visited_count++;
            }
        }
    }

    my_free(visited, visited_size);
    my_free(queue, queue_size);

    if(visited_count != n){
        return -1;
    }
    return 0;
}

void find_start_end_jobs(Graph *graph){
    int start_count = 0;
    int end_count = 0;

    print_str("Start jobs: ");
    for(int i = 0; i < graph->jobs_count; i++){
        if(graph->jobs[i].depends_count == 0){
            print_str(graph->jobs[i].id);
            print_str(" ");
            start_count++;
        }
    }

    print_str("\nEnd jobs: ");
    for(int i = 0; i < graph->jobs_count; i++){
        if(graph->jobs[i].depended_by_count == 0){
            print_str(graph->jobs[i].id);
            print_str(" ");
            end_count++;
        }
    }

    if(start_count == 0){
        char msg[] = "\nerror: no start jobs!\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
    }
    if(end_count == 0){
        char msg[] = "\nerror: no end jobs!\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
    }
}

int validate_graph(Graph *graph){
    print_str("\nGraph validation\n");

    print_str("Check acyclic: ");
    if(check_acyclic_and_sort(graph) < 0){
        print_str("There is a cycle!\n");
        return -1;
    } else{
        print_str("OK\n");
    }

    print_str("Order: ");
    for(int i = 0; i < graph->topo_order_count; i++){
        print_str(graph->jobs[graph->topo_order[i]].id);
        print_str(" ");
    }

    print_str("\n");

    print_str("Check connectuvuty: ");
    if(check_connectivity(graph) < 0){
        print_str("graph is not connection\n");
        return -1;
    }
    print_str("OK\n");

    find_start_end_jobs(graph);

    print_str("\nRESULT OF VALIDATION: All good\n\n");
    return 0;
}