#ifndef VALIDATOR_H
#define VALIDATOR_H

#include "graph.h"

#define WHITE 0
#define GRAY 1
#define BLACK 2


int check_acyclic_and_sort(Graph *graph);
int check_connectivity(Graph *graph);
void find_start_end_jobs(Graph *graph);
int validate_graph(Graph *graph);

#endif