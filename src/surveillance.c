#include "surveillance.h"
#include "utils.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    int u, v;
} Street;

static Street *build_streets(const Graph *g, int *out_count)
{
    int n = g->num_nodes;

    int cap = g->num_edges > 0 ? g->num_edges : 1;
    Street *streets = xmalloc((size_t)cap * sizeof(Street));
    bool *vue = xcalloc((size_t)n * (size_t)n, sizeof(bool));

    int count = 0;
    for (int u = 0; u < n; u++) {
        for (const Edge *e = g->nodes[u].edges; e != NULL; e = e->next) {
            int v = e->dest;
            if (v == u) {
                continue;
            }
            int a = u < v ? u : v;
            int b = u < v ? v : u;
            if (!vue[a * n + b]) {
                vue[a * n + b] = true;
                streets[count].u = a;
                streets[count].v = b;
                count++;
            }
        }
    }

    free(vue);
    *out_count = count;
    return streets;
}

int surveillance_count_streets(const Graph *g)
{
    if (g == NULL) {
        return 0;
    }
    int count;
    Street *streets = build_streets(g, &count);
    free(streets);
    return count;
}

static VertexCover *make_cover(int n, const bool *in_cover)
{
    int size = 0;
    for (int i = 0; i < n; i++) {
        if (in_cover[i]) {
            size++;
        }
    }

    VertexCover *vc = xmalloc(sizeof(VertexCover));
    vc->size = size;
    vc->in_cover = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(bool));
    for (int i = 0; i < n; i++) {
        vc->in_cover[i] = in_cover[i];
    }
    vc->vertices = size > 0 ? xmalloc((size_t)size * sizeof(int)) : NULL;

    int k = 0;
    for (int i = 0; i < n; i++) {
        if (in_cover[i]) {
            vc->vertices[k++] = i;
        }
    }
    return vc;
}

void vertex_cover_destroy(VertexCover *vc)
{
    if (vc == NULL) {
        return;
    }
    free(vc->vertices);
    free(vc->in_cover);
    free(vc);
}

VertexCover *vertex_cover_greedy(const Graph *g)
{
    if (g == NULL) {
        return NULL;
    }
    int n = g->num_nodes;
    int m;
    Street *streets = build_streets(g, &m);

    bool *covered = xcalloc((size_t)(m > 0 ? m : 1), sizeof(bool));
    bool *in_cover = xcalloc((size_t)(n > 0 ? n : 1), sizeof(bool));
    int *degree = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(int));

    int remaining = m;
    while (remaining > 0) {
        for (int i = 0; i < n; i++) {
            degree[i] = 0;
        }
        for (int j = 0; j < m; j++) {
            if (!covered[j]) {
                degree[streets[j].u]++;
                degree[streets[j].v]++;
            }
        }

        int best = -1, best_degree = 0;
        for (int i = 0; i < n; i++) {
            if (degree[i] > best_degree) {
                best_degree = degree[i];
                best = i;
            }
        }
        if (best < 0) {
            break;
        }

        in_cover[best] = true;
        for (int j = 0; j < m; j++) {
            if (!covered[j] &&
                (streets[j].u == best || streets[j].v == best)) {
                covered[j] = true;
                remaining--;
            }
        }
    }

    VertexCover *vc = make_cover(n, in_cover);
    free(streets);
    free(covered);
    free(in_cover);
    free(degree);
    return vc;
}

VertexCover *vertex_cover_approx(const Graph *g)
{
    if (g == NULL) {
        return NULL;
    }
    int n = g->num_nodes;
    int m;
    Street *streets = build_streets(g, &m);

    bool *covered = xcalloc((size_t)(m > 0 ? m : 1), sizeof(bool));
    bool *in_cover = xcalloc((size_t)(n > 0 ? n : 1), sizeof(bool));

    for (int j = 0; j < m; j++) {
        if (covered[j]) {
            continue;
        }
        int u = streets[j].u;
        int v = streets[j].v;
        in_cover[u] = true;
        in_cover[v] = true;

        for (int k = j; k < m; k++) {
            if (!covered[k] &&
                (streets[k].u == u || streets[k].v == u ||
                 streets[k].u == v || streets[k].v == v)) {
                covered[k] = true;
            }
        }
    }

    VertexCover *vc = make_cover(n, in_cover);
    free(streets);
    free(covered);
    free(in_cover);
    return vc;
}

typedef struct {
    const Street *streets;
    int           m;
    int           n;
    bool         *current;
    bool         *best;
    int           best_size;
} BnbState;

static void bnb(BnbState *st, int current_size)
{

    if (current_size >= st->best_size) {
        return;
    }

    int idx = -1;
    for (int j = 0; j < st->m; j++) {
        if (!(st->current[st->streets[j].u] || st->current[st->streets[j].v])) {
            idx = j;
            break;
        }
    }

    if (idx == -1) {
        st->best_size = current_size;
        memcpy(st->best, st->current, (size_t)st->n * sizeof(bool));
        return;
    }

    int u = st->streets[idx].u;
    int v = st->streets[idx].v;

    st->current[u] = true;
    bnb(st, current_size + 1);
    st->current[u] = false;

    st->current[v] = true;
    bnb(st, current_size + 1);
    st->current[v] = false;
}

VertexCover *vertex_cover_exact(const Graph *g)
{
    if (g == NULL) {
        return NULL;
    }
    int n = g->num_nodes;

    if (n > 32) {
        return NULL;
    }

    VertexCover *vc_greedy = vertex_cover_greedy(g);

    int m;
    Street *streets = build_streets(g, &m);

    bool *current = xcalloc((size_t)(n > 0 ? n : 1), sizeof(bool));
    bool *best = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(bool));
    for (int i = 0; i < n; i++) {
        best[i] = vc_greedy->in_cover[i];
    }

    BnbState st = {
        .streets = streets,
        .m = m,
        .n = n,
        .current = current,
        .best = best,
        .best_size = vc_greedy->size
    };
    bnb(&st, 0);

    VertexCover *vc = make_cover(n, st.best);

    free(streets);
    free(current);
    free(best);
    vertex_cover_destroy(vc_greedy);
    return vc;
}

bool vertex_cover_is_valid(const Graph *g, const VertexCover *vc)
{
    if (g == NULL || vc == NULL) {
        return false;
    }
    int m;
    Street *streets = build_streets(g, &m);

    bool valide = true;
    for (int j = 0; j < m; j++) {
        if (!(vc->in_cover[streets[j].u] || vc->in_cover[streets[j].v])) {
            valide = false;
            break;
        }
    }

    free(streets);
    return valide;
}
