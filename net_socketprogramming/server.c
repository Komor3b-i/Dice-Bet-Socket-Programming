#include <stdio.h>
#include <stdlib.h>
#include <winsock2.h>
#include <windows.h>
#include <time.h>

#define PORT 8080

// Structure to hold client info
typedef struct {
    SOCKET socket;
    int clientNumber;
} CLIENT_INFO;

// Global client counter
static int clientCount = 0;

// The processGame function handles the game logic and communication with a single client.
void processGame(SOCKET clientSocket, int clientNumber) {
    char buffer[1024];
    int guess, bet, bytesRead;

    while (1) {
        memset(buffer, 0, sizeof(buffer));

        // Read guess and bet from client
        bytesRead = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesRead <= 0) {
            printf("Client #%d disconnected or error occurred. BytesRead: %d, Error: %d\n", clientNumber, bytesRead, WSAGetLastError());
            break;
        }

        // Parse the guess and bet
        sscanf(buffer, "%d %d", &guess, &bet);

        // Game logic
        int dice[3];
        int i;
        float multiplier = 0;

        srand((unsigned)time(NULL));
        for (i = 0; i < 3; i++) {
            dice[i] = (rand() % 6) + 1;
            if (dice[i] == guess) {
                multiplier++;
            }
        }

        if (multiplier == 1) multiplier = 1.75f;
        else if (multiplier == 2) multiplier = 3.0f;
        else if (multiplier == 3) multiplier = 5.0f;
        else multiplier = 0;

        int winnings = (int)(bet * multiplier);

        // Determine win or loss
        const char* resultMessage = (winnings > 0) ? "won" : "lost";

        // Log information on the server side
        printf("Client #%d made a guess of %d with a bet of %d. Dice: %d, %d, %d. Client %s %d coins.\n",
               clientNumber, guess, bet, dice[0], dice[1], dice[2], resultMessage, (winnings > 0) ? winnings : bet);

        // Send response to client
        sprintf(buffer, "Result: Dice rolled %d, %d, %d. You %s %d coins.\n", dice[0], dice[1], dice[2], resultMessage, winnings);
        send(clientSocket, buffer, strlen(buffer), 0);
    }
}

DWORD WINAPI ClientThread(LPVOID lpParam) {
    CLIENT_INFO* clientInfo = (CLIENT_INFO*)lpParam;
    SOCKET clientSocket = clientInfo->socket;
    int clientNumber = clientInfo->clientNumber;

    processGame(clientSocket, clientNumber);

    closesocket(clientSocket);
    free(clientInfo);
    printf("Client #%d disconnected.\n", clientNumber);
    return 0;
}

int main() {
    WSADATA wsaData;
    SOCKET serverSocket, clientSocket;
    struct sockaddr_in server, client;
    int c;

    printf("Initializing Winsock...\n");
    if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0) {
        printf("Failed to initialize Winsock. Error Code: %d\n", WSAGetLastError());
        return 1;
    }
    printf("Winsock initialized.\n");

    // Create socket
    if ((serverSocket = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        printf("Could not create socket. Error Code: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }
    printf("Socket created.\n");

    // Prepare sockaddr_in structure
    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

    // Bind
    if (bind(serverSocket, (struct sockaddr*)&server, sizeof(server)) == SOCKET_ERROR) {
        printf("Bind failed. Error Code: %d\n", WSAGetLastError());
        closesocket(serverSocket);
        WSACleanup();
        return 1;
    }
    printf("Bind successful.\n");

    // Listen for connections
    listen(serverSocket, 3);
    printf("Waiting for incoming connections...\n");

    c = sizeof(struct sockaddr_in);
    while ((clientSocket = accept(serverSocket, (struct sockaddr*)&client, &c)) != INVALID_SOCKET) {
        clientCount++;
        int currentClientNumber = clientCount;
        printf("Connection accepted from %s:%d as Client #%d\n",
               inet_ntoa(client.sin_addr), ntohs(client.sin_port), currentClientNumber);

        // Allocate memory for client info
        CLIENT_INFO* clientInfo = (CLIENT_INFO*)malloc(sizeof(CLIENT_INFO));
        clientInfo->socket = clientSocket;
        clientInfo->clientNumber = currentClientNumber;

        // Create a new thread for each client
        HANDLE hThread;
        DWORD threadId;
        hThread = CreateThread(NULL, 0, ClientThread, (LPVOID)clientInfo, 0, &threadId);
        if (hThread == NULL) {
            printf("Failed to create thread for client #%d. Error: %d\n", currentClientNumber, GetLastError());
            closesocket(clientSocket);
            free(clientInfo);
        } else {
            CloseHandle(hThread); // We don't need the thread handle
        }
    }

    if (clientSocket == INVALID_SOCKET) {
        printf("Accept failed. Error Code: %d\n", WSAGetLastError());
    }

    closesocket(serverSocket);
    WSACleanup();
    return 0;
}

