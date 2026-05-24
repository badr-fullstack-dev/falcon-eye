#include "graph.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define GRAPH_MIN_CAPACITY 4

#define LINE_BUFFER_SIZE 256

double compute_edge_weight(double distance, double speed_limit, double traffic)
{

    if (traffic < 0.0) {
        traffic = 0.0;
    }
    if (traffic > 0.95) {
        traffic = 0.95;
    }

    double effective_speed_kmh = speed_limit * (1.0 - traffic);
    double speed_m_s = effective_speed_kmh * 1000.0 / 3600.0;

    return distance / speed_m_s;
}

Graph *graph_create(int capacite_initiale)
{
    Graph *g = xmalloc(sizeof(Graph));

    if (capacite_initiale < GRAPH_MIN_CAPACITY) {
        capacite_initiale = GRAPH_MIN_CAPACITY;
    }

    g->num_nodes = 0;
    g->num_edges = 0;
    g->capacity = capacite_initiale;

    g->nodes = xcalloc((size_t)capacite_initiale, sizeof(Node));

    return g;
}

void graph_destroy(Graph *g)
{
    if (g == NULL) {
        return;
    }

    for (int i = 0; i < g->num_nodes; i++) {
        Edge *e = g->nodes[i].edges;
        while (e != NULL) {
            Edge *suivant = e->next;
            free(e);
            e = suivant;
        }
    }

    free(g->nodes);
    free(g);
}

int graph_add_node(Graph *g, const char *name, double x, double y)
{

    if (g->num_nodes >= g->capacity) {
        int nouvelle_capacite = g->capacity * 2;
        g->nodes = xrealloc(g->nodes,
                            (size_t)nouvelle_capacite * sizeof(Node));
        g->capacity = nouvelle_capacite;
    }

    int id = g->num_nodes;
    Node *n = &g->nodes[id];

    n->id = id;

    strncpy(n->name, name, sizeof(n->name) - 1);
    n->name[sizeof(n->name) - 1] = '\0';
    n->x = x;
    n->y = y;
    n->edges = NULL;

    g->num_nodes++;
    return id;
}

int graph_add_edge(Graph *g, int from, int to, double distance,
                    double speed_limit, double traffic)
{

    if (from < 0 || from >= g->num_nodes ||
        to < 0 || to >= g->num_nodes) {
        return -1;
    }

    Edge *e = xmalloc(sizeof(Edge));
    e->dest = to;
    e->distance = distance;
    e->speed_limit = speed_limit;
    e->traffic = traffic;
    e->weight = compute_edge_weight(distance, speed_limit, traffic);

    e->next = g->nodes[from].edges;
    g->nodes[from].edges = e;

    g->num_edges++;
    return 0;
}

static char *lire_ligne_utile(FILE *f, char *buf, int size)
{
    while (fgets(buf, size, f) != NULL) {
        char *p = buf;
        while (*p == ' ' || *p == '\t') {
            p++;
        }

        if (*p == '\0' || *p == '\n' || *p == '\r' || *p == '#') {
            continue;
        }
        return p;
    }
    return NULL;
}

Graph *graph_load(const char *path)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        return NULL;
    }

    char buf[LINE_BUFFER_SIZE];
    char *ligne;

    ligne = lire_ligne_utile(f, buf, sizeof(buf));
    int num_nodes = 0;
    if (ligne == NULL || sscanf(ligne, "NODES %d", &num_nodes) != 1 ||
        num_nodes < 0) {
        fclose(f);
        return NULL;
    }

    Graph *g = graph_create(num_nodes > 0 ? num_nodes : GRAPH_MIN_CAPACITY);

    for (int i = 0; i < num_nodes; i++) {
        ligne = lire_ligne_utile(f, buf, sizeof(buf));
        if (ligne == NULL) {
            graph_destroy(g);
            fclose(f);
            return NULL;
        }

        int id;
        char name[64];
        double x, y;

        if (sscanf(ligne, "%d %63s %lf %lf", &id, name, &x, &y) != 4) {
            graph_destroy(g);
            fclose(f);
            return NULL;
        }

        graph_add_node(g, name, x, y);
    }

    ligne = lire_ligne_utile(f, buf, sizeof(buf));
    int num_edges = 0;
    if (ligne == NULL || sscanf(ligne, "EDGES %d", &num_edges) != 1 ||
        num_edges < 0) {
        graph_destroy(g);
        fclose(f);
        return NULL;
    }

    for (int i = 0; i < num_edges; i++) {
        ligne = lire_ligne_utile(f, buf, sizeof(buf));
        if (ligne == NULL) {
            graph_destroy(g);
            fclose(f);
            return NULL;
        }

        int from, to, bidirectionnel;
        double distance, speed_limit, traffic;
        if (sscanf(ligne, "%d %d %lf %lf %lf %d",
                   &from, &to, &distance, &speed_limit, &traffic,
                   &bidirectionnel) != 6) {
            graph_destroy(g);
            fclose(f);
            return NULL;
        }

        if (graph_add_edge(g, from, to, distance, speed_limit, traffic) != 0) {

            graph_destroy(g);
            fclose(f);
            return NULL;
        }

        if (bidirectionnel == 1) {
            if (graph_add_edge(g, to, from, distance, speed_limit,
                               traffic) != 0) {
                graph_destroy(g);
                fclose(f);
                return NULL;
            }
        }
    }

    fclose(f);
    return g;
}

void graph_print(const Graph *g)
{
    if (g == NULL) {
        return;
    }

    printf("=== Falcon Eye : carte de la ville ===\n");
    printf("Sommets (carrefours) : %d\n", g->num_nodes);
    printf("Aretes orientees     : %d\n", g->num_edges);
    printf("Capacite du tableau  : %d\n", g->capacity);
    printf("\nListe d'adjacence (poids = temps de trajet en secondes) :\n");

    for (int i = 0; i < g->num_nodes; i++) {
        const Node *n = &g->nodes[i];
        printf("\n[%d] %s  (x=%.1f, y=%.1f)\n", n->id, n->name, n->x, n->y);

        if (n->edges == NULL) {
            printf("    (aucune arete sortante)\n");
            continue;
        }

        for (Edge *e = n->edges; e != NULL; e = e->next) {
            const char *nom_dest = g->nodes[e->dest].name;
            printf("    -> [%d] %-18s  %6.0f m  %4.0f km/h  trafic %.2f  "
                   "= %7.1f s\n",
                   e->dest, nom_dest, e->distance, e->speed_limit,
                   e->traffic, e->weight);
        }
    }
}

const Node *graph_get_node(const Graph *g, int id)
{
    if (g == NULL || id < 0 || id >= g->num_nodes) {
        return NULL;
    }
    return &g->nodes[id];
}
