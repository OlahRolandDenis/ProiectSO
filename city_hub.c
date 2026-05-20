#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <string.h>

#define SIZE_COM 256
#define SIZE_BUF 1024

void start_monitor(){
     int pipen[2];
    //pipe[1] capatul de scriere;
    //pipe[0] capatul de citire

    //apelam functia pipe pentru a crea pipeul
    if (pipe(pipen) == -1) {
        perror("[hub] Eroare la crearea pipe-ului");
        return;
    }

    pid_t pid1 = fork();
    //veriifcam ca fork sa nu esueze
    if (pid1 == -1) {
        perror("[hub] Eroare fork 1");
        close(pipen[0]);
        close(pipen[1]);
        return;
    }
     
    if(pid1 == 0){

        // hub_mon doar citeste ce scrie monitor
        //copil acum suntem in hub_mon
        pid_t pid2 = fork();

        if (pid2 == -1) {
            perror("[hub_mon] Eroare fork 2 pentru nepot");
            close(pipen[0]);
            close(pipen[1]);
            exit(1);
        }

        if(pid2 == 0){
            //copil acum suntem in monitor_reports

            dup2(pipen[1], STDOUT_FILENO); // inlocuiteste canalul 1 stdout cu capatul de scriere de la pipe
            close(pipen[0]);
            close(pipen[1]);

            execl("./monitor_reports", "./monitor_reports", NULL);

            //partea asta de cod nu se executa daca execl merge
            perror("[monitor] Eroare execl"); // 
            exit(1);
        }
        else{
            close(pipen[1]);

            char buffer[SIZE_BUF];
            int bytes_read;

            printf("[hub_mon] Pornit. Monitorizez țeava...\n");

            while ((bytes_read = read(pipen[0], buffer, sizeof(buffer) - 1)) > 0) { //citeste din pipe etse buf -1 pt caracterul null
                buffer[bytes_read] = '\0';
                printf("%s", buffer);
            }

            close(pipen[0]);
            exit(0);
        }
    }
    else{
        //parinte city_hub
        close(pipen[0]);
        close(pipen[1]);
        printf("[hub] Comanda start_monitor a fost lansată în fundal.\n");
    }

}

void calculate_scores(char * argumente){
    printf("Test");
}

int main(){

    char comanda[SIZE_COM];
    printf("=======================================\n");
    printf("   Sistem Centralizat - CITY HUB       \n");
    printf("   Comenzi disponibile:\n");
    printf("     -> start_monitor\n");
    printf("     -> calculate_scores <dist1> <dist2> ...\n");
    printf("     -> exit\n");
    printf("=======================================\n");

    while(1){
    if (fgets(comanda, sizeof(comanda), stdin) == NULL) {
            break; 
    }
    //punem caracterul de final de sir
    comanda[strcspn(comanda, "\n")] = '\0';
    if ( strcmp (comanda,"start_monitor") == 0){
        start_monitor();
    }
    else if ( strncmp(comanda,"calculate_scores", 16) == 0){ // 16 e nuamrul de carcater a lui calculate_scores 
        char * argumente = comanda + 16;

        while (*argumente == ' ') argumente++; // sare peste spatii care sunt inainte

        calculate_scores(argumente);
    }
    else if (strcmp(comanda, "exit") == 0) {
            printf("[hub] Închidere program.\n");
            break;
        } 
    else
        printf("[hub] Comandă invalidă.\n");

    }

   
    
    return 0;
}