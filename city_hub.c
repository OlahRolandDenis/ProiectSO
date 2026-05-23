#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <string.h>
#include <sys/wait.h>

#define SIZE_COM 256
#define SIZE_BUF 1024
#define PID_FILE ".monitor_pid"
#define sizePID 32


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
            waitpid(pid2, NULL, 0);
            printf("[hub_mon] Monitorul s-a inchis.\n");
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
    //lucram cu copii ca strtok pune \0 unde cauta spatiu
   char copie[SIZE_COM];
   strcpy(copie, argumente);

   int nr_argumente = 0;
   char *tok = strtok(copie, " ");

   while(tok != NULL){
    nr_argumente++;
    tok = strtok(NULL, " "); //// NULL = continua din acelasi sir
   }

   char *districte[SIZE_COM]; //matrice cu toate districtele
   strcpy(copie,argumente);

   int index = 0;
   tok = strtok(copie, " ");

   while( tok != NULL){
    districte[index] = tok;
    index++;
    tok = strtok(NULL," ");
   }

   if (nr_argumente == 0) {
        printf("[hub] Specifică măcar un district!\n");
    }

   for ( int i=0; i< nr_argumente; i++){
        int pipen[2];
        pipe(pipen);

        int pid = fork();

        if(pid == 0){
            close(pipen[0]);

            dup2(pipen[1], STDOUT_FILENO);//redirectezi iesirea spre pipe
            execl("./scorer", "./scorer",districte[i], NULL);
            close(pipen[1]);
            exit(1);
        }else{
            close(pipen[1]);
            char buffer[SIZE_BUF];
            int bytes_read;

            
            while( (bytes_read = read(pipen[0],buffer, sizeof(buffer) -1))  > 0){ // citesc cat e disponibil pe teava gen citesc buffer din pipe daca e gol returneaza 0
                buffer[bytes_read] = '\0';
                printf("%s", buffer);
            }

            close(pipen[0]);
            waitpid(pid, NULL, 0);
        }
   }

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
        // verifică dacă s-a terminat vreun copil, fără să blocheze
    waitpid(-1, NULL, WNOHANG); // orice copil al lui, waitpid e o functie blocanta si cu flagul ala atunci asta ii spune ca
    //"nu bloca dacă nu s-a terminat nimeni" (hub_mon)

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

        int fd_pid = open(PID_FILE, O_RDONLY);
        if (fd_pid != -1) {
        char buf_pid[sizePID];
        ssize_t n = read(fd_pid, buf_pid, sizeof(buf_pid) - 1);
        close(fd_pid);

        if (n > 0) {
            buf_pid[n] = '\0';
            pid_t pid_monitor = atoi(buf_pid);

            // Verificăm dacă monitorul chiar rulează înainte de a trimite semnalul
            if (kill(pid_monitor, 0) == 0) {
                printf("[hub] Am găsit monitorul (PID %d). Îi trimitem SIGINT...\n", pid_monitor);
                kill(pid_monitor, SIGINT);//stergm fisierul
            }
        }
    }
            printf("[hub] Închidere program.\n");
            break;
        } 
    else
        printf("[hub] Comandă invalidă.\n");

    }

    return 0;
}