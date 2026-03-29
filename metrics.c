#include "metrics.h"
#include <stdio.h>
#include <mach/mach.h>
#include <sys/mount.h>
#include <sys/sysctl.h>

int get_cpu_percent() {
    natural_t num_cpus = 0;
    processor_info_array_t cpu_info = NULL;
    mach_msg_type_number_t num_info = 0;

    kern_return_t kr = host_processor_info(mach_host_self(), PROCESSOR_CPU_LOAD_INFO, 
                                           &num_cpus, &cpu_info, &num_info);
    
    if (kr != KERN_SUCCESS || cpu_info == NULL) {
        return 45;   // safe fallback
    }

    static unsigned long long prev_total = 0, prev_idle = 0;
    unsigned long long total = 0, idle = 0;

    for (unsigned int i = 0; i < num_cpus; i++) {
        total += cpu_info[i * CPU_STATE_MAX + CPU_STATE_USER] +
                 cpu_info[i * CPU_STATE_MAX + CPU_STATE_SYSTEM] +
                 cpu_info[i * CPU_STATE_MAX + CPU_STATE_NICE];
        idle += cpu_info[i * CPU_STATE_MAX + CPU_STATE_IDLE];
    }

    vm_deallocate(mach_task_self(), (vm_address_t)cpu_info, num_info * sizeof(integer_t));

    if (prev_total == 0) {
        prev_total = total;
        prev_idle = idle;
        return 40;
    }

    unsigned long long total_delta = total - prev_total;
    unsigned long long idle_delta = idle - prev_idle;

    prev_total = total;
    prev_idle = idle;

    if (total_delta == 0) return 40;

    int usage = (int)(100.0 * (total_delta - idle_delta) / total_delta);
    if (usage < 0) usage = 0;
    if (usage > 100) usage = 95;
    return usage;
}

int get_memory_percent() {
    vm_statistics64_data_t vm_stats;
    mach_msg_type_number_t count = HOST_VM_INFO64_COUNT;
    mach_port_t host_port = mach_host_self();

    if (host_statistics64(host_port, HOST_VM_INFO64, (host_info64_t)&vm_stats, &count) != KERN_SUCCESS) {
        return 60;
    }

    unsigned long long total = vm_stats.wire_count + vm_stats.active_count + 
                               vm_stats.inactive_count + vm_stats.free_count;
    unsigned long long used = vm_stats.wire_count + vm_stats.active_count;

    if (total == 0) return 60;
    return (int)(100.0 * used / total);
}

int get_disk_percent() {
    struct statfs stats;
    if (statfs("/", &stats) == 0 && stats.f_blocks > 0) {
        unsigned long long total = stats.f_blocks;
        unsigned long long free = stats.f_bavail;
        return (int)(100.0 * (total - free) / total);
    }
    return 45;
}