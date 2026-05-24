#ifndef SURVEILLANCE_H
#define SURVEILLANCE_H

#include "graph.h"
#include <stdbool.h>

typedef struct {
    int  *vertices;
    int   size;
    bool *in_cover;
} VertexCover;

VertexCover *vertex_cover_greedy(const Graph *g);
VertexCover *vertex_cover_approx(const Graph *g);

VertexCover *vertex_cover_exact(const Graph *g);

void         vertex_cover_destroy(VertexCover *vc);

bool         vertex_cover_is_valid(const Graph *g, const VertexCover *vc);

int          surveillance_count_streets(const Graph *g);

#endif
