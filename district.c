#include "city_manager.h"


int init_district(const char *district_id) {

  // Cream folderul (750: rwxr-x---)
  if (mkdir(district_id, 0750) == -1) {
    if (errno != EEXIST) {
      perror("Eroare la mkdir");
      return -1;
    }
  }
  chmod(district_id, 0750);

  char log_path[512]; // dimesniunea ca sa nu depaseasc cat punem in el
  snprintf(log_path, sizeof(log_path), "%s/logged_district", district_id);
  char cfg_path[512];
  snprintf(cfg_path, sizeof(cfg_path), "%s/district.cfg", district_id);

  int fd = open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
  if (fd == -1) {
    perror("Eroare la open log");
    return -1;
  }
  fchmod(fd, 0644);
  close(fd);

  int fd_cfg = open(cfg_path, O_WRONLY | O_CREAT, 0640);
    if (fd_cfg != -1) {
        fchmod(fd_cfg, 0640); // Forțăm permisiunile pe config
        struct stat st_cfg;
        fstat(fd_cfg, &st_cfg);
        if (st_cfg.st_size == 0) { 
            write(fd_cfg, "1\n", 2);
        }
        close(fd_cfg);
    }


    char symlink_name[512];
    char symlink_target[512];
    snprintf(symlink_name, sizeof(symlink_name), "active_reports-%s", district_id);
    snprintf(symlink_target, sizeof(symlink_target), "%s/reports.dat", district_id);

    struct stat lst;
    if (lstat(symlink_name, &lst) == -1) {
        // nu exista, il cream
        if (symlink(symlink_target, symlink_name) == -1) {
            perror("symlink failed");
            return -1;
        }
        printf("Symlink creat: %s -> %s\n", symlink_name, symlink_target);
    }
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

  if (check_permission(log_path, role, 1) == -1) {
        // Dacă e inspector, check_permission va scrie eroarea și returnează -1. 
        // Ne oprim aici, nu scriem în log!
        return; 
    }
  

  int fd = open(log_path, O_WRONLY | O_APPEND | O_CREAT, 0644);
  if (fd == -1) {
    perror("open logged_district");
    return;
  }

  fchmod(fd, 0644);

  char buf[512];
  int len = snprintf(buf, sizeof(buf), "%ld\t%s\t%s\t%s\n", time(NULL), user, role, cmd);
  write(fd, buf, len);
  close(fd);
}