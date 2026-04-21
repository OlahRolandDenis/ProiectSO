#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── Constants ──────────────────────────────────────────────── */
#define NAME_LEN   50
#define CATEGORY_LEN 50
#define DESC_LEN  255

/* ── Data structures ────────────────────────────────────────── */
typedef struct {
    int    report_id;
    char   inspector[NAME_LEN];
    char   district_id[NAME_LEN];
    char   category[CATEGORY_LEN];
    char   description[DESC_LEN];
    int    severity;           /* 1–10 */
    float  threshold;
} Report;

/* ── Forward declarations ───────────────────────────────────── */
static void usage(const char *prog);

/* ── Entry point ────────────────────────────────────────────── */
int main(int argc, char *argv[]) {
    const char *role    = NULL;
    const char *user    = NULL;
    const char *command = NULL;

    /* Minimal flag parsing: --role <r> --user <u> <command> [args...] */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--role") == 0 && i + 1 < argc) {
            role = argv[++i];
        } else if (strcmp(argv[i], "--user") == 0 && i + 1 < argc) {
            user = argv[++i];
        } else if (argv[i][0] != '-') {
            command = argv[i];
            break;
        }
    }

    if (!role || !user || !command) {
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    printf("role=%s  user=%s  command=%s\n", role, user, command);

    /* TODO: dispatch to command handlers (add, list, view, filter, ...) */

    return EXIT_SUCCESS;
}

/* ── Helpers ────────────────────────────────────────────────── */
static void usage(const char *prog) {
    fprintf(stderr,
        "Usage: %s --role <inspector|manager> --user <username> <command> [args]\n"
        "Commands: add, list, view, filter, remove_report, update_threshold\n",
        prog);
}