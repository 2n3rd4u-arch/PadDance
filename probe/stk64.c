/* stk64 PID: return addresses of every thread of a 64-bit program, printed as "lr=0x..". Root, arm64 (runs under dyld64). */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <mach/mach.h>
extern kern_return_t mach_vm_read_overwrite(mach_port_t, uint64_t, uint64_t, uint64_t, uint64_t *);
int main(int c, char **v) {
    mach_port_t T; thread_act_array_t th; mach_msg_type_number_t nt; if (task_for_pid(mach_task_self(), atoi(v[1]), &T)) { puts("no task"); return 1; }
    task_threads(T, &th, &nt);
    for (unsigned t = 0; t < nt; t++) {
        uint64_t s[34]; mach_msg_type_number_t m = 68; if (thread_get_state(th[t], 6, (void *)s, &m)) continue;
        printf("STALL\nthread %u\n lr=0x%016llx\n lr=0x%016llx\n", t, s[32] + 4, s[30]); uint64_t f = s[29], w[2], g;
        for (int i = 0; i < 40 && f && !mach_vm_read_overwrite(T, f, 16, (uint64_t)w, &g); i++) { printf(" lr=0x%016llx\n", w[1]); if (w[0] <= f) break; f = w[0]; }
        puts("webkit10");
    }
}
