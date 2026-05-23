#include "city_manager.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INS_DIM 50
#define SIZE_PATH 512
#define SIZE_NR_INSP 512

typedef struct Unit{
    char inspector[INS_DIM];
    int total_sev;
}Unit;

int cautare (Unit array[], char insp[], int nr_insp){
    for ( int i =0 ;i<nr_insp;i++){
        if ( strcmp(array[i].inspector,insp) == 0){
            return i;
        }
    }
    return -1;
}


int main(int argc, char *argv[]){
    
    if (argc < 2){
       fprintf(stderr, "Utilizare: %s <nume_district>\n", argv[0]);
       return 1;
    }

    char * d_name = argv[1];

    char path[SIZE_PATH];
    snprintf(path, sizeof(path), "%s/reports.dat", d_name);

    int fd = open(path, O_RDONLY);

    if ( fd == -1){
        fprintf(stderr, "[scorer] Districtul %s nu exista\n", d_name);
        return 1;
    }

    Unit array[SIZE_NR_INSP];
    int index = 0;

    Report r;
    while( read(fd, &r, sizeof(Report)) == sizeof(Report) ){
        int k = cautare(array, r.inspector,index);
        if ( k == -1){
            strcpy(array[index].inspector, r.inspector);
            array[index].total_sev = r.severity;
            index++;
        }
        else{
             array[k].total_sev += r.severity;
        }
    }
    close(fd);
    printf("--- Rezultate district: %s ---\n", d_name);
    for (int i = 0; i < index; i++) {
        printf("Inspector: %s | Scor total: %d\n", array[i].inspector, array[i].total_sev);
    }

    return 0;
}