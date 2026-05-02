#include "city_manager.h"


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