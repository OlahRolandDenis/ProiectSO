#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <string.h>

#define PID_FILE ".monitor_pid"
#define sizePID 32

//avem semnalele sigusr1 - semanl custom
// sigint - ctr +c
// sigkill - omoara procesul fortat

//Handler = o funcție pe care o înregistrezi și
// care se execută când vine semnalul în loc să moară procesul.
//handle_sigusr1 → "când primesc notificare, printez mesaj și continui"
//handle_sigint → "când primesc Ctrl+C, fac curățenie și mă opresc"


// handler pentru SIGUSR1 - un raport nou a fost adaugat
void handle_sigusr1(int sig) {
    (void)sig; // ca sa nu avem warning de variabila neutilizata
    write(STDOUT_FILENO, "[monitor] Raport nou adaugat in sistem!\n", 40);
}

// handler pentru SIGINT - Ctrl+C, oprim monitorul
void handle_sigint(int sig) {
    (void)sig;
    write(STDOUT_FILENO, "[monitor] Oprit. Stergem .monitor_pid...\n", 41);
    unlink(PID_FILE); // stergem fisierul cu PID-ul // e functie bruta funtia de remove ea face acelasi apel tot la unlink si 
                        //
    _exit(0);         // iesim din program
}

int main() {
    //verificam daca monitor ruleaza deja
    //deschidam fisierul de monitor_reports si luam pid ul si verificam procesul cu id ala
    //am deshics fisierul daca e ok atunci citim
    int fd = open(PID_FILE, O_RDONLY);
    if (fd != -1){
        char buf[sizePID];
        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        close(fd);
        
        if(n>0){
            buf[n]='\0';
            //asta e un tip de date pentru a tine process id uri
            pid_t pid = atoi(buf);
            //verifica daca procesul exista
            if (kill(pid, 0) == 0){
                printf("ERROR: Monitor already running with PID %d\n", pid);
                exit(1);
            }
        }
    }


    // 1. scriem PID-ul nostru in .monitor_pid
    pid_t my_pid = getpid(); // returneaza pid-ul procesului curent
    
    // O_TRUNC = suprascriem daca exista deja
    fd = open(PID_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1) {
        perror("open .monitor_pid");
        return 1;
    }
    
    char buf[sizePID];
    int len = snprintf(buf, sizeof(buf), "%d\n", my_pid);
    write(fd, buf, len);
    close(fd);
    
    printf("[monitor] Pornit cu PID %d\n", my_pid);

    // 2. inregistram handlerul pentru SIGUSR1
    //structura care descriere cum sa reactionam la un semnal
    struct sigaction sa_usr1;
    sa_usr1.sa_handler = handle_sigusr1; // ce functie sa execute
    sigemptyset(&sa_usr1.sa_mask); // nu bloca alte semnale in handler
    sa_usr1.sa_flags = 0; // fara optiuni speciale
    sigaction(SIGUSR1, &sa_usr1, NULL); // inregistreaza pentru SIGUSR1

    // 3. inregistram handlerul pentru SIGINT
    struct sigaction sa_int;
    sa_int.sa_handler = handle_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;
    sigaction(SIGINT, &sa_int, NULL);

    // 4. asteptam semnale la infinit
    printf("[monitor] Asteptam semnale...\n");
    while (1) {
        //pune procesul sa doarma fara sa consume cpu
        pause(); // asteapta un semnal fara sa consume CPU
    }

    return 0;
}