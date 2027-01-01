#ifndef SYSINFO_H
#define SYSINFO_H

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <time.h>
#include <poll.h>
#include <errno.h>
#include <ifaddrs.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/reboot.h>

/* Kiolvassa az első nem-loopback hálózati interfész nevét és IPv4 címét */
static inline void lekerdez_halozat(char *iface_sor, size_t iface_meret, char *ip_sor, size_t ip_meret) {
    struct ifaddrs *ifaddr, *ifa;
    snprintf(iface_sor, iface_meret, "INTERFESZ: NINCS");
    snprintf(ip_sor, ip_meret, "IP CIM: 0.0.0.0");

    if (getifaddrs(&ifaddr) == -1) return;

    for (ifa = ifaddr; ifa != NULL; ifa = ifa->ifa_next) {
        if (ifa->ifa_addr == NULL) continue;
        if (ifa->ifa_addr->sa_family == AF_INET && strcmp(ifa->ifa_name, "lo") != 0) {
            char ip[INET_ADDRSTRLEN];
            struct sockaddr_in *sa = (struct sockaddr_in *)ifa->ifa_addr;
            inet_ntop(AF_INET, &(sa->sin_addr), ip, sizeof(ip));
            snprintf(iface_sor, iface_meret, "INTERFESZ: %s", ifa->ifa_name);
            snprintf(ip_sor, ip_meret, "IP CIM: %s", ip);
            break;
        }
    }
    freeifaddrs(ifaddr);
}

/* Valódi TCP socket alapú hálózati teszt és válaszidő mérés (8.8.8.8:53) */
static inline int tesztel_halozat(char *eredmeny_sor, size_t meret) {
    struct timespec t1, t2;
    clock_gettime(CLOCK_MONOTONIC, &t1);

    int sock = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK, 0);
    if (sock < 0) {
        snprintf(eredmeny_sor, meret, "HIBA: SOCKET");
        return 0;
    }

    struct sockaddr_in cel;
    memset(&cel, 0, sizeof(cel));
    cel.sin_family = AF_INET;
    cel.sin_port = htons(53);
    inet_pton(AF_INET, "8.8.8.8", &cel.sin_addr);

    int res = connect(sock, (struct sockaddr *)&cel, sizeof(cel));
    int sikeres = 0;

    if (res == 0) {
        sikeres = 1;
    } else if (errno == EINPROGRESS) {
        struct pollfd pfd = { .fd = sock, .events = POLLOUT };
        if (poll(&pfd, 1, 1500) > 0) {
            int err = 0;
            socklen_t len = sizeof(err);
            if (getsockopt(sock, SOL_SOCKET, SO_ERROR, &err, &len) == 0 && err == 0) {
                sikeres = 1;
            }
        }
    }

    close(sock);
    clock_gettime(CLOCK_MONOTONIC, &t2);

    long ms = (t2.tv_sec - t1.tv_sec) * 1000L + (t2.tv_nsec - t1.tv_nsec) / 1000000L;
    if (sikeres) {
        snprintf(eredmeny_sor, meret, "ONLINE (%ld MS)", ms);
        return 1;
    } else {
        snprintf(eredmeny_sor, meret, "OFFLINE / NINCS NET");
        return 0;
    }
}

/* Rendszer újraindítása vagy leállítása valódi Linux kernel hívással */
static inline void rendszer_energia(int ujrainditas) {
    sync();
    if (ujrainditas) reboot(RB_AUTOBOOT);
    else reboot(RB_POWER_OFF);
}

#endif
