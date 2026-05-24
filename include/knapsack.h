#ifndef KNAPSACK_H
#define KNAPSACK_H

#define KNAPSACK_DEFAULT_CAPACITY 40

typedef struct {
    char name[64];
    int  weight;
    int  value;
} Item;

typedef struct {
    Item *items;
    int   count;
} Inventory;

typedef struct {
    int   total_value;
    int   total_weight;
    int   count;
    int  *selected;
} KnapsackResult;

Inventory *inventory_load(const char *path);
void       inventory_destroy(Inventory *inv);

KnapsackResult *knapsack_dp(const Inventory *inv, int capacity);
KnapsackResult *knapsack_greedy(const Inventory *inv, int capacity);
KnapsackResult *knapsack_brute_force(const Inventory *inv, int capacity);
void            knapsack_result_destroy(KnapsackResult *r);

#endif
