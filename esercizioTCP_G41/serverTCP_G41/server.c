#if defined WIN32
#include <winsock.h>
#else
#define closesocket close
#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <unistd.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_PORT 27015
#define QLEN 5
#define BUFFERSIZE 256

void clearwinsock() {
#if defined WIN32
    WSACleanup();
#endif
}

void errorhandler(const char *msg) {
    perror(msg);
}

int recv_all(int sock, char *buf, int len) {
    int total = 0, n;
    while (total < len) {
        n = recv(sock, buf + total, len - total, 0);
        if (n <= 0) return n;
        total += n;
    }
    return total;
}

int send_string(int sock, const char *s) {
    int len = (int)strlen(s) + 1;
    return (send(sock, s, len, 0) == len) ? 0 : -1;
}

int main(int argc, char *argv[]) {
    int port = DEFAULT_PORT;
    if (argc > 1) {
        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            printf("Numero di porta non valido: %s\n", argv[1]);
            return -1;
        }
    }

#if defined WIN32
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        printf("Errore in WSAStartup()\n");
        return -1;
    }
#endif

    int server_socket = socket(PF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (server_socket < 0) {
        errorhandler("Creazione del socket fallita");
        clearwinsock();
        return -1;
    }

    struct sockaddr_in sad;
    memset(&sad, 0, sizeof(sad));
    sad.sin_family = AF_INET;
    sad.sin_addr.s_addr = inet_addr("127.0.0.1");
    sad.sin_port = htons(port);

    if (bind(server_socket, (struct sockaddr *)&sad, sizeof(sad)) < 0) {
        errorhandler("bind() fallita");
        closesocket(server_socket);
        clearwinsock();
        return -1;
    }

    if (listen(server_socket, QLEN) < 0) {
        errorhandler("listen() fallita");
        closesocket(server_socket);
        clearwinsock();
        return -1;
    }

    printf("Server in ascolto sulla porta %d...\n", port);

    while (1) {
        struct sockaddr_in cad;
#if defined WIN32
        int client_len = sizeof(cad);
#else
        socklen_t client_len = sizeof(cad);
#endif
        int client_socket = accept(server_socket, (struct sockaddr *)&cad, &client_len);
        if (client_socket < 0) {
            errorhandler("accept() fallita");
            continue;
        }

        printf("Connesso con il client il cui nome IP: %s\n", inet_ntoa(cad.sin_addr));

        if (send_string(client_socket, "connessione avvenuta") != 0) {
            errorhandler("send() fallita");
            closesocket(client_socket);
            continue;
        }

        while (1) {
            int net_nums[3];
            int r = recv_all(client_socket, (char *)net_nums, sizeof(net_nums));
            if (r <= 0) {
                printf("Client disconnesso.\n\n");
                break;
            }

            int n1 = (int)ntohl(net_nums[0]);
            int n2 = (int)ntohl(net_nums[1]);
            int n3 = (int)ntohl(net_nums[2]);
            int res = n1 + n2 - n3;

            printf("la somma di %d+%d-%d=%d\n", n1, n2, n3, res);

            char reply[BUFFERSIZE];
            if (res == 100) strcpy(reply, "QUIT");
            else sprintf(reply, "%d", res);

            if (send_string(client_socket, reply) != 0) {
                errorhandler("send() fallita");
                break;
            }

            if (res == 100) {
                printf("Inviato QUIT, chiusura connessione col client.\n\n");
                break;
            }
        }

        closesocket(client_socket);
    }

    closesocket(server_socket);
    clearwinsock();
    return 0;
}