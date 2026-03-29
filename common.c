#include "common.h"

cJSON* telemetry_to_json(const Telemetry* t) {
    cJSON* root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "magic", MAGIC);
    cJSON_AddStringToObject(root, "type", "TELEMETRY");
    cJSON_AddStringToObject(root, "node_id", t->node_id);
    cJSON_AddNumberToObject(root, "ts", t->ts);
    cJSON_AddNumberToObject(root, "seq_num", (double)t->seq_num);

    cJSON* metrics = cJSON_CreateObject();
    cJSON_AddNumberToObject(metrics, "cpu", t->cpu);
    cJSON_AddNumberToObject(metrics, "memory", t->memory);
    cJSON_AddNumberToObject(metrics, "disk", t->disk);
    cJSON_AddItemToObject(root, "metrics", metrics);

    return root;
}