#include "knapsack.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <math.h>

#define LINE_BUFFER_SIZE 256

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

Inventory *inventory_load(const char *path)
{
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        return NULL;
    }

    char buf[LINE_BUFFER_SIZE];
    char *ligne = lire_ligne_utile(f, buf, sizeof(buf));

    int n = 0;
    if (ligne == NULL || sscanf(ligne, "ITEMS %d", &n) != 1 || n < 0) {
        fclose(f);
        return NULL;
    }

    Inventory *inv = xmalloc(sizeof(Inventory));
    inv->count = n;

    inv->items = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(Item));

    for (int i = 0; i < n; i++) {
        ligne = lire_ligne_utile(f, buf, sizeof(buf));
        if (ligne == NULL) {
            inventory_destroy(inv);
            fclose(f);
            return NULL;
        }

        char name[64];
        int weight, value;
        if (sscanf(ligne, "%63s %d %d", name, &weight, &value) != 3) {
            inventory_destroy(inv);
            fclose(f);
            return NULL;
        }

        strncpy(inv->items[i].name, name, sizeof(inv->items[i].name) - 1);
        inv->items[i].name[sizeof(inv->items[i].name) - 1] = '\0';
        inv->items[i].weight = weight;
        inv->items[i].value = value;
    }

    fclose(f);
    return inv;
}

void inventory_destroy(Inventory *inv)
{
    if (inv == NULL) {
        return;
    }
    free(inv->items);
    free(inv);
}

static KnapsackResult *result_from_chosen(const Inventory *inv,
                                          const bool *chosen)
{
    int n = inv->count;
    int cnt = 0, total_value = 0, total_weight = 0;
    for (int i = 0; i < n; i++) {
        if (chosen[i]) {
            cnt++;
            total_value += inv->items[i].value;
            total_weight += inv->items[i].weight;
        }
    }

    KnapsackResult *r = xmalloc(sizeof(KnapsackResult));
    r->count = cnt;
    r->total_value = total_value;
    r->total_weight = total_weight;

    r->selected = cnt > 0 ? xmalloc((size_t)cnt * sizeof(int)) : NULL;

    int k = 0;
    for (int i = 0; i < n; i++) {
        if (chosen[i]) {
            r->selected[k++] = i;
        }
    }
    return r;
}

void knapsack_result_destroy(KnapsackResult *r)
{
    if (r == NULL) {
        return;
    }
    free(r->selected);
    free(r);
}

KnapsackResult *knapsack_dp(const Inventory *inv, int capacity)
{
    if (inv == NULL) {
        return NULL;
    }
    if (capacity < 0) {
        capacity = 0;
    }
    int n = inv->count;

    int **dp = xmalloc((size_t)(n + 1) * sizeof(int *));
    for (int i = 0; i <= n; i++) {
        dp[i] = xcalloc((size_t)(capacity + 1), sizeof(int));
    }

    for (int i = 1; i <= n; i++) {
        int w = inv->items[i - 1].weight;
        int v = inv->items[i - 1].value;
        for (int c = 0; c <= capacity; c++) {
            int sans = dp[i - 1][c];
            if (w <= c) {
                int avec = dp[i - 1][c - w] + v;
                dp[i][c] = avec > sans ? avec : sans;
            } else {
                dp[i][c] = sans;
            }
        }
    }

    bool *chosen = xcalloc((size_t)(n > 0 ? n : 1), sizeof(bool));
    int c = capacity;
    for (int i = n; i >= 1; i--) {
        if (dp[i][c] != dp[i - 1][c]) {
            chosen[i - 1] = true;
            c -= inv->items[i - 1].weight;
        }
    }

    KnapsackResult *r = result_from_chosen(inv, chosen);

    for (int i = 0; i <= n; i++) {
        free(dp[i]);
    }
    free(dp);
    free(chosen);
    return r;
}

typedef struct {
    double ratio;
    int    idx;
} RatioEntry;

static int compare_ratio_desc(const void *a, const void *b)
{
    const RatioEntry *ra = a;
    const RatioEntry *rb = b;
    if (ra->ratio < rb->ratio) {
        return 1;
    }
    if (ra->ratio > rb->ratio) {
        return -1;
    }
    return 0;
}

KnapsackResult *knapsack_greedy(const Inventory *inv, int capacity)
{
    if (inv == NULL) {
        return NULL;
    }
    if (capacity < 0) {
        capacity = 0;
    }
    int n = inv->count;

    RatioEntry *order = xmalloc((size_t)(n > 0 ? n : 1) * sizeof(RatioEntry));
    for (int i = 0; i < n; i++) {
        order[i].idx = i;

        order[i].ratio = inv->items[i].weight > 0
                       ? (double)inv->items[i].value / inv->items[i].weight
                       : INFINITY;
    }
    qsort(order, (size_t)n, sizeof(RatioEntry), compare_ratio_desc);

    bool *chosen = xcalloc((size_t)(n > 0 ? n : 1), sizeof(bool));
    int load = 0;
    for (int k = 0; k < n; k++) {
        int i = order[k].idx;
        if (load + inv->items[i].weight <= capacity) {
            chosen[i] = true;
            load += inv->items[i].weight;
        }
    }

    KnapsackResult *r = result_from_chosen(inv, chosen);
    free(order);
    free(chosen);
    return r;
}

KnapsackResult *knapsack_brute_force(const Inventory *inv, int capacity)
{
    if (inv == NULL) {
        return NULL;
    }
    if (capacity < 0) {
        capacity = 0;
    }
    int n = inv->count;

    bool *chosen = xcalloc((size_t)(n > 0 ? n : 1), sizeof(bool));

    if (n <= 62) {
        unsigned long long total = 1ULL << n;
        unsigned long long best_mask = 0;
        int best_value = -1;

        for (unsigned long long mask = 0; mask < total; mask++) {
            int w = 0, v = 0;
            for (int j = 0; j < n; j++) {
                if (mask & (1ULL << j)) {
                    w += inv->items[j].weight;
                    v += inv->items[j].value;
                }
            }
            if (w <= capacity && v > best_value) {
                best_value = v;
                best_mask = mask;
            }
        }

        for (int j = 0; j < n; j++) {
            if (best_mask & (1ULL << j)) {
                chosen[j] = true;
            }
        }
    }

    KnapsackResult *r = result_from_chosen(inv, chosen);
    free(chosen);
    return r;
}
