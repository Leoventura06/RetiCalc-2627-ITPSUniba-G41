#if defined WIN32
#include <winsock.h>
#else
#define closesocket close
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netdb.h>
#include <unistd.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFFERSIZE 256

void clearwinsock() {
#if defined WIN32
    WSACleanup();
#endif
}

void errorhandler(const char *msg) {
    perror(msg);
}

int recv_string(int sock, char *buf, int maxlen) {
    int i = 0, n;
    char c;
    while (i < maxlen - 1) {
        n = recv(sock, &c, 1, 0);
        if (n <= 0) return n;
        if (c == '\0') break;
        buf[i++] = c;
    }
    buf[i] = '\0';
    return i;
}

int main(void) {
    char ip[64];
    int port;

#if defined WIN32
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        printf("Errore in WSAStartup()\n");
        return -1;
    }
#endif

    printf("Inserisci l'IP del server: ");
    fflush(stdout);

    if (scanf("%63s", ip) != 1) {
        printf("IP non valido\n");
        clearwinsock();
        return -1;
    }

    printf("Inserisci la porta del server: ");
    fflush(stdout);

    if (scanf("%d", &port) != 1 || port <= 0 || port > 65535) {
        printf("Porta non valida\n");
        clearwinsock();
        return -1;
    }

    int c_socket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (c_socket < 0) {
        errorhandler("Creazione del socket fallita");
        clearwinsock();
        return -1;
    }

    struct sockaddr_in sad;
    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    sad.sin_port = htons(port);
    sad.sin_addr.s_addr = inet_addr(ip);
    if (sad.sin_addr.s_addr == INADDR_NONE) {
        struct hostent *host = gethostbyname(ip);
        if (host == NULL) {
            printf("Impossibile risolvere l'host %s\n", ip);
            closesocket(c_socket);
            clearwinsock();
            return -1;
        }
        memcpy(&sad.sin_addr, host->h_addr_list[0], host->h_length);
    }

    if (connect(c_socket, (struct sockaddr *)&sad, sizeof(sad)) < 0) {
        errorhandler("Connessione fallita");
        closesocket(c_socket);
        clearwinsock();
        return -1;
    }

    printf("Connesso con il server il cui nome IP: %s\n", inet_ntoa(sad.sin_addr));

    char buf[BUFFERSIZE];
    if (recv_string(c_socket, buf, BUFFERSIZE) <= 0) {
        errorhandler("recv() fallita");
        closesocket(c_socket);
        clearwinsock();
        return -1;
    }

    printf("%s\n", buf);

    while (1) {
        int n1, n2, n3;
        printf("Inserisci tre interi n1 n2 n3: ");
        fflush(stdout);
        if (scanf("%d %d %d", &n1, &n2, &n3) != 3) {
            printf("Input non valido\n");
            break;
        }

        int net_nums[3];
        net_nums[0] = (int)htonl((unsigned long)n1);
        net_nums[1] = (int)htonl((unsigned long)n2);
        net_nums[2] = (int)htonl((unsigned long)n3);

        if (send(c_socket, (char *)net_nums, sizeof(net_nums), 0) != (int)sizeof(net_nums)) {
            errorhandler("send() fallita");
            break;
        }

        if (recv_string(c_socket, buf, BUFFERSIZE) <= 0) {
            errorhandler("recv() fallita o connessione chiusa dal server");
            break;
        }

        if (strcmp(buf, "QUIT") == 0) {
            printf("%s\n", buf);
            break;
        }
        printf("Risultato: %s\n", buf);
    }

    closesocket(c_socket);
    clearwinsock();
    return 0;
}