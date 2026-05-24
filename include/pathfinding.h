#ifndef PATHFINDING_H
#define PATHFINDING_H

#include "graph.h"

typedef struct {
    int     source;
    int     count;
    double *dist;
    int    *pred;
    int     relaxations;
} ShortestPaths;

ShortestPaths *dijkstra(const Graph *g, int source);

ShortestPaths *bellman_ford(const Graph *g, int source);

ShortestPaths *a_star(const Graph *g, int source, int target);

void pathfinding_compare(const Graph *g, int source, int target);

void shortest_paths_destroy(ShortestPaths *sp);

int path_reconstruct(const ShortestPaths *sp, int target, int *out_path, int max_len);

double path_cost(const ShortestPaths *sp, int target);

void path_print(const Graph *g, const ShortestPaths *sp, int target);

#endif
