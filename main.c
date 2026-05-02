#include "city_manager.h"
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


//cum functioneaza monitor_reports si city_manager
//city_manager gen monitor sunt pornit
//monitor scrie pid ul. lui in fisier 
//city manager cand cine face add citeste pid ul fin fisier si trimite sigusr1 si atunci
//monitor afiseaza

void parse_args(int argc, char *argv[], const char **role, const char **user,
                const char **command, const char **dist_id, const char **extra_arg,
                const char **conditions, int *num_conditions) {
    // --role e mereu primul
    if (argc > 2 && strcmp(argv[1], "--role") == 0)
        *role = argv[2];
    // --user e mereu al doilea
    if (argc > 4 && strcmp(argv[3], "--user") == 0)
        *user = argv[4];
    // comanda e mereu a treia
    if (argc > 5) {
        const char *cmd = argv[5];
        if (strcmp(cmd, "--add") == 0) { *command = "add"; *dist_id = argv[6]; }
        else if (strcmp(cmd, "--list") == 0) { *command = "list"; *dist_id = argv[6]; }
        else if (strcmp(cmd, "--view") == 0) { *command = "view"; *dist_id = argv[6]; *extra_arg = argv[7]; }
        else if (strcmp(cmd, "--remove_report") == 0) { *command = "remove_report"; *dist_id = argv[6]; *extra_arg = argv[7]; }
        else if (strcmp(cmd, "--update_threshold") == 0) { *command = "update_threshold"; *dist_id = argv[6]; *extra_arg = argv[7]; }
        else if (strcmp(cmd, "--remove_district") == 0) { *command = "remove_district"; *dist_id = argv[6]; }
        else if (strcmp(cmd, "--filter") == 0) {
            *command = "filter";
            *dist_id = argv[6];
            *num_conditions = 0;
            for (int i = 7; i < argc && *num_conditions < COND_LEN; i++)
                conditions[(*num_conditions)++] = argv[i];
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