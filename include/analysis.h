#ifndef ANALYSIS_H
#define ANALYSIS_H

#include "graph.h"
#include <stdbool.h>

int  graph_bfs(const Graph *g, int source, bool *visited);

bool graph_is_strongly_connected(const Graph *g);

void connectivity_report(const Graph *g);

void multi_unit_dispatch(const Graph *g, const int *units, int count,
                         int target);

int  graph_export_dot(const Graph *g, const char *path);

#endif
