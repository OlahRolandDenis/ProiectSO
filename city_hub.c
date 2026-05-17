#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <fcntl.h>
#include <string.h>


int main(){
    int pipe[2];
    //pipe[1] capatul de scriere;
    //pipe[0] capatul de citire

    pid_t pid1 = fork();
    if(pid1 == 0){
        //copil acum suntem in hub_mon
        int pid2 = fork();
        if(pid2 == 0){
            //copil acum suntem in monitor_reports

            dup2();
            close(pipe_fd[0]);
            close(pipe_fd[1]);
        }
        else{

        }
    }
    else{
        //parinte city_hub
        close(pipe[0]);
        close(pipe[1]);
    }

    
    return 0;
}