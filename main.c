#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>

#define NAME_LEN 50
#define CATEGORY_LEN 50
#define DESC_LEN 255
#define COND_LEN 10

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
  Report r;
  memset(&r, 0, sizeof(Report));

  r.report_id = report_id;
  strncpy(r.inspector, user, NAME_LEN - 1);
  r.timestamp = time(NULL);

  printf("X: ");
  while (scanf("%f", &r.latitude) != 1) {
    fprintf(stderr, "Input invalid, introduceti un numar: ");
    while (getchar() != '\n');
  }

  printf("Y: ");
  while (scanf("%f", &r.longitude) != 1) {
    fprintf(stderr, "Input invalid, introduceti un numar: ");
    while (getchar() != '\n');
  }

  printf("Category (road/lighting/flooding/other): ");
  scanf("%49s", r.category);

  printf("Severity level (1/2/3): ");
  while (scanf("%d", &r.severity) != 1) {
    fprintf(stderr, "Input invalid, introduceti un numar: ");
    while (getchar() != '\n');
  }
  if (r.severity < 1) r.severity = 1;
  if (r.severity > 3) r.severity = 3;

  printf("Description: ");
  scanf(" %254[^\n]", r.description);

  return r;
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

void cmd_remove_report(const char *dist_id, const char *role,
                       const char *user, int report_id) {
    char reports_path[512];
    snprintf(reports_path, sizeof(reports_path), "%s/reports.dat", dist_id);

    if (check_permission(reports_path, role, 1) == -1) {
        return;
    }

    int fd = open(reports_path, O_RDWR);
    if (fd == -1) {
        perror("open reports.dat");
        return;
    }

    struct stat st;
    fstat(fd, &st);
    int total = (int)(st.st_size / sizeof(Report));

    // cautam pozitia recordului de sters
    int pos = -1;
    Report r;
    for (int i = 0; i < total; i++) {
        lseek(fd, i * sizeof(Report), SEEK_SET);
        read(fd, &r, sizeof(Report));
        if (r.report_id == report_id) {
            pos = i;
            break;
        }
    }

    if (pos == -1) {
        fprintf(stderr, "Eroare: raportul cu ID %d nu exista\n", report_id);
        close(fd);
        return;
    }

    // mutam fiecare record urmator cu o pozitie inapoi
    for (int i = pos + 1; i < total; i++) {
        lseek(fd, i * sizeof(Report), SEEK_SET);
        read(fd, &r, sizeof(Report));
        lseek(fd, (i - 1) * sizeof(Report), SEEK_SET);
        write(fd, &r, sizeof(Report));
    }

    // trunchiiem fisierul
    ftruncate(fd, (total - 1) * sizeof(Report));
    close(fd);

    printf("Raportul #%d a fost sters din %s\n", report_id, dist_id);
    log_operation(dist_id, role, user, "remove_report");
}


void cmd_update_threshold(const char *dist_id, const char *role,
                          const char *user, const char *value) {
    char cfg_path[512];
    snprintf(cfg_path, sizeof(cfg_path), "%s/district.cfg", dist_id);

    // verificam permisiunile de scriere pentru manager
    if (check_permission(cfg_path, role, 1) == -1) {
        return;
    }

    // cerinta zice sa verificam explicit ca permisiunile sunt exact 640
    struct stat st;
    stat(cfg_path, &st);
    mode_t perms = st.st_mode & 0777;
    if (perms != 0640) {
        fprintf(stderr, "Eroare: permisiunile lui district.cfg nu sunt 640 "
                        "(sunt %o). Refuz sa scriu.\n", perms);
        return;
    }

    int fd = open(cfg_path, O_WRONLY | O_TRUNC, 0640);
    if (fd == -1) {
        perror("open district.cfg");
        return;
    }

    char buf[32];
    int len = snprintf(buf, sizeof(buf), "%s\n", value);
    write(fd, buf, len);
    close(fd);

    printf("Threshold actualizat la %s in %s\n", value, dist_id);
    log_operation(dist_id, role, user, "update_threshold");
}

