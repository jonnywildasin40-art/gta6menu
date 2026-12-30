/* Serves the menu prototype over HTTP. It does not touch any game. */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include "menu_html.h"

#define PORT 8080

#ifdef PS5_BUILD
typedef struct { char unused[45]; char message[3075]; } notify_t;
int sceKernelSendNotificationRequest(int, notify_t *, size_t, int);
int sceUserServiceInitialize(void *);
int sceSystemServiceLaunchWebBrowser(const char *, void *);
#endif

static void notify(const char *text) {
#ifdef PS5_BUILD
  notify_t n;
  memset(&n, 0, sizeof n);
  snprintf(n.message, sizeof n.message, "%s", text);
  sceKernelSendNotificationRequest(0, &n, sizeof n, 0);
#endif
  puts(text);
}

static void open_browser(void) {
#ifdef PS5_BUILD
  sceUserServiceInitialize(0);
  if (sceSystemServiceLaunchWebBrowser("http://127.0.0.1:8080/", 0) != 0)
    notify("GTA6 menu: could not open the PS5 browser");
#endif
}

static void send_all(int fd, const void *buf, size_t len) {
  const char *p = buf;
  while (len > 0) {
    ssize_t n = send(fd, p, len, 0);
    if (n <= 0) return;
    p += n;
    len -= (size_t)n;
  }
}

int main(void) {
  signal(SIGPIPE, SIG_IGN);
  int s = socket(AF_INET, SOCK_STREAM, 0), yes = 1;
  struct sockaddr_in a;
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_addr.s_addr = htonl(INADDR_ANY);
  a.sin_port = htons(PORT);
  setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
  if (s < 0 || bind(s, (struct sockaddr *)&a, sizeof a) || listen(s, 8)) {
    /* Usually an earlier copy is still running, so just show it. */
    notify("GTA6 menu: port 8080 is in use, opening it");
    open_browser();
    return 0;
  }
  notify("GTA6 menu running: open http://<PS5 IP>:8080");
  open_browser();

  for (;;) {
    int c = accept(s, NULL, NULL);
    if (c < 0) break;
    struct timeval tv = {2, 0};
    setsockopt(c, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
    char req[2048] = {0};
    if (recv(c, req, sizeof req - 1, 0) > 0) {
      if (!strncmp(req, "GET /quit ", 10)) {
        close(c);
        break;
      }
      char head[160];
      int n = snprintf(head, sizeof head,
          "HTTP/1.1 200 OK\r\nContent-Type: text/html; charset=utf-8\r\n"
          "Content-Length: %zu\r\nConnection: close\r\n\r\n", sizeof menu_html);
      send_all(c, head, (size_t)n);
      send_all(c, menu_html, sizeof menu_html);
    }
    close(c);
  }
  close(s);
  notify("GTA6 menu stopped");
  return 0;
}
