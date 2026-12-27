// Agents without a board: AGENTS=port listens there, and the real PC helper connects with --port socket://127.0.0.1:port. Time then runs at its real speed.
#include "../../main/agents/agents.h"
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
uint32_t sim_now(void); static int ls_ = -1, fd_ = -1;
void ag_lock(void) {} void ag_unlock(void) {} uint32_t ag_ms(void) { return sim_now(); }
void ag_send(const char *l, int n) { if (fd_ >= 0 && send(fd_, l, n, MSG_NOSIGNAL) < 0) {} if (getenv("AGLOG")) fwrite(l, 1, n, stdout); }
void sim_agents(void)
{
    static int up; const char *e = getenv("AGENTS"); if (!up) { up = 1; ag_init(getpid()); if (e) { ls_ = socket(AF_INET, SOCK_STREAM, 0); int on = 1; setsockopt(ls_, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on); struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons(atoi(e)), .sin_addr.s_addr = htonl(INADDR_LOOPBACK) }; if (bind(ls_, (void *)&a, sizeof a) || listen(ls_, 1)) perror("agents"); fcntl(ls_, F_SETFL, O_NONBLOCK); } }
    if (ls_ >= 0) {
        int f = accept(ls_, NULL, NULL); if (f >= 0) { if (fd_ >= 0) close(fd_); fd_ = f; fcntl(f, F_SETFL, O_NONBLOCK); }
        char b[300]; int n; static unsigned r = 7; while (fd_ >= 0 && (n = recv(fd_, b, sizeof b, 0)) != -1) { if (n <= 0) { close(fd_); fd_ = -1; break; } if (getenv("NOISE")) for (int i = 0; i < n; i++) { r = r * 1103515245 + 12345; if ((r >> 16) % 2500 == 0) b[i] ^= 1 << (r >> 28 & 7); } ag_feed(b, n); if (getenv("NOISE")) ag_send("I (123) wifi: hello\n", 20); }
        usleep(15000);
    }
    static int k; if (++k % 6 == 0) ag_step();
}
