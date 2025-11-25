#include <stdio.h>
#include <stdlib.h>
#include <winsock2.h>

int main() {
    WSADATA wsa;
    SOCKET s;
    struct sockaddr_in server;
    char server_reply[2000];
    int recv_size, coins = 100, guess, bet, playAgain;

    printf("Initializing Winsock...\n");
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("Failed. Error Code: %d\n", WSAGetLastError());
        return 1;
    }
    printf("Winsock initialized.\n");

    // Create socket
    if ((s = socket(AF_INET, SOCK_STREAM, 0)) == INVALID_SOCKET) {
        printf("Could not create socket. Error Code: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }
    printf("Socket created.\n");

    server.sin_addr.s_addr = inet_addr("192.168.101.101"); // Replace with server IP
    server.sin_family = AF_INET;
    server.sin_port = htons(8080);

    // Connect to server
    if (connect(s, (struct sockaddr*)&server, sizeof(server)) < 0) {
        printf("Connect failed. Error Code: %d\n", WSAGetLastError());
        closesocket(s);
        WSACleanup();
        return 1;
    }
    printf("Connected to server.\n");

    // Game loop
    do {
        printf("You have %d coins.\n", coins);

        // Get guess
        do {
            printf("Enter your guess (1-6): ");
            scanf("%d", &guess);
            if (guess < 1 || guess > 6) {
                printf("Invalid input. Please enter a number between 1 and 6.\n");
            }
        } while (guess < 1 || guess > 6);

        // Get bet
        do {
            printf("Enter your bet amount: ");
            scanf("%d", &bet);
            if (bet > coins || bet <= 0) {
                printf("Invalid bet. You can only bet between 1 and %d coins.\n", coins);
            }
        } while (bet > coins || bet <= 0);

        // Send guess and bet to server
        char message[50];
        sprintf(message, "%d %d", guess, bet);
        if (send(s, message, strlen(message), 0) < 0) {
            printf("Send failed. Error Code: %d\n", WSAGetLastError());
            break;
        }

        // Receive result from server
        if ((recv_size = recv(s, server_reply, sizeof(server_reply) - 1, 0)) == SOCKET_ERROR) {
            printf("Receive failed. Error Code: %d\n", WSAGetLastError());
            break;
        }
        server_reply[recv_size] = '\0';
        printf("%s", server_reply);

        // Update coins
        int winnings = 0;
        sscanf(server_reply, "Result: Dice rolled %*d, %*d, %*d. You won %d coins.", &winnings);
        coins += winnings - bet;

        if (coins <= 0) {
            printf("You have no more coins. Game over!\n");
            break;
        }

        // Play again?
        printf("Do you want to play again? (1 for yes, 0 for no): ");
        scanf("%d", &playAgain);

    } while (playAgain);

    printf("Thanks for playing! You ended with %d coins.\n", coins);

    closesocket(s);
    WSACleanup();
    return 0;
}

