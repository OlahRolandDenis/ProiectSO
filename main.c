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
  char log_path[512];
  snprintf(log_path, sizeof(log_path), "%s/logged_district", district_id);

  int fd = open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
  if (fd == -1) {
    perror("Eroare la open log");
    return -1;
  }
  close(fd);
  return 0;
}

int main(int argc, char *argv[]) {
  const char *role = NULL, *user = NULL, *command = NULL, *dist_id = NULL;

  for (int i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--role") == 0 && i + 1 < argc)
      role = argv[++i];
    else if (strcmp(argv[i], "--user") == 0 && i + 1 < argc)
      user = argv[++i];
    else if (command == NULL)
      command = argv[i];
    else if (dist_id == NULL)
      dist_id = argv[i];
  }

  if (!role || !user || !command || !dist_id) {
    fprintf(stderr, "Utilizare: %s --role <R> --user <U> <cmd> <dist>\n",
            argv[0]);
    return 1;
  }

  if (strcmp(command, "add") == 0) {
    if (init_district(dist_id) == 0) {
      printf("Districtul [%s] initializat. Pregatit pentru user: %s\n", dist_id,
             user);
    }
  } else {
    printf("Comanda %s nu e gata inca.\n", command);
  }

  return 0;
}