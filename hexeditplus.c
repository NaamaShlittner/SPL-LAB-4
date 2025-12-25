#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char debug_mode = 0;
char file_name[128] = "";
int unit_size = 1;
unsigned char mem_buf[10000];
size_t mem_count = 0;

struct fun_desc {
    char *name;
    void (*fun)();
};

void toggle_debug() {
    debug_mode = !debug_mode;
    fprintf(stderr, "Debug flag now %s\n", debug_mode ? "on" : "off");
}

void set_file_name() {
    printf("Enter file name:\n");
    fgets(file_name, sizeof(file_name), stdin);
    file_name[strcspn(file_name, "\n")] = 0;
    if (debug_mode)
        fprintf(stderr, "Debug: file name set to '%s'\n", file_name);
}

void set_unit_size() {
    char input[10];
    int size;
    printf("Enter unit size:\n");
    fgets(input, sizeof(input), stdin);
    size = atoi(input);
    if (size == 1 || size == 2 || size == 4) {
        unit_size = size;
        if (debug_mode)
            fprintf(stderr, "Debug: set size to %d\n", unit_size);
    } else {
        printf("Invalid unit size\n");
    }
}

void not_implemented() {
    printf("Not implemented yet\n");
}

void quit() {
    if (debug_mode)
        fprintf(stderr, "quitting\n");
    exit(0);
}

int main(int argc, char **argv) {
    struct fun_desc menu[] = {
        {"Toggle Debug Mode", toggle_debug},
        {"Set File Name", set_file_name},
        {"Set Unit Size", set_unit_size},
        {"Load Into Memory", not_implemented},
        {"Toggle Display Mode", not_implemented},
        {"Memory Display", not_implemented},
        {"Save Into File", not_implemented},
        {"Memory Modify", not_implemented},
        {"Quit", quit},
        {NULL, NULL}
    };

    while (1) {
        if (debug_mode) {
            fprintf(stderr, "Debug:\n");
            fprintf(stderr, "unit_size = %d\n", unit_size);
            fprintf(stderr, "file_name = %s\n", file_name);
            fprintf(stderr, "mem_count = %zu\n", mem_count);
        }

        printf("Choose action:\n");
        for (int i = 0; menu[i].name != NULL; i++) {
            printf("%d-%s\n", i, menu[i].name);
        }

        printf("> ");
        char input[64];
        if (!fgets(input, sizeof(input), stdin)) {
            quit(); // EOF
        }

        int choice = -1;
        if (sscanf(input, "%d", &choice) != 1) {
            printf("Invalid choice\n\n");
            continue;
        }

        int menu_size = 0;
        while (menu[menu_size].name != NULL) menu_size++;

        if (choice < 0 || choice >= menu_size) {
            printf("Not within bounds\n\n");
            continue;
        }

        menu[choice].fun();
        printf("\n");
    }
}
