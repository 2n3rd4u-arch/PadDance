/* stk NAME [all]: where the threads of a 32-bit program are now: image + offset of every frame. Root, armv7. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mach/mach.h>
#include <sys/sysctl.h>
extern int proc_listpids(unsigned, unsigned, void *, int), proc_name(int, void *, unsigned);
static mach_port_t T; struct im { unsigned base; char n[128]; } I[900]; static int nI;
static int rd(unsigned a, void *b, unsigned n) { vm_size_t g = n; return vm_read_overwrite(T, a, n, (vm_address_t)b, &g) || g != n; }
static void pr(unsigned a) { int k = -1; for (int i = 0; i < nI; i++) if (I[i].base <= a && (k < 0 || I[i].base > I[k].base)) k = i; printf("  %08x %s + 0x%x\n", a, k < 0 ? "?" : strrchr(I[k].n, '/') ? strrchr(I[k].n, '/') + 1 : I[k].n, k < 0 ? 0 : (a & ~1) - I[k].base); }
int main(int c, char **v) {
    int p[2000], n = proc_listpids(1, 0, p, sizeof p) / 4, pid = 0; char nm[64];
    for (int i = 0; i < n; i++) { nm[0] = 0; if (p[i] > 0 && proc_name(p[i], nm, 64) > 0 && !strcmp(nm, v[1])) pid = p[i]; }
    if (!pid || task_for_pid(mach_task_self(), pid, &T)) { printf("no task (pid %d)\n", pid); return 1; }
    struct task_dyld_info d; mach_msg_type_number_t m = TASK_DYLD_INFO_COUNT; unsigned h[3];
    if (!task_info(T, TASK_DYLD_INFO, (void *)&d, &m) && !rd((unsigned)d.all_image_info_addr, h, 12)) for (unsigned i = 0; i < h[1] && nI < 900; i++) { unsigned e[3]; if (rd(h[2] + i * 12, e, 12)) break; I[nI].base = e[0]; for (int k = 0; k < 127; k++) if (rd(e[1] + k, I[nI].n + k, 1) || !I[nI].n[k]) break; nI++; }
    thread_act_array_t th; mach_msg_type_number_t nt; task_threads(T, &th, &nt); printf("pid %d, %u threads, %d images\n", pid, nt, nI);
    for (unsigned t = 0; t < nt && (t < 1 || c > 2); t++) { unsigned s[17]; m = 17; if (thread_get_state(th[t], 1, (void *)s, &m)) continue; printf("thread %u\n", t); pr(s[15]); pr(s[14]); unsigned f = s[7], w[2]; for (int i = 0; i < 45 && f && !rd(f, w, 8); i++) { pr(w[1]); if (w[0] <= f) break; f = w[0]; } }
}
