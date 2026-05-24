#include "ui.h"
#include "graph.h"
#include "pathfinding.h"
#include "knapsack.h"
#include "surveillance.h"
#include "simulation.h"
#include "render.h"
#include "analysis.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>

#define UI_LINE_SIZE 128

static int lire_entier(const char *invite, int min, int max)
{
    char buf[UI_LINE_SIZE];

    for (;;) {
        printf("%s", invite);
        fflush(stdout);

        if (fgets(buf, sizeof(buf), stdin) == NULL) {
            return min - 1;
        }

        char *fin;
        long valeur = strtol(buf, &fin, 10);

        if (fin == buf) {
            printf("  Entree invalide : entrez un nombre entier.\n");
            continue;
        }

        while (isspace((unsigned char)*fin)) {
            fin++;
        }
        if (*fin != '\0') {
            printf("  Entree invalide : caracteres en trop apres le nombre.\n");
            continue;
        }
        if (valeur < min || valeur > max) {
            printf("  Hors limites : attendu entre %d et %d.\n", min, max);
            continue;
        }

        return (int)valeur;
    }
}

static void action_afficher(const Graph *g, const Inventory *inv)
{
    graph_print(g);

    render_map(g, NULL, 0, -1, -1);

    printf("\n=== Inventaire (%d articles) ===\n", inv->count);
    for (int i = 0; i < inv->count; i++) {
        printf("  [%d] %-24s %2d kg  valeur %d\n",
               i, inv->items[i].name, inv->items[i].weight,
               inv->items[i].value);
    }
}

static void action_chemin(const Graph *g)
{
    int n = g->num_nodes;

    int source = lire_entier("Id du carrefour de la POLICE (source) : ", 0, n - 1);
    if (source < 0) {
        printf("Action annulee.\n");
        return;
    }
    int cible = lire_entier("Id du carrefour du VOLEUR (cible)  : ", 0, n - 1);
    if (cible < 0) {
        printf("Action annulee.\n");
        return;
    }

    ShortestPaths *sp = dijkstra(g, source);
    if (sp == NULL) {
        printf("Erreur : calcul de Dijkstra impossible.\n");
        return;
    }

    double cout = path_cost(sp, cible);
    if (isinf(cout)) {
        printf("Le voleur (%s) est INATTEIGNABLE depuis la police (%s).\n",
               graph_get_node(g, cible)->name,
               graph_get_node(g, source)->name);
    } else {

        path_print(g, sp, cible);

        int *trajet = xmalloc((size_t)g->num_nodes * sizeof(int));
        int len = path_reconstruct(sp, cible, trajet, g->num_nodes);
        render_map(g, trajet, len, source, cible);
        free(trajet);
    }

    shortest_paths_destroy(sp);
}

static void action_sac(const Inventory *inv)
{

    int capacite = lire_entier(
        "Capacite du coffre en kg (reference 40) : ", 0, 500);
    if (capacite < 0) {
        printf("Action annulee.\n");
        return;
    }

    KnapsackResult *r = knapsack_dp(inv, capacite);
    if (r == NULL) {
        printf("Erreur : resolution du sac a dos impossible.\n");
        return;
    }

    printf("\nEquipement optimal pour un coffre de %d kg :\n", capacite);
    printf("  Valeur tactique totale : %d\n", r->total_value);
    printf("  Poids total            : %d kg\n", r->total_weight);
    printf("  Articles retenus (%d) :%s\n",
           r->count, r->count == 0 ? " (aucun)" : "");
    for (int i = 0; i < r->count; i++) {
        int idx = r->selected[i];
        printf("    - %-24s (%2d kg, valeur %d)\n",
               inv->items[idx].name, inv->items[idx].weight,
               inv->items[idx].value);
    }

    knapsack_result_destroy(r);
}

static void afficher_couverture(const char *label, const Graph *g,
                                const VertexCover *vc)
{
    printf("\n-- %s --\n", label);
    if (vc == NULL) {
        printf("  (resultat indisponible)\n");
        return;
    }
    printf("  Cameras : %d\n", vc->size);
    printf("  Carrefours equipes :\n");
    for (int i = 0; i < vc->size; i++) {
        int id = vc->vertices[i];
        printf("    - [%d] %s\n", id, graph_get_node(g, id)->name);
    }
    printf("  Couverture valide : %s\n",
           vertex_cover_is_valid(g, vc) ? "oui" : "non");
}

static void action_comparer(const Graph *g)
{
    int n = g->num_nodes;

    int source = lire_entier("Id du carrefour de DEPART (source) : ", 0, n - 1);
    if (source < 0) {
        printf("Action annulee.\n");
        return;
    }
    int cible = lire_entier("Id du carrefour d'ARRIVEE (cible)  : ", 0, n - 1);
    if (cible < 0) {
        printf("Action annulee.\n");
        return;
    }

    pathfinding_compare(g, source, cible);
}

static void action_surveillance(const Graph *g)
{
    printf("Rues a couvrir (aretes non orientees uniques) : %d\n",
           surveillance_count_streets(g));

    VertexCover *vcg = vertex_cover_greedy(g);
    VertexCover *vca = vertex_cover_approx(g);
    VertexCover *vce = vertex_cover_exact(g);

    afficher_couverture("Glouton (max rues non couvertes)", g, vcg);
    afficher_couverture("2-approximation (les deux extremites)", g, vca);
    if (vce != NULL) {
        afficher_couverture("Exact (optimal, branch-and-bound)", g, vce);
    } else {
        printf("\n-- Exact (optimal, branch-and-bound) --\n");
        printf("  graphe trop grand pour la methode exacte\n");
    }

    vertex_cover_destroy(vcg);
    vertex_cover_destroy(vca);
    vertex_cover_destroy(vce);
}

