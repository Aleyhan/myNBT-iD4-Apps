// SPDX-License-Identifier: GPL-3.0-only
// parked one-shot helper reading KOMBI 0x0101 trip distance and DME 0x12 19 02 0C fault count
#include "apps/favorites/ram_files.h"
#include "platform/most-dsi/most/client.hpp"
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

namespace most = nbt::most;

namespace {
enum { cluster = 0x0101, fblock_kombi = 0xE0, fkt_travel = 0x511, op_get = 1, op_status = 0xC };
enum { fblock_diag = 0x5F, fkt_diag = 0x1, link_ms = 5000, reply_ms = 2000, limit_s = 15 };

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
int trip_km = -1, dme_faults = -1;

uint64_t nowMs() {
    timespec t = {0, 0};
    clock_gettime(CLOCK_MONOTONIC, &t);
    return uint64_t(t.tv_sec) * 1000 + unsigned(t.tv_nsec) / 1000000;
}

bool acquireLock() {
    const int fd = open(RAM3_FAV_LOCK, O_WRONLY | O_CREAT, 0644);
    if (fd < 0) return false;
    struct flock fl;
    memset(&fl, 0, sizeof fl);
    fl.l_type = F_WRLCK;
    if (fcntl(fd, F_SETLK, &fl) != -1) return true;
    close(fd);
    return false;
}

void onKombi(const most::View& m, void*) {
    if (m.src != cluster || !m.data || m.len < 7) return;
    const int km = (m.data[5] << 8) | m.data[6];
    if (km >= 0xFFFD) return;
    pthread_mutex_lock(&lock);
    trip_km = km;
    pthread_mutex_unlock(&lock);
}

void onDme(const most::View& m, void*) {
    if (!m.data || m.len < 12) return;
    if (m.data[0] != 0xF0 || m.data[1] != 0x63 || m.data[2] != 0x71 || m.data[6] != 0x12) return;
    const unsigned uds_len = (unsigned(m.data[7]) << 8) | m.data[8];
    if (uds_len < 3 || m.len < 9 + uds_len || m.data[9] != 0x59 || m.data[10] != 0x02) return;
    const int count = int((uds_len - 3) / 4);
    pthread_mutex_lock(&lock);
    dme_faults = count;
    pthread_mutex_unlock(&lock);
}

bool publish(int km, int faults) {
    char line[64];
    const int n = snprintf(line, sizeof line, "%llu %d %d\n", (unsigned long long)nowMs(), km, faults);
    if (n <= 0 || n >= int(sizeof line)) return false;
    const int fd = open(RAM3_FAV_STATUS ".new", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return false;
    const bool ok = write(fd, line, size_t(n)) == n;
    return close(fd) == 0 && ok && rename(RAM3_FAV_STATUS ".new", RAM3_FAV_STATUS) == 0;
}

void run(most::Client& client) {
    if (!client.addDevCtrl(fblock_kombi << 8) || !client.addDevCtrl(fblock_diag << 8) ||
        !client.addRoute(fblock_kombi, 0, fkt_travel, op_status, &onKombi, NULL) ||
        !client.addRoute(fblock_diag, 0, fkt_diag, op_status, &onDme, NULL) ||
        !client.start("NBTPROJ_FAVCHK")) return;
    for (unsigned w = 0; client.state() != most::kUp && w < link_ms; w += 20) usleep(20000);
    if (client.state() != most::kUp) return;
    most::Msg km;
    km.txType = 0; km.varTag = 1; km.varVal = 0; km.hdrTag = 0xFFFF;
    km.src = 0; km.dst = cluster; km.fblock = fblock_kombi; km.inst = 0; km.fkt = fkt_travel; km.opType = op_get;
    client.send(km);
    // strictly read-only UDS 19 02 0C (pending|confirmed DTCs) on DME 0x12
    static const uint8_t req[] = {0x63, 0xF0, 0x31, 0x01, 0x0F, 0x0B, 0x12, 0, 3, 0x19, 0x02, 0x0C};
    most::Msg dm;
    dm.txType = 0; dm.varTag = 1; dm.varVal = 0; dm.hdrTag = 0xFFFF;
    dm.src = 0; dm.dst = 0x0101; dm.fblock = fblock_diag; dm.inst = 0; dm.fkt = fkt_diag; dm.opType = 2;
    dm.data.assign(req, req + sizeof req);
    client.send(dm);
    for (unsigned w = 0; w < reply_ms; w += 20) {
        pthread_mutex_lock(&lock);
        const bool done = trip_km >= 0 && dme_faults >= 0;
        pthread_mutex_unlock(&lock);
        if (done) break;
        usleep(20000);
    }
    pthread_mutex_lock(&lock);
    const int k = trip_km, f = dme_faults;
    pthread_mutex_unlock(&lock);
    if (k >= 0 || f >= 0) publish(k, f);
}
}

int main() {
    alarm(limit_s);
    signal(SIGPIPE, SIG_IGN);
    const int sink = open("/dev/null", O_WRONLY);
    if (sink < 0 || dup2(sink, STDOUT_FILENO) < 0) _exit(1);
    if (!acquireLock()) _exit(7);
    static most::Client client;
    run(client);
    _exit(0);
}
