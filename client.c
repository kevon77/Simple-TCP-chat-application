// client_win.c
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#include <windows.h>

#define SERVER_IP "127.0.0.1"
#define PORT 9001

SOCKET sock;

DWORD WINAPI receive_handler(LPVOID arg) {
    char buffer[2048];
    int bytes_read;

    while ((bytes_read = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_read] = '\0';
        printf("%s", buffer);
    }
    return 0;
}

int main() {
    WSADATA wsa;
    struct sockaddr_in server;
    HANDLE thread;
    char name[32];
    char message[2048];
    char buffer[2048];

    printf("Enter your name: ");
    fgets(name, sizeof(name), stdin);
    name[strcspn(name, "\n")] = 0;

    WSAStartup(MAKEWORD(2, 2), &wsa);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = inet_addr(SERVER_IP);
    server.sin_port = htons(PORT);

    connect(sock, (struct sockaddr *)&server, sizeof(server));
    printf("Connected to server.\n");

    thread = CreateThread(NULL, 0, receive_handler, NULL, 0, NULL);

    while (1) {
        fgets(message, sizeof(message), stdin);
        snprintf(buffer, sizeof(buffer), "%s: %s", name, message);
        send(sock, buffer, strlen(buffer), 0);
    }

    closesocket(sock);
    WSACleanup();
    return 0;
}

