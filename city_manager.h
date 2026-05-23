#ifndef CITY_MANAGER_H
#define CITY_MANAGER_H

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>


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

int check_permission(const char *path, const char *role, int want_write);
int check_role_permission(const char *command, const char *role);
void mode_to_string(mode_t mode, char *buf);
int init_district(const char *district_id);
void log_operation(const char *dist_id, const char *role, const char *user, const char *cmd);
Report read_report(int report_id, const char *user);
void cmd_add(const char *dist_id, const char *role, const char *user);
void cmd_list(const char *dist_id, const char *role, const char *user);
void cmd_view(const char *dist_id, const char *role, const char *user, int report_id);
void cmd_remove_report(const char *dist_id, const char *role, const char *user, int report_id);
void cmd_remove_district(const char *dist_id, const char *role, const char *user);
int parse_condition(const char *input, char *field, char *op, char *value);
int match_condition(Report *r, const char *field, const char *op, const char *value);
void cmd_filter(const char *dist_id, const char *role, const char *user, const char **conditions, int num_conditions);
void cmd_update_threshold(const char *dist_id, const char *role, const char *user, const char *value);

#endif