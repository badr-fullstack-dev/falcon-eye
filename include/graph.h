#ifndef GRAPH_H
#define GRAPH_H

typedef struct Edge {
    int           dest;
    double        distance;
    double        speed_limit;
    double        traffic;
    double        weight;
    struct Edge  *next;
} Edge;

typedef struct {
    int    id;
    char   name[64];
    double x, y;
    Edge  *edges;
} Node;

typedef struct {
    int   num_nodes;
    int   num_edges;
    int   capacity;
    Node *nodes;
} Graph;

double compute_edge_weight(double distance, double speed_limit, double traffic);

Graph *graph_create(int capacite_initiale);
void   graph_destroy(Graph *g);

int    graph_add_node(Graph *g, const char *name, double x, double y);

int    graph_add_edge(Graph *g, int from, int to, double distance,
                      double speed_limit, double traffic);

Graph *graph_load(const char *path);
void   graph_print(const Graph *g);

const Node *graph_get_node(const Graph *g, int id);

#endif
