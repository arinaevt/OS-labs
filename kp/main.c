#include "basic.h"
#include "graph.h"
#include "parser.h"
#include "planner.h"
#include "runner.h"
#include "validator.h"
#include <unistd.h>

int main(int argc, char **argv){
    const char *filename = "config.json";
    if(argc > 1){
        filename = argv[1];
    }

    size_t file_size;
    char *json_string = read_file(filename, &file_size);
    if(!json_string){
        return 1;
    }

    JsonValue *root = json_parse(json_string);
    if(!root){
        char msg[] = "error: JSON parse failed\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        my_free(json_string, file_size);
        return 1;
    }

    Graph *graph = build_graph(root);
    if(!graph){
        char msg[] = "error: build graph\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        my_free(json_string, file_size);
        json_free(root);
        return 1;
    }

    print_graph(graph);

    if(validate_graph(graph) < 0){
        char msg[] = "error: graph validation failed\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        free_graph(graph);
        json_free(root);
        my_free(json_string, file_size);
        return 1;
    }

    int result = run_dag(graph);

    free_graph(graph);
    json_free(root);
    my_free(json_string, file_size);

    if(result == 0){
        return 0;
    } else{
        return 1;
    }
}