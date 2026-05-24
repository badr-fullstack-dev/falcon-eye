#ifndef SIMULATION_H
#define SIMULATION_H

#include "graph.h"

typedef enum {
    SIM_CAPTURE,
    SIM_EVASION,
    SIM_TIMEOUT
} SimStatus;

SimStatus simulation_run(const Graph *g, int police_start,
                         int thief_start, int escape_node);

#endif
