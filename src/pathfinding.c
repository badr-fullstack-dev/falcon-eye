#include "pathfinding.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>

typedef struct {
    double key;
    int    node;
} HeapItem;

typedef struct {
    HeapItem *items;
    int       size;
    int       capacity;
} MinHeap;

static MinHeap *heap_create(int capacite_initiale)
{
    if (capacite_initiale < 1) {
        capacite_initiale = 1;
    }
    MinHeap *h = xmalloc(sizeof(MinHeap));
    h->items = xmalloc((size_t)capacite_initiale * sizeof(HeapItem));
    h->size = 0;
    h->capacity = capacite_initiale;
    return h;
}

static void heap_destroy(MinHeap *h)
{
    if (h == NULL) {
        return;
    }
    free(h->items);
    free(h);
}

static bool heap_is_empty(const MinHeap *h)
{
    return h->size == 0;
}

static void heap_push(MinHeap *h, double key, int node)
{

    if (h->size >= h->capacity) {
        h->capacity *= 2;
        h->items = xrealloc(h->items, (size_t)h->capacity * sizeof(HeapItem));
    }

    int i = h->size++;
    h->items[i].key = key;
    h->items[i].node = node;

    while (i > 0) {
        int parent = (i - 1) / 2;
        if (h->items[parent].key <= h->items[i].key) {
            break;
        }
        HeapItem tmp = h->items[parent];
        h->items[parent] = h->items[i];
        h->items[i] = tmp;
        i = parent;
    }
}

static HeapItem heap_pop_min(MinHeap *h)
{
    HeapItem min = h->items[0];

    h->size--;
    h->items[0] = h->items[h->size];

    int i = 0;
    for (;;) {
        int gauche = 2 * i + 1;
        int droite = 2 * i + 2;
        int plus_petit = i;

        if (gauche < h->size &&
            h->items[gauche].key < h->items[plus_petit].key) {
            plus_petit = gauche;
        }
        if (droite < h->size &&
            h->items[droite].key < h->items[plus_petit].key) {
            plus_petit = droite;
        }
        if (plus_petit == i) {
            break;
        }
        HeapItem tmp = h->items[i];
        h->items[i] = h->items[plus_petit];
        h->items[plus_petit] = tmp;
        i = plus_petit;
    }

    return min;
}

ShortestPaths *dijkstra(const Graph *g, int source)
{

    if (g == NULL || source < 0 || source >= g->num_nodes) {
        return NULL;
    }

    int n = g->num_nodes;

    ShortestPaths *sp = xmalloc(sizeof(ShortestPaths));
    sp->source = source;
    sp->count = n;
    sp->relaxations = 0;
    sp->dist = xmalloc((size_t)n * sizeof(double));
    sp->pred = xmalloc((size_t)n * sizeof(int));

    bool *finalise = xcalloc((size_t)n, sizeof(bool));

    for (int i = 0; i < n; i++) {
        sp->dist[i] = INFINITY;
        sp->pred[i] = -1;
    }
    sp->dist[source] = 0.0;

    MinHeap *h = heap_create(g->num_edges > 0 ? g->num_edges : 1);
    heap_push(h, 0.0, source);

    while (!heap_is_empty(h)) {
        HeapItem it = heap_pop_min(h);
        int u = it.node;

        if (it.key > sp->dist[u]) {
            continue;
        }

        if (finalise[u]) {
            continue;
        }
        finalise[u] = true;

        for (const Edge *e = g->nodes[u].edges; e != NULL; e = e->next) {
            sp->relaxations++;
            int v = e->dest;
            double nouvelle_dist = sp->dist[u] + e->weight;
            if (nouvelle_dist < sp->dist[v]) {
                sp->dist[v] = nouvelle_dist;
                sp->pred[v] = u;
                heap_push(h, nouvelle_dist, v);
            }
        }
    }

    heap_destroy(h);
    free(finalise);
    return sp;
}

void shortest_paths_destroy(ShortestPaths *sp)
{
    if (sp == NULL) {
        return;
    }
    free(sp->dist);
    free(sp->pred);
    free(sp);
}

