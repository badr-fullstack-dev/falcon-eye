#include "graph.h"
#include "knapsack.h"
#include "ui.h"

#include <stdio.h>

int main(void)
{
    Graph *g = graph_load("data/city_map.txt");
    if (g == NULL) {
        fprintf(stderr, "Erreur : impossible de charger 'data/city_map.txt'.\n");
        return 1;
    }

    Inventory *inv = inventory_load("data/inventory.txt");
    if (inv == NULL) {
        fprintf(stderr, "Erreur : impossible de charger 'data/inventory.txt'.\n");
        graph_destroy(g);
        return 1;
    }

    ui_run(g, inv);

    inventory_destroy(inv);
    graph_destroy(g);
    return 0;
}
