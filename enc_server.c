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
    address->sin_family = AF_INET; // The address should be network capable
    // Store the port number
    address->sin_port = htons(portNumber); 
    // Allow a client at any address to connect to this server
    address->sin_addr.s_addr = INADDR_ANY; 
}


// Encrypt the plain text.
void encryptText(char *plaintext, char *key, char *ciphertext) {
    for (int i = 0; i < strlen(plaintext); i++) {
      
    // Converting to numerical values. 
    int plainChar = (plaintext[i] == ' ') ? 26 : (plaintext[i] - 'A');
    int keyChar = (key[i] == ' ') ? 26 : (key[i] - 'A');

    // Modulo 27 encryption.
    int encryptedChar = (plainChar + keyChar) % 27;


    // Converting back to a character.
    ciphertext[i] = (encryptedChar == 26) ? ' ' : (encryptedChar + 'A');
    }
    
    // New line.
    ciphertext[strlen(plaintext)] = '\0'; 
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


  // Associate the socket to the port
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
      // Close the socket in the child
      close(listenSocket); 

      // Reading plaintext and key from enc_client.
      char buffer[70000];
      memset(buffer, '\0', sizeof(buffer));
      int charsRead = recv(connectionSocket, buffer, sizeof(buffer) - 1, 0);
      if (charsRead < 0) {
        error("ERROR reading from socket");
      }

      // Divide buffer into plaintext and key.
      char *plaintext = strtok(buffer, "\n");
      char *key = strtok(NULL, "\n");

      // Perform encryption.
      char ciphertext[70000];
      encryptText(plaintext, key, ciphertext);


      // Send cipher text back to end_client.
      int charsWritten = send(connectionSocket, ciphertext, strlen(ciphertext), 0);
      if (charsWritten < 0) {
        error("ERROR writing to socket");
      }

      // Close the connection.
      close(connectionSocket); 
      exit(0); 
    } else { 
      // Close parent connection.
      close(connectionSocket); 
    }
  }

  // Close listening socket.
  close(listenSocket); 
  return 0;
}