// functia care face comanda add
void cmd_add(const char *dist_id, const char *role, const char *user) {
  if (init_district(dist_id) == -1) { // aici initializam districtul
    return;
  }

  char reports_path[512];
  snprintf(reports_path, sizeof(reports_path), "%s/reports.dat", dist_id);

  
  struct stat st_temp;
  if (stat(reports_path, &st_temp) == 0) { // Dacă fișierul există deja
      if (check_permission(reports_path, role, 1) == -1) {
          return; // Te oprești TU înainte să încerce open()
      }
  }

  int fd = open(reports_path, O_WRONLY | O_CREAT | O_APPEND, 0664);
  if (fd == -1) {
    perror("open reports.dat");
    return;
  }

  printf("Permisiuni ok. Gata sa scriem raportul...\n");
  // calculcam id raportului automat cu impartind dimesniunea fisierului la
  // dimensiunea unui raport
  struct stat st;
  fstat(fd, &st);
  close(fd); 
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

struct stat lst;
if (lstat(symlink_name, &lst) == -1) {
    // nu exista, il cream
    if (symlink(symlink_target, symlink_name) == -1) {
        perror("symlink failed");
        return;
    }
    printf("Symlink creat: %s -> %s\n", symlink_name, symlink_target);
}
struct stat target_st;
if (stat(symlink_target, &target_st) == -1) {
    fprintf(stderr, "Warning: symlink %s este dangling (target nu exista)\n",
            symlink_name);
}

}

void mode_to_string(mode_t mode, char *buf) {
  // buf trebuie sa aiba cel putin 10 caractere
  buf[0] = (mode & S_IRUSR) ? 'r' : '-'; // owner citire
  buf[1] = (mode & S_IWUSR) ? 'w' : '-'; // owner scriere
  buf[2] = (mode & S_IXUSR) ? 'x' : '-'; // owner executare
  buf[3] = (mode & S_IRGRP) ? 'r' : '-'; // group citire
  buf[4] = (mode & S_IWGRP) ? 'w' : '-'; // group scriere
  buf[5] = (mode & S_IXGRP) ? 'x' : '-'; // group executare
  buf[6] = (mode & S_IROTH) ? 'r' : '-'; // others citire
  buf[7] = (mode & S_IWOTH) ? 'w' : '-'; // others scriere
  buf[8] = (mode & S_IXOTH) ? 'x' : '-'; // others executare
  buf[9] = '\0';
}

void cmd_list(const char *dist_id, const char *role, const char *user) {
  char reports_path[512];
  snprintf(reports_path, sizeof(reports_path), "%s/reports.dat", dist_id);

  // 1. verificam permisiunile de citire
  if (check_permission(reports_path, role, 0) == -1) {
    return;
  }

  // 2. luam informatiile fisierului cu stat()
  struct stat st;
  if (stat(reports_path, &st) == -1) {
    perror("stat reports.dat");
    return;
  }

  // convertim permisiunile in text
  char perm_str[10];
  mode_to_string(st.st_mode, perm_str);

  // convertim ultima modificare in text
  char time_str[64];
  strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S",
           localtime(&st.st_mtime));

  printf("Fisier: %s\n", reports_path);
  printf("Permisiuni: %s\n", perm_str);
  printf("Dimensiune: %lld bytes\n", (long long)st.st_size);
  printf("Ultima modificare: %s\n\n", time_str);

  // 3. citim si afisam toate rapoartele
  int fd = open(reports_path, O_RDONLY);
  if (fd == -1) {
    perror("open reports.dat");
    return;
  }

  Report r;
  int count = 0;
  // citim cate un record la un moment dat pana la sfarsitul fisierului
  while (read(fd, &r, sizeof(Report)) == sizeof(Report)) {
    count++;
    char ts[64];
    strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&r.timestamp));
    printf("ID: %d | Inspector: %s | Categorie: %s | Severitate: %d | %s\n",
           r.report_id, r.inspector, r.category, r.severity, ts);
  }

  close(fd);

  if (count == 0) {
    printf("Nu exista rapoarte in districtul %s\n", dist_id);
  }

  log_operation(dist_id, role, user, "list");
}



void cmd_view(const char *dist_id, const char *role, const char *user, int report_id) {
    char reports_path[512];
    snprintf(reports_path, sizeof(reports_path), "%s/reports.dat", dist_id);

    // ambele roluri pot citi
    if (check_permission(reports_path, role, 0) == -1) {
        return;
    }

    int fd = open(reports_path, O_RDONLY);
    if (fd == -1) {
        perror("open reports.dat");
        return;
    }

    Report r;
    int found = 0;
    // citim record cu record pana gasim ID-ul cautat
    while (read(fd, &r, sizeof(Report)) == sizeof(Report)) {
        if (r.report_id == report_id) {
            found = 1;
            char ts[64];
            strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&r.timestamp));
            printf("ID:          %d\n", r.report_id);
            printf("Inspector:   %s\n", r.inspector);
            printf("Latitude:    %.2f\n", r.latitude);
            printf("Longitude:   %.2f\n", r.longitude);
            printf("Categorie:   %s\n", r.category);
            printf("Severitate:  %d\n", r.severity);
            printf("Timestamp:   %s\n", ts);
            printf("Descriere:   %s\n", r.description);
            break;
        }
    }

    close(fd);

    if (!found) {
        fprintf(stderr, "Eroare: raportul cu ID %d nu exista in %s\n", report_id, dist_id);
    }

    log_operation(dist_id, role, user, "view");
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


