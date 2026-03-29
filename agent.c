#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include "common.h"
#include "metrics.h"

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <node_id>\n", argv[0]);
        return 1;
    }

    srand(time(NULL) ^ getpid());   // Different random seed per agent

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    struct sockaddr_in serv_addr = { .sin_family = AF_INET, 
                                     .sin_port = htons(PORT) };
    inet_pton(AF_INET, "127.0.0.1", &serv_addr.sin_addr);

    uint64_t seq = 0;

    printf("Agent %s started - sending metrics every %d seconds\n", argv[1], SEND_INTERVAL);

    while (1) {
        Telemetry t = {0};
        strcpy(t.node_id, argv[1]);
        t.seq_num = seq;
        t.ts = time(NULL);

        // Base metrics + small random variation per node
        t.cpu = get_cpu_percent() + (rand() % 15) - 5;      // ±5% variation
        t.memory = get_memory_percent() + (rand() % 20) - 8; // ±8% variation
        t.disk = get_disk_percent() + (rand() % 10) - 3;    // ±3% variation

        // Clamp values between 0 and 100
        if (t.cpu < 0) t.cpu = 5;
        if (t.cpu > 100) t.cpu = 95;
        if (t.memory < 0) t.memory = 10;
        if (t.memory > 100) t.memory = 98;
        if (t.disk < 0) t.disk = 5;
        if (t.disk > 100) t.disk = 95;

        cJSON* json = telemetry_to_json(&t);
        char* str = cJSON_PrintUnformatted(json);

        sendto(sock, str, strlen(str), 0, (struct sockaddr*)&serv_addr, sizeof(serv_addr));

        printf("Sent from %s → CPU: %.1f%%  MEM: %.1f%%  DISK: %.1f%%\n", 
               argv[1], t.cpu, t.memory, t.disk);

        free(str);
        cJSON_Delete(json);

        seq++;
        sleep(SEND_INTERVAL);
    }
    return 0;
}