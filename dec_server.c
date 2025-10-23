#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <ctype.h>

// Error function used for reporting issues
void error(const char *msg) {
  perror(msg);
  exit(1);
}

// Set up the address struct for the server socket
void setupAddressStruct(struct sockaddr_in* address, int portNumber) {
    // Clear out the address struct
    memset((char*) address, '\0', sizeof(*address)); 
    // The address should be network capable
    address->sin_family = AF_INET; 
    // Store the port number
    address->sin_port = htons(portNumber); 
    // Allow any incoming address
    address->sin_addr.s_addr = INADDR_ANY; 
}

// Decrypt the cipher. 
void decryptText(char *ciphertext, char *key, char *plaintext) {
  for (int i = 0; i < strlen(ciphertext); i++) {
    // Convert to numerical values.
    int cipherChar = (ciphertext[i] == ' ') ? 26 : (ciphertext[i] - 'A');
    int keyChar = (key[i] == ' ') ? 26 : (key[i] - 'A');

    // Modulo 27 decryption.
    int decryptedChar = (cipherChar - keyChar + 27) % 27;

    // Convert back to a character.
    plaintext[i] = (decryptedChar == 26) ? ' ' : (decryptedChar + 'A');
  }
  plaintext[strlen(ciphertext)] = '\0'; // Null-terminate the plaintext
}

int main(int argc, char *argv[]) {
    int listenSocket, connectionSocket;
    struct sockaddr_in serverAddress, clientAddress;
    socklen_t sizeOfClientInfo = sizeof(clientAddress);

    // Check usage & args
    if (argc < 2) {
        fprintf(stderr, "USAGE: %s port\n", argv[0]);
        exit(1);
    }

    // Create the socket that will listen for connections
    listenSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (listenSocket < 0) {
        error("ERROR opening socket");
    }

    // Set up the address struct for the server socket
    setupAddressStruct(&serverAddress, atoi(argv[1]));

    // Associate the socket with the port
    if (bind(listenSocket, (struct sockaddr *)&serverAddress, sizeof(serverAddress)) < 0) {
        error("ERROR on binding");
    }

    // Start listening for connetions. Allow up to 5 connections to queue up
    listen(listenSocket, 5);

    // Accept a connection, blocking if one is not available until one connects
    while (1) {
        // Accept the connection request. creates a connection socket
        connectionSocket = accept(listenSocket, (struct sockaddr *)&clientAddress, &sizeOfClientInfo);
        if (connectionSocket < 0) {
            error("ERROR on accept");
        }

        // Fork a new process -- handling connection.
        pid_t pid = fork();
        if (pid < 0) {
            error("ERROR on fork");
        }

        if (pid == 0) { 
            // Close the socket in the child.
            close(listenSocket); 

            // Receive handshake char from client.  
            char handshake;
            int charsRead = recv(connectionSocket, &handshake, 1, 0);
            if (handshake != 'D') {
                close(connectionSocket);
                exit(1); 
            }
            // Send char back to confrim server 
            if (send(connectionSocket, "D", 1, 0) < 0) {
                error("ERROR writing handshake to socket");
            }

            // Read ciphertext and key from the dec_client.
            char buffer[70000];
            memset(buffer, '\0', sizeof(buffer));
            charsRead = recv(connectionSocket, buffer, sizeof(buffer) - 1, 0);
            if (charsRead < 0) {
                error("ERROR reading from socket");
            }

            // Divide buffer into ciphertext and key
            char *ciphertext = strtok(buffer, "\n");
            char *key = strtok(NULL, "\n");

            if (strlen(key) < strlen(ciphertext)) {
                fprintf(stderr, "SERVER: Key is too short\n");
                exit(1);
            }

            // Perform decryption.
            char plaintext[70000];
            decryptText(ciphertext, key, plaintext);

            // Send plaintext back to the dec_client.
            int charsWritten = send(connectionSocket, plaintext, strlen(plaintext), 0);
            if (charsWritten < 0) {
                error("ERROR writing to socket");
            }

            // Close the connection.
            close(connectionSocket);
            exit(0); 
        } else {
            // Close the parent connection.
            close(connectionSocket); 
        }
    }

    // Close listening socket.
    close(listenSocket); 
    return 0;
}