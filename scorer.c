#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char *argv[]){
    
    if (argc < 2){
       fprintf(stderr, "Utilizare: %s <nume_district>\n", argv[0]);
       return 1;
    }

    char * d_name = argv[1];

    return 0;
}