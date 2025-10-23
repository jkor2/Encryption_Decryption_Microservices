#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int main(int argc, char *argv[]) {
    // Determine correct # of arguments.
    if (argc != 2) {
        fprintf(stderr, "Usage: %s keylength\n", argv[0]);
        return 1;
    }
    
    // Convert argument nto integer, stderr print if an error. 
    int keylength = atoi(argv[1]);
    if (keylength <= 0) {
        fprintf(stderr, "Error: keylength must be a positive integer.\n");
        return 1;
    }
    // Seed randomlly based on time.
    srand(time(NULL));
    // Generate key.
    for (int i = 0; i < keylength; i++) {
        // Generate $ 0 - 26.
        int randomValue = rand() % 27; 
        // Get random character. 
        char randomChar = (randomValue == 26) ? ' ' : ('A' + randomValue);
        // Place char into file.
        putchar(randomChar);
    }
    
    // Put new line at end.
    putchar('\n');
    
    return 0;
}
