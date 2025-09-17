// server_win.c
#define _WINSOCK_DEPRECATED_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <winsock2.h>
#include <windows.h>

#define PORT 9001
#define MAX_CLIENTS 100

SOCKET clients[MAX_CLIENTS];
int client_count = 0;
CRITICAL_SECTION client_mutex;

DWORD WINAPI handle_client(LPVOID client_socket_ptr);

void broadcast(const char* message, SOCKET sender_socket) {
    EnterCriticalSection(&client_mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i] != sender_socket) {
            send(clients[i], message, strlen(message), 0);
        }
    }
    LeaveCriticalSection(&client_mutex);
}

int main() {
    WSADATA wsa;
    SOCKET server_socket, client_socket;
    struct sockaddr_in server, client;
    int c;
    HANDLE thread;

    InitializeCriticalSection(&client_mutex);

    WSAStartup(MAKEWORD(2, 2), &wsa);

    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    bind(server_socket, (struct sockaddr *)&server, sizeof(server));
    listen(server_socket, 3);

    printf("Server listening on port %d...\n", PORT);

    c = sizeof(struct sockaddr_in);
    while ((client_socket = accept(server_socket, (struct sockaddr *)&client, &c)) != INVALID_SOCKET) {
        EnterCriticalSection(&client_mutex);
        if (client_count < MAX_CLIENTS) {
            clients[client_count++] = client_socket;
            thread = CreateThread(NULL, 0, handle_client, (void*)&client_socket, 0, NULL);
        } else {
            printf("Max clients reached\n");
            closesocket(client_socket);
        }
        LeaveCriticalSection(&client_mutex);
    }

    closesocket(server_socket);
    WSACleanup();
    return 0;
}

DWORD WINAPI handle_client(LPVOID client_socket_ptr) {
    SOCKET client_socket = *(SOCKET *)client_socket_ptr;
    char buffer[2048];
    int bytes_read;

    while ((bytes_read = recv(client_socket, buffer, sizeof(buffer) - 1, 0)) > 0) {
        buffer[bytes_read] = '\0';
        printf("Received: %s", buffer);
        broadcast(buffer, client_socket);
    }

    // Remove client
    EnterCriticalSection(&client_mutex);
    for (int i = 0; i < client_count; i++) {
        if (clients[i] == client_socket) {
            for (int j = i; j < client_count - 1; j++) {
                clients[j] = clients[j + 1];
            }
            client_count--;
            break;
        }
    }
    LeaveCriticalSection(&client_mutex);

    closesocket(client_socket);
    return 0;
}
