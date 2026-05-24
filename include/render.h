#ifndef RENDER_H
#define RENDER_H

#include "graph.h"

void render_map(const Graph *g, const int *highlight, int highlight_len,
                int police, int voleur);

#endif
