#include "city_manager.h"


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
