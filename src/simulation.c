#include "simulation.h"
#include "pathfinding.h"
#include "render.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>

#define SIM_MAX_TICKS 100

static const char *nom(const Graph *g, int id)
{
    return g->nodes[id].name;
}

static void afficher_trajet(const Graph *g, const int *chase, int chase_len,
                            double cout)
{
    if (chase_len < 0) {
        printf("Trajet police -> voleur : aucun (voleur inatteignable)\n");
        return;
    }
    printf("Trajet police -> voleur (cout %.1f s) : ", cout);
    for (int i = 0; i < chase_len; i++) {
        printf("%s[%d]%s", i > 0 ? " -> " : "", chase[i],
               nom(g, chase[i]));
    }
    printf("\n");
}

SimStatus simulation_run(const Graph *g, int police_start,
                         int thief_start, int escape_node)
{

    if (g == NULL ||
        police_start < 0 || police_start >= g->num_nodes ||
        thief_start  < 0 || thief_start  >= g->num_nodes ||
        escape_node  < 0 || escape_node  >= g->num_nodes) {
        printf("Simulation impossible : identifiants invalides.\n");
        return SIM_TIMEOUT;
    }

    printf("\n=== Simulation de poursuite temps reel ===\n");
    printf("Police  : [%d] %s\n", police_start, nom(g, police_start));
    printf("Voleur  : [%d] %s\n", thief_start, nom(g, thief_start));
    printf("Fuite   : [%d] %s\n", escape_node, nom(g, escape_node));

    if (police_start == thief_start) {
        printf("\nCapture immediate : police et voleur au meme carrefour "
               "[%d] %s.\n", police_start, nom(g, police_start));
        return SIM_CAPTURE;
    }

    ShortestPaths *thief_sp = dijkstra(g, thief_start);
    int *route = xmalloc((size_t)g->num_nodes * sizeof(int));
    int route_len = path_reconstruct(thief_sp, escape_node, route, g->num_nodes);
    shortest_paths_destroy(thief_sp);

    if (route_len < 0) {
        printf("\nLe point de fuite [%d] %s est inatteignable depuis le voleur "
               ": pas de simulation.\n", escape_node, nom(g, escape_node));
        free(route);
        return SIM_TIMEOUT;
    }

    int police_pos = police_start;
    int thief_index = 0;

    for (int tick = 1; tick <= SIM_MAX_TICKS; tick++) {
        int thief_pos = route[thief_index];

        ShortestPaths *sp = dijkstra(g, police_pos);
        int *chase = xmalloc((size_t)g->num_nodes * sizeof(int));
        int chase_len = path_reconstruct(sp, thief_pos, chase, g->num_nodes);
        double cout = path_cost(sp, thief_pos);

        printf("\n--- Tick %d ---\n", tick);
        printf("Voleur : [%d] %s (fuit vers [%d] %s)\n",
               thief_pos, nom(g, thief_pos), escape_node, nom(g, escape_node));
        printf("Police : [%d] %s\n", police_pos, nom(g, police_pos));
        afficher_trajet(g, chase, chase_len, cout);

        render_map(g, chase_len >= 0 ? chase : NULL,
                   chase_len >= 0 ? chase_len : 0, police_pos, thief_pos);

        if (chase_len >= 2) {
            police_pos = chase[1];
        }
        free(chase);
        shortest_paths_destroy(sp);

        if (police_pos == thief_pos) {
            printf(">> La police rattrape le voleur.\n");
            printf("\n=== Issue : CAPTURE au tick %d, carrefour [%d] %s. ===\n",
                   tick, thief_pos, nom(g, thief_pos));
            free(route);
            return SIM_CAPTURE;
        }

        if (thief_index < route_len - 1) {
            thief_index++;
        }
        int thief_next = route[thief_index];

        if (thief_index == route_len - 1 && thief_next == escape_node) {
            if (police_pos == thief_next) {
                printf(">> La police l'intercepte au point de fuite.\n");
                printf("\n=== Issue : CAPTURE au tick %d, carrefour [%d] %s. ===\n",
                       tick, thief_next, nom(g, thief_next));
                free(route);
                return SIM_CAPTURE;
            }
            printf(">> Le voleur atteint son point de fuite.\n");
            printf("\n=== Issue : EVASION au tick %d, carrefour [%d] %s. ===\n",
                   tick, escape_node, nom(g, escape_node));
            free(route);
            return SIM_EVASION;
        }

        if (police_pos == thief_next) {
            printf(">> Le voleur tombe sur la police.\n");
            printf("\n=== Issue : CAPTURE au tick %d, carrefour [%d] %s. ===\n",
                   tick, thief_next, nom(g, thief_next));
            free(route);
            return SIM_CAPTURE;
        }
    }

    printf("\n=== Issue : TIMEOUT apres %d ticks (poursuite non resolue). ===\n",
           SIM_MAX_TICKS);
    free(route);
    return SIM_TIMEOUT;
}
