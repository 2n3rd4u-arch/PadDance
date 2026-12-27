/* a5s_wifi_link: exit 0 while en0 is joined to a network, 1 otherwise. For a5s_wifi_dhcp.sh: iOS 6 has no ifconfig to ask. */
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <net/if.h>
#include <unistd.h>
struct media { char name[16]; int current, mask, status, active, count; int *list; };   /* struct ifmediareq; the iOS SDK has no if_media.h */
#define GET_MEDIA _IOWR('i', 56, struct media)
int main(void) {
    struct media m; int s = socket(AF_INET, SOCK_DGRAM, 0);
    memset(&m, 0, sizeof m); strcpy(m.name, "en0");
    return s < 0 || ioctl(s, GET_MEDIA, &m) || (m.status & 3) != 3;   /* 1 = the status is valid, 2 = active */
}
