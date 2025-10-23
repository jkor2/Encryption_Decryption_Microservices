#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>  // ssize_t
#include <sys/socket.h> // send(),recv()
#include <netdb.h>      // gethostbyname()
#include <netinet/in.h>
#include <ctype.h>

/**
* Client code
* 1. Create a socket and connect to the server specified in the command arugments.
* 2. Prompt the user for input and send that input as a message to the server.
* 3. Print the message received from the server and exit the program.
*/

// Error function used for reporting issues
void error(const char *msg) {
  perror(msg);
  exit(0);
}


// Set up the address struct
void setupAddressStruct(struct sockaddr_in* address, int portNumber, char* hostname) {
 
  // Clear out the address struct
  memset((char*) address, '\0', sizeof(*address));  

  // The address should be network capable
  address->sin_family = AF_INET;
  // Store the port number
  address->sin_port = htons(portNumber);


  // Get the DNS entry for this host name
  struct hostent* hostInfo = gethostbyname(hostname);
  if (hostInfo == NULL) {
    fprintf(stderr, "CLIENT: ERROR, no such host\n");
    exit(0);
  }
  // Copy the first IP address from the DNS entry to sin_addr.s_addr
  memcpy((char*) &address->sin_addr.s_addr, hostInfo->h_addr_list[0], hostInfo->h_length);
}


// Validate the input, only allow uppercase and spaces.
int validateInput(const char *input) {
  for (int i = 0; i < strlen(input); i++) {
    // Handle when lowercase and not a space.
    if (!isupper(input[i]) && input[i] != ' ') {
      return 0; 
    }
  }
  // Valid input. 
  return 1; 
}

// Read the file and strip the newline.
void readFile(const char *filename, char *buffer, size_t bufferSize) {
  FILE *file = fopen(filename, "r");
  if (file == NULL) {
    fprintf(stderr, "Error: error on file open - %s\n", filename);
    exit(1);
  }

  // Put file into buffer.
  if (fgets(buffer, bufferSize, file) == NULL) {
    fprintf(stderr, "Error: error when reading file %s\n", filename);
    fclose(file);
    exit(1);
  }

  // Strip the newline when present.
  buffer[strcspn(buffer, "\n")] = '\0';
  fclose(file);
}


int main(int argc, char *argv[]) {
  int socketFD, charsWritten, charsRead;
  struct sockaddr_in serverAddress;
 
  // Arbitrarily large numbers.
  char plaintext[70000], key[70000], buffer[140000]; 


  // Check correct usage.
  if (argc < 4) {
    fprintf(stderr, "USAGE: %s plaintext key port\n", argv[0]);
    exit(0);
  }


  // Read plaintext and key from files.
  readFile(argv[1], plaintext, sizeof(plaintext));
  readFile(argv[2], key, sizeof(key));


  // Validate plaintext and key.
  if (!validateInput(plaintext)) {
    fprintf(stderr, "CLIENT: Invalid plaintext\n");
    exit(1);
  }
  if (!validateInput(key)) {
    fprintf(stderr, "CLIENT: Invalid key\n");
    exit(1);
  }

  // Short Key on enc_client. ****
  if (strlen(key) < strlen(plaintext)) {
    fprintf(stderr, "Error: '%s' is too short\n", argv[2]);
    exit(1);
  }


  // Create a socket
  socketFD = socket(AF_INET, SOCK_STREAM, 0);
  if (socketFD < 0) {
    error("CLIENT: ERROR opening socket");
  }


  // Set up the server address struct
  setupAddressStruct(&serverAddress, atoi(argv[3]), "localhost");


  // Connect to server
  if (connect(socketFD, (struct sockaddr*)&serverAddress, sizeof(serverAddress)) < 0) {
    error("CLIENT: ERROR connecting");
  }


  // Prepping input from plaintext. 
  memset(buffer, '\0', sizeof(buffer));
  int written = snprintf(buffer, sizeof(buffer), "%s\n%s", plaintext, key);
  if (written < 0) { 
    fprintf(stderr, "CLIENT: ERROR prepping plaintext and key for server\n");
    close(socketFD);
    exit(1);
}

  // Send message to server
  charsWritten = send(socketFD, buffer, strlen(buffer), 0);
  if (charsWritten < 0) {
    error("CLIENT: ERROR writing to socket");
  }
  if (charsWritten < strlen(buffer)) {
    fprintf(stderr, "CLIENT: WARNING: Not all data written to socket!\n");
  }

  

  // Get the decrypted message from the server
  memset(buffer, '\0', sizeof(buffer));
  charsRead = recv(socketFD, buffer, sizeof(buffer) - 1, 0);
  if (charsRead < 0) {
    error("CLIENT: ERROR reading from socket");
  }


  // Append a newline to the plaintext
  buffer[charsRead] = '\n';
  buffer[charsRead + 1] = '\0';


  // Print the decrypted message to stdout (or redirect to a file)
  printf("%s", buffer);
  // Close the socket
  close(socketFD);
  return 0;
}

