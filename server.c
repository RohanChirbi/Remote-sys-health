#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <time.h>
#include "common.h"
#include "metrics.h"

#define MAX_NODES 64
#define PORT 9999
#define MAGIC "HEALTHMON"
#define STALE_TIMEOUT 20

typedef struct {
    char node_id[32];
    uint64_t last_seq;
    time_t last_ts;
    double last_cpu, last_mem, last_disk;
    int last_status;
} NodeState;

NodeState nodes[MAX_NODES];
int node_count = 0;

int find_or_create_node(const char* node_id) {
    for (int i = 0; i < node_count; i++) {
        if (strcmp(nodes[i].node_id, node_id) == 0) return i;
    }
    if (node_count < MAX_NODES) {
        strcpy(nodes[node_count].node_id, node_id);
        nodes[node_count].last_ts = time(NULL);
        nodes[node_count].last_status = 0;
        return node_count++;
    }
    return -1;
}

int evaluate_alerts(double cpu, double mem, double disk) {
    if (cpu > 90.0 || mem > 92.0 || disk > 95.0) return 2;
    if (cpu > 81.0 || mem > 82.8 || disk > 85.5) return 1;
    return 0;
}

void log_alert(const char* node_id, int status, const char* msg) {
    FILE* f = fopen("alerts.log", "a");
    if (f) {
        fprintf(f, "%ld | %s | %s | %s\n", time(NULL), node_id,
                (status == 2 ? "CRIT" : status == 1 ? "WARN" : "OK"), msg);
        fclose(f);
    }
}

int main() {
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in addr = { .sin_family = AF_INET, 
                                .sin_port = htons(PORT), 
                                .sin_addr.s_addr = INADDR_ANY };
    bind(sock, (struct sockaddr*)&addr, sizeof(addr));

    printf("🚀 C Aggregation Server started on port %d\n", PORT);
    printf("Waiting for agents to send metrics...\n\n");

    fd_set readfds;
    struct timeval tv;

    while (1) {
        FD_ZERO(&readfds);
        FD_SET(sock, &readfds);
        tv.tv_sec = 2;      // 2 second timeout so we can print "waiting"
        tv.tv_usec = 0;

        int ret = select(sock + 1, &readfds, NULL, NULL, &tv);

        if (ret == 0) {
            // Timeout - print status occasionally
            printf("."); fflush(stdout);   // shows server is alive
            continue;
        }

        if (ret < 0) continue;

        if (FD_ISSET(sock, &readfds)) {
            char buf[1024];
            struct sockaddr_in client;
            socklen_t len = sizeof(client);

            int n = recvfrom(sock, buf, sizeof(buf)-1, 0, (struct sockaddr*)&client, &len);
            if (n <= 0) continue;
            buf[n] = '\0';

            printf("\n📥 Received packet from agent\n");

            cJSON* root = cJSON_Parse(buf);
            if (!root) {
                printf("  Failed to parse JSON\n");
                continue;
            }

            if (!cJSON_GetObjectItem(root, "magic") || 
                strcmp(cJSON_GetObjectItem(root, "magic")->valuestring, MAGIC) != 0) {
                printf("  Invalid magic\n");
                cJSON_Delete(root);
                continue;
            }

            const char* type = cJSON_GetObjectItem(root, "type")->valuestring;
            const char* node_id = cJSON_GetObjectItem(root, "node_id")->valuestring;

            printf("  Type: %s | Node: %s\n", type, node_id);

            if (strcmp(type, "TELEMETRY") == 0) {
                cJSON* m = cJSON_GetObjectItem(root, "metrics");
                double cpu = cJSON_GetObjectItem(m, "cpu")->valuedouble;
                double mem = cJSON_GetObjectItem(m, "memory")->valuedouble;
                double disk = cJSON_GetObjectItem(m, "disk")->valuedouble;

                int idx = find_or_create_node(node_id);
                if (idx >= 0) {
                    int current_status = evaluate_alerts(cpu, mem, disk);

                    nodes[idx].last_seq = cJSON_GetObjectItem(root, "seq_num")->valueint;
                    nodes[idx].last_ts = time(NULL);
                    nodes[idx].last_cpu = cpu;
                    nodes[idx].last_mem = mem;
                    nodes[idx].last_disk = disk;

                    if (current_status != nodes[idx].last_status) {
                        char alert_msg[256];
                        snprintf(alert_msg, sizeof(alert_msg), "CPU:%.1f%% MEM:%.1f%% DISK:%.1f%%", cpu, mem, disk);
                        printf("🚨 ALERT [%s] %s → %s\n", node_id, alert_msg,
                               (current_status == 2 ? "CRIT" : current_status == 1 ? "WARN" : "OK"));
                        log_alert(node_id, current_status, alert_msg);
                        nodes[idx].last_status = current_status;
                    }
                }

                printf("  Metrics received - CPU: %.1f%%, MEM: %.1f%%, DISK: %.1f%%\n", cpu, mem, disk);
            }

            cJSON_Delete(root);
        }
    }
    return 0;
}