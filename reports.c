#include "city_manager.h"
#include <signal.h>

//functia care citeste un raport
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
    //deschidem fisier de monitor sa vedem gen care e pidul
    int fd_pid = open(".monitor_pid", O_RDONLY);
    if (fd_pid == -1) { // verificam daca exista fisierul
        log_operation(dist_id, role, user, "monitor nu ruleaza - nu a fost notificat");
        return;
    }
    //citim continul fisierului
    char pid_buf[32];
    int n = read(fd_pid, pid_buf, sizeof(pid_buf) - 1);
    close(fd_pid);

    if (n <= 0) {
    log_operation(dist_id, role, user, "monitor nu a putut fi notificat - pid invalid");
    return;
    }


    //convertim de la string la int pidul
    pid_buf[n] = '\0';
    pid_t monitor_pid = atoi(pid_buf);

    if (kill(monitor_pid, SIGUSR1) == -1) { //trimitem semnalul la pidul ala, la 0 a fosyt trimis ok
            // semnalul nu a putut fi trimis - poate monitorul s-a oprit
            log_operation(dist_id, role, user, "monitor nu a putut fi notificat - eroare kill");
        } else {
            // succes
            log_operation(dist_id, role, user, "monitor notificat cu SIGUSR1");
        }

}




//functia de list a rapoartelor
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



//functia de remove report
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



//functia de view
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

