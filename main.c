#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

#define NAME_LEN 50
#define CATEGORY_LEN 50
#define DESC_LEN 255

typedef struct {
  int report_id;
  char inspector[NAME_LEN];
  float latitude;
  float longitude;
  char category[CATEGORY_LEN];
  int severity;
  time_t timestamp;
  char description[DESC_LEN];
} Report;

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

int check_permission(const char *path, const char *role, int want_write) {
  struct stat st; // interogheaza sistemtul pentru datele fisierlui
  if (stat(path, &st) == -1) {
    perror("stat failed");
    return -1;
  }

  if (strcmp(role, "manager") == 0) {
    // manager = owner
    if (want_write && !(st.st_mode & S_IWUSR)) {
      /*st.mode are in el permisiunile de fisier
         bit 8: owner poate citi     → S_IRUSR
         bit 7: owner poate scrie    → S_IWUSR
         bit 6: owner poate executa  → S_IXUSR
         bit 5: group poate citi     → S_IRGRP
         bit 4: group poate scrie    → S_IWGRP
         bit 3: group poate executa  → S_IXGRP
         bit 2: others poate citi    → S_IROTH
         bit 1: others poate scrie   → S_IWOTH
         bit 0: others poate executa → S_IXOTH*/
      fprintf(stderr, "Eroare: managerul nu are voie sa scrie in %s\n", path);
      return -1;
    }
    if (!want_write && !(st.st_mode & S_IRUSR)) {
      fprintf(stderr, "Eroare: managerul nu are voie sa citeasca %s\n", path);
      return -1;
    }
  } else {
    // inspector = group
    if (want_write && !(st.st_mode & S_IWGRP)) {
      fprintf(stderr, "Eroare: inspectorul nu are voie sa scrie in %s\n", path);
      return -1;
    }
    if (!want_write && !(st.st_mode & S_IRGRP)) {
      fprintf(stderr, "Eroare: inspectorul nu are voie sa citeasca %s\n", path);
      return -1;
    }
  }
  return 0;
}

Report read_report(int report_id, const char *user) {
  // cream structura raportului si o umplem cu zerouri
  Report r;
  memset(&r, 0, sizeof(Report));
  // luam id ul , inspectorul si timestampul
  r.report_id = report_id;
  strncpy(r.inspector, user, NAME_LEN - 1);
  r.timestamp = time(NULL);
  // citire date
  printf("X: ");
  scanf("%f", &r.latitude);
  printf("Y: ");
  scanf("%f", &r.longitude);
  printf("Category (road/lighting/flooding/other): ");
  scanf("%49s", r.category);
  printf("Severity level (1/2/3): ");
  scanf("%d", &r.severity);
  if (r.severity < 1) {
    printf("Severitate invalida, setata la 1 (minor)\n");
    r.severity = 1;
  } else if (r.severity > 3) {
    printf("Severitate invalida, setata la 3 (critic)\n");
    r.severity = 3;
  }

  printf("Description:");
  scanf(" %254[^\n]", r.description);

  return r;
}

void log_operation(const char *dist_id, const char *role, const char *user,
                   const char *cmd) {
  char log_path[512];
  snprintf(log_path, sizeof(log_path), "%s/logged_district", dist_id);

  int fd = open(log_path, O_WRONLY | O_APPEND, 0644);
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

// functia care face comanda add
void cmd_add(const char *dist_id, const char *role, const char *user) {
  if (init_district(dist_id) == -1) { // aici initializam districtul
    return;
  }

  char reports_path[512];
  snprintf(reports_path, sizeof(reports_path), "%s/reports.dat", dist_id);

  int fd = open(reports_path, O_WRONLY | O_CREAT | O_APPEND, 0664);
  if (fd == -1) {
    perror("open reports.dat");
    return;
  }
  chmod(reports_path, 0664);
  close(fd);

  if (check_permission(reports_path, role, 1) == -1) {
    return;
  }
  printf("Permisiuni ok. Gata sa scriem raportul...\n");
  // calculcam id raportului automat cu impartind dimesniunea fisierului la
  // dimensiunea unui raport
  struct stat st;
  stat(reports_path, &st);
  int next_id = (int)(st.st_size / sizeof(Report)) + 1;

  Report r = read_report(next_id, user);

  int fd2 = open(reports_path, O_WRONLY | O_APPEND, 0664);
  if (fd2 == -1) {
    perror("open reports.dat pentru scriere");
    return;
  }
  ssize_t written = write(fd2, &r, sizeof(Report));
  if (written != sizeof(Report)) {
    perror("write reports.dat");
    close(fd2);
    return;
  }
  close(fd2);

  log_operation(dist_id, role, user, "add");
  // cream symlink-ul active_reports-<district_id> → <district_id>/reports.dat
  char symlink_name[512];
  char symlink_target[512];
  snprintf(symlink_name, sizeof(symlink_name), "active_reports-%s", dist_id);
  snprintf(symlink_target, sizeof(symlink_target), "%s/reports.dat", dist_id);

  // stergem symlink-ul vechi daca exista deja
  unlink(symlink_name);

  // cream symlink-ul nou
  if (symlink(symlink_target, symlink_name) == -1) {
    perror("symlink failed");
    return;
  }
  printf("Symlink creat: %s -> %s\n", symlink_name, symlink_target);
}

void parse_args(int argc, char *argv[], const char **role, const char **user,
                const char **command, const char **dist_id) {

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--role") == 0 && i + 1 < argc)
      *role = argv[++i];
    else if (strcmp(argv[i], "--user") == 0 && i + 1 < argc)
      *user = argv[++i];
    else if (strcmp(argv[i], "--add") == 0 && i + 1 < argc) {
      *command = "add";
      *dist_id = argv[++i];
    }
  }
}

int main(int argc, char *argv[]) {
  const char *role = NULL, *user = NULL, *command = NULL, *dist_id = NULL;

  parse_args(argc, argv, &role, &user, &command, &dist_id);

  if (!role || !user || !command || !dist_id) {
    fprintf(stderr, "Utilizare: %s --role <R> --user <U> <cmd> <dist>\n",
            argv[0]);
    return 1;
  }

  if (strcmp(command, "add") == 0) {
    cmd_add(dist_id, role, user);
  } else {
    printf("Comanda %s nu e gata inca.\n", command);
  }

  return 0;
}