void parse_args(int argc, char *argv[], const char **role, const char **user,
                const char **command, const char **dist_id, const char **extra_arg,
                const char **conditions, int *num_conditions)  {

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--role") == 0 && i + 1 < argc)
      *role = argv[++i];
    else if (strcmp(argv[i], "--user") == 0 && i + 1 < argc)
      *user = argv[++i];
    else if (strcmp(argv[i], "--add") == 0 && i + 1 < argc) {
      *command = "add";
      *dist_id = argv[++i];
    } else if (strcmp(argv[i], "--list") == 0 && i + 1 < argc) {
      *command = "list";
      *dist_id = argv[++i];
    }
    else if (strcmp(argv[i], "--view") == 0 && i + 2 < argc) {
            *command = "view";
            *dist_id = argv[++i];
            *extra_arg = argv[++i];
    }
    else if (strcmp(argv[i], "--remove_report") == 0 && i + 2 < argc) {
    *command = "remove_report";
    *dist_id = argv[++i];
    *extra_arg = argv[++i];
    }
    else if (strcmp(argv[i], "--update_threshold") == 0 && i + 2 < argc) {
    *command = "update_threshold";
    *dist_id = argv[++i];
    *extra_arg = argv[++i];
    }
    else if (strcmp(argv[i], "--filter") == 0 && i + 1 < argc) {
    *command = "filter";
    *dist_id = argv[++i];
    *num_conditions = 0;
    while (i + 1 < argc && *num_conditions < COND_LEN) {
        conditions[(*num_conditions)++] = argv[++i];
    }
    }
    else if (strcmp(argv[i], "--remove_district") == 0 && i + 1 < argc) {
    *command = "remove_district";
    *dist_id = argv[++i];
}
  }
}

int validate_args(const char *role, const char *user, const char *command,
                  const char *dist_id) {
  if (!role || !user || !command || !dist_id) {
    fprintf(stderr,
            "Utilizare: city_manager --role <R> --user <U> <cmd> <dist>\n");
    return -1;
  }
  if (strcmp(role, "manager") != 0 && strcmp(role, "inspector") != 0) {
    fprintf(stderr,
            "Eroare: rol invalid '%s'. Foloseste 'inspector' sau 'manager'\n",
            role);
    return -1;
  }
  return 0;
}


int check_role_permission(const char *command, const char *role) {
    // comenzile care sunt doar pentru manager
   if (strcmp(command, "remove_report") == 0 || 
    strcmp(command, "update_threshold") == 0 ||
    strcmp(command, "remove_district") == 0) {
        if (strcmp(role, "manager") != 0) {
            fprintf(stderr, "Eroare: comanda '%s' este disponibila doar pentru manager\n", command);
            return -1;
        }
    }
    return 0;
}



int parse_condition(const char *input, char *field, char *op, char *value) {
    // copiem input-ul ca sa nu il modificam
    char tmp[256];
    strncpy(tmp, input, sizeof(tmp) - 1);
    tmp[sizeof(tmp) - 1] = '\0';

    // gasim primul ':'
    char *first = strchr(tmp, ':');
    if (!first) return -1;
    *first = '\0'; // tăiem la primul ':'

    // gasim al doilea ':'
    char *second = strchr(first + 1, ':');
    if (!second) return -1;
    *second = '\0'; // tăiem la al doilea ':'

    // copiem cele 3 parti
    strncpy(field, tmp, 32);
    strncpy(op, first + 1, 8);
    strncpy(value, second + 1, 64);

    return 0;
}

