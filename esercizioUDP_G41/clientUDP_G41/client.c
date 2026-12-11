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

#define BUFFERSIZE 512

static void clearwinsock(void) {
#if defined WIN32 || defined _WIN32
    WSACleanup();
#endif
}

static void errorhandler(const char *msg) {
    fprintf(stderr, "%s\n", msg);
}

static int read_line(char *buf, int size) {
    if (fgets(buf, size, stdin) == NULL) return 0;
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

static int same_peer(const struct sockaddr_in *a, const struct sockaddr_in *b) {
    return a->sin_addr.s_addr == b->sin_addr.s_addr && a->sin_port == b->sin_port;
}

int main(void) {
    char host[256], portstr[16], buf[BUFFERSIZE];

#if defined WIN32 || defined _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        errorhandler("Errore in WSAStartup()");
        return EXIT_FAILURE;
    }
#endif

    printf("Nome host del server: ");
    if (!read_line(host, sizeof(host)) || host[0] == '\0') {
        errorhandler("Nome host non valido.");
        clearwinsock();
        return EXIT_FAILURE;
    }

    printf("Porta del server: ");
    if (!read_line(portstr, sizeof(portstr))) {
        errorhandler("Porta non valida.");
        clearwinsock();
        return EXIT_FAILURE;
    }

    int port = atoi(portstr);
    if (port <= 0 || port > 65535) {
        errorhandler("Porta non valida.");
        clearwinsock();
        return EXIT_FAILURE;
    }

    struct addrinfo hints, *res = NULL;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(host, NULL, &hints, &res) != 0 || res == NULL) {
        errorhandler("Impossibile risolvere il nome host.");
        clearwinsock();
        return EXIT_FAILURE;
    }

    struct sockaddr_in srv;
    memset(&srv, 0, sizeof(srv));
    srv.sin_family = AF_INET;
    srv.sin_addr = ((struct sockaddr_in *)res->ai_addr)->sin_addr;
    srv.sin_port = htons((unsigned short)port);
    freeaddrinfo(res);

    int sock = (int)socket(PF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock < 0) {
        errorhandler("Creazione della socket fallita.");
        clearwinsock();
        return EXIT_FAILURE;
    }

    const char *hello = "Hello";
    if (sendto(sock, hello, (int)strlen(hello), 0, (struct sockaddr *)&srv, sizeof(srv)) != (int)strlen(hello)) {
        errorhandler("sendto() fallita.");
        closesocket(sock);
        clearwinsock();
        return EXIT_FAILURE;
    }

    struct sockaddr_in from;
    socklen_t fromlen = sizeof(from);
    int n = (int)recvfrom(sock, buf, BUFFERSIZE - 1, 0, (struct sockaddr *)&from, &fromlen);
    if (n < 0 || !same_peer(&from, &srv)) {
        errorhandler("Risposta non valida dal server.");
        closesocket(sock);
        clearwinsock();
        return EXIT_FAILURE;
    }
    buf[n] = '\0';
    printf("%s\n", buf);

    for (;;) {
        printf("Stringa alfanumerica (invio a vuoto per uscire): ");
        if (!read_line(buf, sizeof(buf)) || buf[0] == '\0') break;

        int len = (int)strlen(buf);
        if (sendto(sock, buf, len, 0, (struct sockaddr *)&srv, sizeof(srv)) != len) {
            errorhandler("sendto() fallita.");
            break;
        }

        fromlen = sizeof(from);
        n = (int)recvfrom(sock, buf, BUFFERSIZE - 1, 0, (struct sockaddr *)&from, &fromlen);
        if (n < 0) {
            errorhandler("recvfrom() fallita.");
            break;
        }

        if (!same_peer(&from, &srv)) continue;
        buf[n] = '\0';

        printf("Vocali maiuscole ricevute: ");
        for (int i = 0; i < n; i++) {
            switch (buf[i]) {
                case 'A': case 'E': case 'I': case 'O': case 'U':
                    printf("%c ", buf[i]);
            }
        }
        printf("\n");
    }

    sendto(sock, "", 0, 0, (struct sockaddr *)&srv, sizeof(srv));

    closesocket(sock);
    clearwinsock();
    return EXIT_SUCCESS;
}