#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>  // ssize_t
#include <sys/socket.h> // send(),recv()
#include <netdb.h>      // gethostbyname()
#include <netinet/in.h>
#include <ctype.h>

// Error function used for reporting issues
void error(const char *msg) {
  perror(msg);
  exit(0);
}

// Set up the address struct
void setupAddressStruct(struct sockaddr_in* address, int portNumber, char* hostname) {
  memset((char*) address, '\0', sizeof(*address)); // Clear out the address struct
  address->sin_family = AF_INET; // The address should be network capable
  address->sin_port = htons(portNumber); // Store the port number

  // Get the DNS entry for this host name
  struct hostent* hostInfo = gethostbyname(hostname);
  if (hostInfo == NULL) {
    fprintf(stderr, "CLIENT: ERROR, no such host\n");
    exit(0);
  }
  // Copy the first IP address from the DNS entry to sin_addr.s_addr
  memcpy((char*) &address->sin_addr.s_addr, hostInfo->h_addr_list[0], hostInfo->h_length);
}

// Function to validate input (only uppercase letters and spaces allowed)
int validateInput(const char *input) {
  for (int i = 0; i < strlen(input); i++) {
    if (!isupper(input[i]) && input[i] != ' ') {
      return 0; // Invalid character found
    }
  }
  return 1; // Input is valid
}

// Function to read a file into a buffer and strip the newline
void readFile(const char *filename, char *buffer, size_t bufferSize) {
  FILE *file = fopen(filename, "r");
  if (file == NULL) {
    fprintf(stderr, "CLIENT: ERROR opening file %s\n", filename);
    exit(1);
  }

  // Read the file into the buffer
  if (fgets(buffer, bufferSize, file) == NULL) {
    fprintf(stderr, "CLIENT: ERROR reading file %s\n", filename);
    fclose(file);
    exit(1);
  }

  // Strip the newline character if present
  buffer[strcspn(buffer, "\n")] = '\0';

  fclose(file);
}

int main(int argc, char *argv[]) {
  int socketFD, charsWritten, charsRead;
  struct sockaddr_in serverAddress;
  char ciphertext[70000], key[70000], buffer[140000];

  // Check usage & args
  if (argc < 4) {
    fprintf(stderr, "USAGE: %s ciphertext key port\n", argv[0]);
    exit(0);
  }

  // Read ciphertext and key from files
  readFile(argv[1], ciphertext, sizeof(ciphertext));
  readFile(argv[2], key, sizeof(key));

  // Validate ciphertext and key
  if (!validateInput(ciphertext)) {
    fprintf(stderr, "CLIENT: Invalid ciphertext\n");
    exit(1);
  }
  if (!validateInput(key)) {
    fprintf(stderr, "CLIENT: Invalid key\n");
    exit(1);
  }
  if (strlen(key) < strlen(ciphertext)) {
    fprintf(stderr, "CLIENT: Key is too short\n");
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

  // Send a char to server
  charsWritten = send(socketFD, "D", 1, 0);

  // Receive confirmation 
  char response;
  charsRead = recv(socketFD, &response, 1, 0);
  if (response != 'D') {
    fprintf(stderr, "CLIENT: ERROR incorrect server\n");
    close(socketFD);
    exit(1);
  }

  // Prepare the message ciphertext + key
  memset(buffer, '\0', sizeof(buffer));
  int written = snprintf(buffer, sizeof(buffer), "%s\n%s", ciphertext, key);
  if (written < 0 || written >= sizeof(buffer)) {
    fprintf(stderr, "CLIENT: ERROR preparing message for server\n");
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