double path_cost(const ShortestPaths *sp, int target)
{
    if (sp == NULL || target < 0 || target >= sp->count) {
        return INFINITY;
    }
    return sp->dist[target];
}

int path_reconstruct(const ShortestPaths *sp, int target, int *out_path,
                     int max_len)
{
    if (sp == NULL || out_path == NULL ||
        target < 0 || target >= sp->count) {
        return -1;
    }

    if (isinf(sp->dist[target])) {
        return -1;
    }

    int len = 0;
    for (int at = target; at != -1; at = sp->pred[at]) {
        len++;
    }
    if (len > max_len) {
        return -1;
    }

    int at = target;
    for (int i = len - 1; i >= 0; i--) {
        out_path[i] = at;
        at = sp->pred[at];
    }

    return len;
}

void path_print(const Graph *g, const ShortestPaths *sp, int target)
{
    if (g == NULL || sp == NULL) {
        return;
    }
    if (target < 0 || target >= sp->count) {
        printf("Cible %d invalide.\n", target);
        return;
    }

    int *path = xmalloc((size_t)sp->count * sizeof(int));
    int len = path_reconstruct(sp, target, path, sp->count);

    if (len < 0) {
        printf("Aucun trajet de %s vers %s : cible inatteignable.\n",
               g->nodes[sp->source].name, g->nodes[target].name);
        free(path);
        return;
    }

    printf("Trajet %s -> %s (cout total %.1f s) :\n",
           g->nodes[sp->source].name, g->nodes[target].name,
           sp->dist[target]);

    for (int i = 0; i < len; i++) {
        int id = path[i];

        printf("  %2d. [%d] %-18s  cumul %7.1f s\n",
               i + 1, id, g->nodes[id].name, sp->dist[id]);
    }

    free(path);
}

ShortestPaths *bellman_ford(const Graph *g, int source)
{
    if (g == NULL || source < 0 || source >= g->num_nodes) {
        return NULL;
    }

    int n = g->num_nodes;

    ShortestPaths *sp = xmalloc(sizeof(ShortestPaths));
    sp->source = source;
    sp->count = n;
    sp->relaxations = 0;
    sp->dist = xmalloc((size_t)n * sizeof(double));
    sp->pred = xmalloc((size_t)n * sizeof(int));

    for (int i = 0; i < n; i++) {
        sp->dist[i] = INFINITY;
        sp->pred[i] = -1;
    }
    sp->dist[source] = 0.0;

    for (int pass = 0; pass < n - 1; pass++) {
        for (int u = 0; u < n; u++) {
            for (const Edge *e = g->nodes[u].edges; e != NULL; e = e->next) {
                sp->relaxations++;

                if (!isinf(sp->dist[u]) &&
                    sp->dist[u] + e->weight < sp->dist[e->dest]) {
                    sp->dist[e->dest] = sp->dist[u] + e->weight;
                    sp->pred[e->dest] = u;
                }
            }
        }
    }

    bool cycle_negatif = false;
    for (int u = 0; u < n; u++) {
        for (const Edge *e = g->nodes[u].edges; e != NULL; e = e->next) {
            sp->relaxations++;
            if (!isinf(sp->dist[u]) &&
                sp->dist[u] + e->weight < sp->dist[e->dest]) {
                cycle_negatif = true;
            }
        }
    }
    if (cycle_negatif) {

        fprintf(stderr,
                "Avertissement : cycle de poids negatif detecte (donnees anormales).\n");
    }

    return sp;
}

static double distance_grille(const Node *a, const Node *b)
{
    double dx = a->x - b->x;
    double dy = a->y - b->y;
    return sqrt(dx * dx + dy * dy);
}

static double calibrer_facteur(const Graph *g)
{
    double c = INFINITY;
    for (int u = 0; u < g->num_nodes; u++) {
        for (const Edge *e = g->nodes[u].edges; e != NULL; e = e->next) {
            double L = distance_grille(&g->nodes[u], &g->nodes[e->dest]);
            if (L > 0.0) {
                double ratio = e->weight / L;
                if (ratio < c) {
                    c = ratio;
                }
            }
        }
    }
    return isinf(c) ? 0.0 : c;
}

