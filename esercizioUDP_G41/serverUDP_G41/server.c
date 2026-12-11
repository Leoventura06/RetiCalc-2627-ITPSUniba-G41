#if defined WIN32 || defined _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#define closesocket close
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define DEFAULT_PORT 48000
#define BUFFERSIZE   512
#define MAX_CLIENTS  64

static struct sockaddr_in clients[MAX_CLIENTS];
static int used[MAX_CLIENTS];
static int next_slot = 0;

static void clearwinsock(void) {
#if defined WIN32 || defined _WIN32
    WSACleanup();
#endif
}

static void errorhandler(const char *msg) {
    fprintf(stderr, "%s\n", msg);
}

static int find_client(const struct sockaddr_in *a) {
    for (int i = 0; i < MAX_CLIENTS; i++)
        if (used[i] && clients[i].sin_addr.s_addr == a->sin_addr.s_addr && clients[i].sin_port == a->sin_port)
            return i;

    return -1;
}

static void add_client(const struct sockaddr_in *a) {
    clients[next_slot] = *a;
    used[next_slot] = 1;
    next_slot = (next_slot + 1) % MAX_CLIENTS;
}

static void to_upper_vowels(char *s) {
    for (; *s; s++) {
        switch (*s) {
            case 'a': case 'e': case 'i': case 'o': case 'u':
                *s = (char)toupper((unsigned char)*s);
                break;
        }
    }
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    if (argc > 1) port = atoi(argv[1]);
    if (port <= 0 || port > 65535) {
        errorhandler("Porta non valida.");
        return EXIT_FAILURE;
    }

#if defined WIN32 || defined _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        errorhandler("Errore in WSAStartup()");
        return EXIT_FAILURE;
    }
#endif

    int sock = (int)socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) {
        errorhandler("Creazione della socket fallita.");
        clearwinsock();
        return EXIT_FAILURE;
    }

    struct sockaddr_in srv;
    memset(&srv, 0, sizeof(srv));
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = htonl(INADDR_ANY);
    srv.sin_port = htons((unsigned short)port);

    if (bind(sock, (struct sockaddr *)&srv, sizeof(srv)) < 0) {
        errorhandler("bind() fallita.");
        closesocket(sock);
        clearwinsock();

        return EXIT_FAILURE;
    }

    printf("Server in ascolto sulla porta %d...\n", port);
    for (;;) {
        char buf[BUFFERSIZE];
        struct sockaddr_in cl;
        socklen_t cllen = sizeof(cl);

        int n = (int)recvfrom(sock, buf, BUFFERSIZE - 1, 0, (struct sockaddr *)&cl, &cllen);
        if (n < 0) {
            errorhandler("recvfrom() fallita.");
            continue;
        }
        buf[n] = '\0';

        int idx = find_client(&cl);

        if (idx < 0) {
            char host[NI_MAXHOST];
            if (getnameinfo((struct sockaddr *)&cl, cllen, host, sizeof(host), NULL, 0, 0) != 0) strcpy(host, inet_ntoa(cl.sin_addr));

            printf("MSG \"%s\" ricevuto dal client con nomehost: %s\n", buf, host);
            add_client(&cl);
            const char *ok = "OK";
            if (sendto(sock, ok, (int)strlen(ok), 0, (struct sockaddr *)&cl, cllen) != (int)strlen(ok)) errorhandler("sendto() fallita.");
        } else if (n == 0) {
            used[idx] = 0;
        } else {
            to_upper_vowels(buf);
            if (sendto(sock, buf, n, 0, (struct sockaddr *)&cl, cllen) != n) errorhandler("sendto() fallita.");
        }
    }

    closesocket(sock);
    clearwinsock();
    return EXIT_SUCCESS;
}