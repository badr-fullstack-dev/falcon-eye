#include "analysis.h"
#include "pathfinding.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>

int graph_bfs(const Graph *g, int source, bool *visited)
{
    if (g == NULL || visited == NULL ||
        source < 0 || source >= g->num_nodes) {
        return 0;
    }

    int n = g->num_nodes;
    for (int i = 0; i < n; i++) {
        visited[i] = false;
    }

    int *file = xmalloc((size_t)n * sizeof(int));
    int tete = 0, queue = 0;
    int atteints = 0;

    visited[source] = true;
    file[queue++] = source;

    while (tete < queue) {
        int u = file[tete++];
        atteints++;

        for (const Edge *e = g->nodes[u].edges; e != NULL; e = e->next) {
            if (!visited[e->dest]) {
                visited[e->dest] = true;
                file[queue++] = e->dest;
            }
        }
    }

    free(file);
    return atteints;
}

bool graph_is_strongly_connected(const Graph *g)
{
    if (g == NULL || g->num_nodes <= 0) {
        return false;
    }
    int n = g->num_nodes;

    bool *visited = xmalloc((size_t)n * sizeof(bool));

    bool fortement_connexe = true;
    for (int s = 0; s < n && fortement_connexe; s++) {
        if (graph_bfs(g, s, visited) != n) {
            fortement_connexe = false;
        }
    }

    free(visited);
    return fortement_connexe;
}

void connectivity_report(const Graph *g)
{
    if (g == NULL || g->num_nodes <= 0) {
        printf("Rapport de connexite : graphe vide.\n");
        return;
    }
    int n = g->num_nodes;

    printf("\n=== Rapport de connexite du reseau ===\n");
    printf("Carrefours : %d   Rues orientees : %d\n", n, g->num_edges);

    if (graph_is_strongly_connected(g)) {
        printf("Reseau FORTEMENT CONNEXE : depuis n'importe quel carrefour, on\n");
        printf("peut atteindre tous les autres en respectant les sens uniques.\n");
    } else {
        printf("Reseau NON fortement connexe : certains carrefours ne peuvent\n");
        printf("pas atteindre tous les autres (voir le detail ci-dessous).\n");
    }

    printf("\nAccessibilite par carrefour (BFS oriente) :\n");
    bool *visited = xmalloc((size_t)n * sizeof(bool));
    for (int s = 0; s < n; s++) {
        int atteints = graph_bfs(g, s, visited);

        printf("  [%2d] %-22s atteint %d / %d autres carrefours\n",
               s, g->nodes[s].name, atteints - 1, n - 1);
    }
    free(visited);
}

void multi_unit_dispatch(const Graph *g, const int *units, int count,
                         int target)
{
    if (g == NULL || units == NULL || count <= 0 ||
        target < 0 || target >= g->num_nodes) {
        printf("Dispatch impossible : parametres invalides.\n");
        return;
    }

    printf("\n=== Dispatch multi-unites vers [%d] %s ===\n",
           target, g->nodes[target].name);

    int    meilleure = -1;
    double meilleur_cout = INFINITY;
    ShortestPaths *sp_meilleure = NULL;

    for (int i = 0; i < count; i++) {
        int u = units[i];
        if (u < 0 || u >= g->num_nodes) {
            printf("  Unite %d : carrefour [%d] invalide (ignoree).\n", i + 1, u);
            continue;
        }

        ShortestPaths *sp = dijkstra(g, u);
        if (sp == NULL) {
            printf("  Unite %d : calcul impossible (ignoree).\n", i + 1);
            continue;
        }

        double cout = path_cost(sp, target);
        if (isinf(cout)) {
            printf("  Unite %d en [%2d] %-22s : cible INATTEIGNABLE\n",
                   i + 1, u, g->nodes[u].name);
        } else {
            printf("  Unite %d en [%2d] %-22s : %.1f s\n",
                   i + 1, u, g->nodes[u].name, cout);
        }

        if (!isinf(cout) && cout < meilleur_cout) {
            meilleur_cout = cout;
            meilleure = i;
            shortest_paths_destroy(sp_meilleure);
            sp_meilleure = sp;
        } else {
            shortest_paths_destroy(sp);
        }
    }

    if (meilleure < 0) {
        printf("\nAucune unite ne peut atteindre la cible.\n");

        return;
    }

    printf("\n>> Unite la plus rapide : unite %d en [%d] %s (%.1f s).\n",
           meilleure + 1, units[meilleure], g->nodes[units[meilleure]].name,
           meilleur_cout);
    printf("Trajet d'interception :\n");
    path_print(g, sp_meilleure, target);

    shortest_paths_destroy(sp_meilleure);
}

static void ecrire_label_echappe(FILE *f, const char *s)
{
    for (const char *p = s; *p != '\0'; p++) {
        if (*p == '"' || *p == '\\') {
            fputc('\\', f);
        }
        fputc(*p, f);
    }
}

int graph_export_dot(const Graph *g, const char *path)
{
    if (g == NULL || path == NULL) {
        return -1;
    }

    FILE *f = fopen(path, "w");
    if (f == NULL) {
        return -1;
    }

    fprintf(f, "digraph Ville {\n");
    fprintf(f, "    rankdir=LR;\n");
    fprintf(f, "    node [shape=ellipse];\n\n");

    for (int i = 0; i < g->num_nodes; i++) {
        fprintf(f, "    %d [label=\"", i);
        ecrire_label_echappe(f, g->nodes[i].name);
        fprintf(f, "\"];\n");
    }
    fprintf(f, "\n");

    for (int u = 0; u < g->num_nodes; u++) {
        for (const Edge *e = g->nodes[u].edges; e != NULL; e = e->next) {
            fprintf(f, "    %d -> %d [label=\"%.0f s\"];\n",
                    u, e->dest, e->weight);
        }
    }

    fprintf(f, "}\n");
    fclose(f);
    return 0;
}
