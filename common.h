#ifndef COMMON_H
#define COMMON_H

#include "cJSON.h"          
#include <stdint.h>
#include <time.h>

#define PORT 9999
#define MAGIC "HEALTHMON"
#define SEND_INTERVAL 5
#define STALE_TIMEOUT 20

typedef struct {
    char node_id[32];
    uint64_t seq_num;
    double ts;
    double cpu;
    double memory;
    double disk;
} Telemetry;

cJSON* telemetry_to_json(const Telemetry* t);

#endif