ShortestPaths *a_star(const Graph *g, int source, int target)
{
    if (g == NULL || source < 0 || source >= g->num_nodes ||
        target < 0 || target >= g->num_nodes) {
        return NULL;
    }

    int n = g->num_nodes;

    ShortestPaths *sp = xmalloc(sizeof(ShortestPaths));
    sp->source = source;
    sp->count = n;
    sp->relaxations = 0;
    sp->dist = xmalloc((size_t)n * sizeof(double));
    sp->pred = xmalloc((size_t)n * sizeof(int));

    bool *finalise = xcalloc((size_t)n, sizeof(bool));

    for (int i = 0; i < n; i++) {
        sp->dist[i] = INFINITY;
        sp->pred[i] = -1;
    }
    sp->dist[source] = 0.0;

    double c = calibrer_facteur(g);
    const Node *cible = &g->nodes[target];

    MinHeap *h = heap_create(g->num_edges > 0 ? g->num_edges : 1);
    heap_push(h, sp->dist[source] + c * distance_grille(&g->nodes[source], cible),
              source);

    while (!heap_is_empty(h)) {
        HeapItem it = heap_pop_min(h);
        int u = it.node;

        if (finalise[u]) {
            continue;
        }
        finalise[u] = true;

        if (u == target) {
            break;
        }

        for (const Edge *e = g->nodes[u].edges; e != NULL; e = e->next) {
            sp->relaxations++;
            int v = e->dest;
            double nouvelle_dist = sp->dist[u] + e->weight;
            if (nouvelle_dist < sp->dist[v]) {
                sp->dist[v] = nouvelle_dist;
                sp->pred[v] = u;
                heap_push(h, nouvelle_dist + c * distance_grille(&g->nodes[v], cible),
                          v);
            }
        }
    }

    heap_destroy(h);
    free(finalise);
    return sp;
}

static bool meme_cout(double a, double b)
{
    if (isinf(a) && isinf(b)) {
        return true;
    }
    if (isinf(a) || isinf(b)) {
        return false;
    }
    return fabs(a - b) < 1e-6;
}

static void afficher_ligne_compare(const char *nom, const ShortestPaths *sp,
                                   int target, double ref)
{
    double cout = path_cost(sp, target);
    char cout_txt[24];
    if (isinf(cout)) {
        snprintf(cout_txt, sizeof(cout_txt), "inatteignable");
    } else {
        snprintf(cout_txt, sizeof(cout_txt), "%.1f s", cout);
    }
    printf("  %-14s %-16s %14d   %s\n",
           nom, cout_txt, sp->relaxations,
           meme_cout(cout, ref) ? "oui" : "NON");
}

void pathfinding_compare(const Graph *g, int source, int target)
{
    if (g == NULL || source < 0 || source >= g->num_nodes ||
        target < 0 || target >= g->num_nodes) {
        printf("Comparaison impossible : arguments invalides.\n");
        return;
    }

    ShortestPaths *d = dijkstra(g, source);
    ShortestPaths *bf = bellman_ford(g, source);
    ShortestPaths *as = a_star(g, source, target);

    if (d == NULL || bf == NULL || as == NULL) {
        printf("Comparaison impossible : echec d'un algorithme.\n");
        shortest_paths_destroy(d);
        shortest_paths_destroy(bf);
        shortest_paths_destroy(as);
        return;
    }

    double ref = path_cost(d, target);

    printf("\nComparaison %s -> %s :\n",
           g->nodes[source].name, g->nodes[target].name);
    printf("  %-14s %-16s %14s   %s\n",
           "Algorithme", "Cout", "Aretes exam.", "Coherent");
    printf("  ------------------------------------------------------------\n");
    afficher_ligne_compare("Dijkstra", d, target, ref);
    afficher_ligne_compare("Bellman-Ford", bf, target, ref);
    afficher_ligne_compare("A*", as, target, ref);

    printf("\n");
    path_print(g, d, target);

    shortest_paths_destroy(d);
    shortest_paths_destroy(bf);
    shortest_paths_destroy(as);
}