int match_condition(Report *r, const char *field, const char *op, const char *value) {
    if (strcmp(field, "severity") == 0) {
        int v = atoi(value);
        if (strcmp(op, "==") == 0) return r->severity == v;
        if (strcmp(op, "!=") == 0) return r->severity != v;
        if (strcmp(op, "<")  == 0) return r->severity <  v;
        if (strcmp(op, "<=") == 0) return r->severity <= v;
        if (strcmp(op, ">")  == 0) return r->severity >  v;
        if (strcmp(op, ">=") == 0) return r->severity >= v;
    }
    else if (strcmp(field, "timestamp") == 0) {
        time_t v = (time_t)atol(value);
        if (strcmp(op, "==") == 0) return r->timestamp == v;
        if (strcmp(op, "!=") == 0) return r->timestamp != v;
        if (strcmp(op, "<")  == 0) return r->timestamp <  v;
        if (strcmp(op, "<=") == 0) return r->timestamp <= v;
        if (strcmp(op, ">")  == 0) return r->timestamp >  v;
        if (strcmp(op, ">=") == 0) return r->timestamp >= v;
    }
    else if (strcmp(field, "category") == 0) {
        int cmp = strcmp(r->category, value);
        if (strcmp(op, "==") == 0) return cmp == 0;
        if (strcmp(op, "!=") == 0) return cmp != 0;
    }
    else if (strcmp(field, "inspector") == 0) {
        int cmp = strcmp(r->inspector, value);
        if (strcmp(op, "==") == 0) return cmp == 0;
        if (strcmp(op, "!=") == 0) return cmp != 0;
    }
    return 0;
}




void cmd_filter(const char *dist_id, const char *role, const char *user,
                const char **conditions, int num_conditions) {
    char reports_path[512];
    snprintf(reports_path, sizeof(reports_path), "%s/reports.dat", dist_id);

    if (check_permission(reports_path, role, 0) == -1) return;

    int fd = open(reports_path, O_RDONLY);
    if (fd == -1) { perror("open reports.dat"); return; }

    Report r;
    int count = 0;
    while (read(fd, &r, sizeof(Report)) == sizeof(Report)) {
        int match = 1;
        for (int i = 0; i < num_conditions; i++) {
            char field[32], op[8], value[64];
            if (parse_condition(conditions[i], field, op, value) == -1) {
                fprintf(stderr, "Conditie invalida: %s\n", conditions[i]);
                match = 0;
                break;
            }
            if (match_condition(&r, field, op, value) == 0) {
                match = 0;
                break;
            }
        }
        if (match) {
            count++;
            char ts[64];
            strftime(ts, sizeof(ts), "%Y-%m-%d %H:%M:%S", localtime(&r.timestamp));
            printf("ID: %d | Inspector: %s | Categorie: %s | Severitate: %d | %s\n",
                   r.report_id, r.inspector, r.category, r.severity, ts);
        }
    }
    close(fd);
    if (count == 0) printf("Nu exista rapoarte care satisfac conditiile\n");
    log_operation(dist_id, role, user, "filter");
}



void dispatch_command(const char *command, const char *dist_id,
                      const char *role, const char *user, const char *extra_arg,
                      const char **conditions, int num_conditions) {
                        
   if (check_role_permission(command, role) == -1) {
        return;
    }
  if (strcmp(command, "add") == 0) {
    cmd_add(dist_id, role, user);
  } else if (strcmp(command, "list") == 0) {
    cmd_list(dist_id, role, user);
  } else if (strcmp(command, "view") == 0) {
        if (!extra_arg) {
            fprintf(stderr, "Eroare: view necesita un report_id\n");
            return;
        }
        int report_id = atoi(extra_arg); // convertim string la int
        cmd_view(dist_id, role, user, report_id);
    }
    else if (strcmp(command, "remove_report") == 0) {
        if (!extra_arg) {
          fprintf(stderr, "Eroare: remove_report necesita un report_id\n");
          return;
        }
        int report_id = atoi(extra_arg);
        cmd_remove_report(dist_id, role, user, report_id);
    }
    else if (strcmp(command, "update_threshold") == 0) {
    if (!extra_arg) {
        fprintf(stderr, "Eroare: update_threshold necesita o valoare\n");
        return;
    }
    cmd_update_threshold(dist_id, role, user, extra_arg);
}
else if (strcmp(command, "filter") == 0) {
    cmd_filter(dist_id, role, user, conditions, num_conditions);
}
else if (strcmp(command, "remove_district") == 0) {
    cmd_remove_district(dist_id, role, user);
}
    else {
        printf("Comanda '%s' nu e implementata inca.\n", command);
    }
}




int main(int argc, char *argv[]) {
  const char *role = NULL, *user = NULL, *command = NULL, *dist_id = NULL, *extra_arg=NULL;
  const char *conditions[10]; // am pus o limita de 10 conditii
  int num_conditions = 0;

  parse_args(argc, argv, &role, &user, &command, &dist_id, &extra_arg, conditions, &num_conditions);

  if (validate_args(role, user, command, dist_id) == -1) {
    return 1;
  }

 dispatch_command(command, dist_id, role, user, extra_arg, conditions, num_conditions);

  return 0;
}