static void action_demo_surveillance(void)
{
    const char *path = "data/district_demo.txt";
    Graph *demo = graph_load(path);
    if (demo == NULL) {
        printf("Erreur : impossible de charger '%s'.\n", path);
        return;
    }

    printf("\nQuartier de demonstration : %d carrefours, %d rues a couvrir.\n",
           demo->num_nodes, surveillance_count_streets(demo));

    VertexCover *vcg = vertex_cover_greedy(demo);
    VertexCover *vca = vertex_cover_approx(demo);
    VertexCover *vce = vertex_cover_exact(demo);

    printf("\n  %-22s : %d cameras\n", "Glouton", vcg->size);
    printf("  %-22s : %d cameras\n", "2-approximation", vca->size);
    if (vce != NULL) {
        printf("  %-22s : %d cameras\n", "Exact (optimal)", vce->size);
    } else {
        printf("  %-22s : graphe trop grand\n", "Exact (optimal)");
    }

    if (vce != NULL) {
        if (vcg->size > vce->size) {
            printf("\nConclusion : le glouton installe %d cameras la ou "
                   "l'optimum n'en demande que %d.\n", vcg->size, vce->size);
        } else {
            printf("\nConclusion : sur ce graphe le glouton atteint deja "
                   "l'optimum (%d cameras).\n", vce->size);
        }
    }

    vertex_cover_destroy(vcg);
    vertex_cover_destroy(vca);
    vertex_cover_destroy(vce);
    graph_destroy(demo);
}

static void action_simulation(const Graph *g)
{
    int n = g->num_nodes;

    int police = lire_entier("Depart de la POLICE : ", 0, n - 1);
    if (police < 0) {
        printf("Action annulee.\n");
        return;
    }
    int voleur = lire_entier("Depart du VOLEUR    : ", 0, n - 1);
    if (voleur < 0) {
        printf("Action annulee.\n");
        return;
    }
    int fuite = lire_entier("Point de FUITE      : ", 0, n - 1);
    if (fuite < 0) {
        printf("Action annulee.\n");
        return;
    }

    simulation_run(g, police, voleur, fuite);
}

static void action_connexite(const Graph *g)
{

    connectivity_report(g);
}

static void action_dispatch(const Graph *g)
{
    int n = g->num_nodes;

    int count = lire_entier("Nombre d'unites de police [1-5] : ", 1, 5);
    if (count < 1) {
        printf("Action annulee.\n");
        return;
    }

    int units[5];
    for (int i = 0; i < count; i++) {
        char invite[64];
        snprintf(invite, sizeof(invite), "Carrefour de l'unite %d : ", i + 1);
        int u = lire_entier(invite, 0, n - 1);
        if (u < 0) {
            printf("Action annulee.\n");
            return;
        }
        units[i] = u;
    }

    int target = lire_entier("Carrefour CIBLE (voleur) : ", 0, n - 1);
    if (target < 0) {
        printf("Action annulee.\n");
        return;
    }

    multi_unit_dispatch(g, units, count, target);
}

static void action_export_dot(const Graph *g)
{
    const char *path = "city.dot";
    if (graph_export_dot(g, path) == 0) {
        printf("Carte exportee dans '%s'.\n", path);
        printf("Visualisation avec Graphviz : dot -Tpng %s -o city.png\n", path);
    } else {
        printf("Erreur : impossible d'ecrire le fichier '%s'.\n", path);
    }
}

static void afficher_menu(void)
{
    printf("\n=== FALCON EYE - IA Tactique de Police ===\n");
    printf("  1. Afficher la carte de la ville et l'inventaire\n");
    printf("  2. Plus court chemin : police -> voleur\n");
    printf("  3. Logistique : equiper le vehicule (sac a dos)\n");
    printf("  4. Surveillance : placer les cameras\n");
    printf("  5. Comparer les algorithmes de plus court chemin\n");
    printf("  6. Demonstration : glouton vs optimal (couverture)\n");
    printf("  7. Simulation de poursuite temps reel\n");
    printf("  8. Analyse de connexite du reseau\n");
    printf("  9. Dispatch : quelle unite intercepte ?\n");
    printf(" 10. Exporter la carte au format Graphviz\n");
    printf("  0. Quitter\n");
}

void ui_run(Graph *g, Inventory *inv)
{
    for (;;) {
        afficher_menu();

        int choix = lire_entier("Votre choix : ", 0, 10);

        if (choix < 0) {
            printf("\nFin de saisie. Fermeture de Falcon Eye.\n");
            break;
        }

        switch (choix) {
            case 1:
                action_afficher(g, inv);
                break;
            case 2:
                action_chemin(g);
                break;
            case 3:
                action_sac(inv);
                break;
            case 4:
                action_surveillance(g);
                break;
            case 5:
                action_comparer(g);
                break;
            case 6:
                action_demo_surveillance();
                break;
            case 7:
                action_simulation(g);
                break;
            case 8:
                action_connexite(g);
                break;
            case 9:
                action_dispatch(g);
                break;
            case 10:
                action_export_dot(g);
                break;
            case 0:
                printf("Fermeture de Falcon Eye. A bientot.\n");
                return;
            default:

                printf("Choix invalide.\n");
                break;
        }
    }
}
