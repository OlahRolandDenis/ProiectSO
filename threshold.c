#include "city_manager.h"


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


