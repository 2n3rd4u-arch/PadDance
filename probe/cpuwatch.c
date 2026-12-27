/* cpuwatch SECONDS: twice a second, the programs that use more than 5% of one core */
#include <mach/mach_time.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
int proc_listpids(uint32_t, uint32_t, void *, int); int proc_pidinfo(int, int, uint64_t, void *, int); int proc_name(int, void *, uint32_t);
struct ti { uint64_t vsize, rsize, user, sys, tu, ts; int32_t x[12]; };
static uint64_t old[100000];
int main(int c, char **v) {
    mach_timebase_info_data_t tb; mach_timebase_info(&tb); setvbuf(stdout, 0, _IOLBF, 0); uint64_t t0 = mach_absolute_time();
    for (int k = 0, n = atoi(v[1]) * 2; k < n; k++) {
        int p[1024], m = proc_listpids(1, 0, p, sizeof p) / 4; uint64_t t = mach_absolute_time(); char line[600] = ""; double el = t - t0; t0 = t;
        for (int i = 0; i < m; i++) { struct ti q; if (p[i] <= 0 || p[i] >= 100000 || proc_pidinfo(p[i], 4, 0, &q, sizeof q) < (int)sizeof q) continue;
            uint64_t s = q.user + q.sys; double pc = old[p[i]] ? (s - old[p[i]]) * 100. / el : 0; old[p[i]] = s;
            if (pc > 5 && strlen(line) < 500) { char nm[64] = "?"; proc_name(p[i], nm, 64); sprintf(line + strlen(line), " %s %.0f", nm, pc); } }
        time_t w = time(0); struct tm *l = localtime(&w); if (k && *line) printf("%02d:%02d:%02d%s\n", l->tm_hour, l->tm_min, l->tm_sec, line);
        usleep(500000);
    }
}
