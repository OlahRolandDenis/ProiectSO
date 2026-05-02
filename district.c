#include "city_manager.h"


int init_district(const char *district_id) {

  // Cream folderul (750: rwxr-x---)
  if (mkdir(district_id, 0750) == -1) {
    if (errno != EEXIST) {
      perror("Eroare la mkdir");
      return -1;
    }
  }
  // Cream log-ul (644: rw-r--r--)

  char log_path[512]; // dimesniunea ca sa nu depaseasc cat punem in el
  snprintf(log_path, sizeof(log_path), "%s/logged_district", district_id);
  char cfg_path[512];
  snprintf(cfg_path, sizeof(cfg_path), "%s/district.cfg", district_id);

  int fd = open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
  if (fd == -1) {
    perror("Eroare la open log");
    return -1;
  }
  close(fd);

  int fd_cfg = open(cfg_path, O_WRONLY | O_CREAT, 0640);
  if (fd_cfg == -1) {
    perror("Eroare la open district.cfg");
    return -1;
  }

  struct stat st_cfg;
  fstat(fd_cfg, &st_cfg);
  if (st_cfg.st_size ==
      0) { // aici verificam dimensiunea fisierului ca daca e 0 stim ca acum a
           // fost creat si il initializam cu o valoare trashhold de 2
    write(fd_cfg, "1\n", 2);
  }
  close(fd_cfg);
  return 0;
}



void cmd_remove_district(const char *dist_id,  const char *role, const char *user){


  if (strchr(dist_id, '/') != NULL || 
    strcmp(dist_id, "..") == 0 || 
    strcmp(dist_id, ".") == 0) {
    fprintf(stderr, "Eroare: district_id invalid: %s\n", dist_id);
    return;
  }


  struct stat st;
    if (stat(dist_id, &st) == -1) {
        fprintf(stderr, "Eroare: districtul '%s' nu exista\n", dist_id);
        return;
    }
    if (!S_ISDIR(st.st_mode)) {
        fprintf(stderr, "Eroare: '%s' nu este un director\n", dist_id);
        return;
    }

  pid_t pid = fork();

  if ( pid == -1){
    perror("Eroare: fork failed");
  }


  if (pid == 0) {
    execlp("rm", "rm", "-rf", dist_id, NULL);
    perror("execlp failed");
    exit(1);
}
  else{
    int status;
    int res = waitpid(pid, &status, 0);

    if(res == -1){
      perror("waitpid failed");
    }

    if ( WEXITSTATUS(status) == 0 ) {
        printf("Districtul %s a fost sters\n", dist_id);

        char sym[512];
        snprintf(sym, sizeof(sym), "active_reports-%s", dist_id);
        unlink(sym);

        printf("Symlink %s sters\n", sym);
    }
    else{
        fprintf(stderr, "Eroare la stergerea districtului\n");
    }


  }

}



void log_operation(const char *dist_id, const char *role, const char *user,
                   const char *cmd) {
  char log_path[512];
  snprintf(log_path, sizeof(log_path), "%s/logged_district", dist_id);
  

  int fd = open(log_path, O_WRONLY | O_APPEND | O_CREAT, 0644);
  if (fd == -1) {
    perror("open logged_district");
    return;
  }

  char buf[512];
  int len = snprintf(buf, sizeof(buf), "%ld\t%s\t%s\t%s\n", time(NULL), user,
                     role, cmd);
  write(fd, buf, len);
  close(fd);
}