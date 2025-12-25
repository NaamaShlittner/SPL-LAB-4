#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char debug_mode = 0;
char file_name[128] = "";
char display_mode_decimal = 0;  // 0=hex, 1=decimal
static char* hex_formats[] = {"%#hhx\n", "%#hx\n", "No such unit\n", "%#x\n"};
static char* dec_formats[] = {"%hhd\n", "%hd\n", "No such unit\n", "%d\n"};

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

void load_into_memory() {
    if (file_name[0] == '\0') {
        printf("Error: file name is not set\n");
        return;
    }

    FILE *f = fopen(file_name, "rb");
    if (!f) {
        perror("Error opening file");
        return;
    }

    char line[128];
    unsigned int location = 0;
    unsigned int length = 0;

    printf("Please enter <location> <length>\n");
    if (!fgets(line, sizeof(line), stdin)) {
        fclose(f);
        return;
    }

    if (sscanf(line, "%x %u", &location, &length) != 2) {
        printf("Error: invalid input\n");
        fclose(f);
        return;
    }

    if (debug_mode) {
        fprintf(stderr, "Debug: file_name = %s\n", file_name);
        fprintf(stderr, "Debug: location = 0x%x\n", location);
        fprintf(stderr, "Debug: length = %u\n", length);
    }

    size_t bytes_to_read = (size_t)length * (size_t)unit_size;

    if (bytes_to_read > sizeof(mem_buf)) {
        printf("Error: requested size too large\n");
        fclose(f);
        return;
    }

    if (fseek(f, (long)location, SEEK_SET) != 0) {
        perror("Error seeking in file");
        fclose(f);
        return;
    }

    size_t actually_read = fread(mem_buf, 1, bytes_to_read, f);
    mem_count = actually_read;

    fclose(f);

    printf("Loaded %u units into memory\n", (unsigned int)(mem_count / unit_size));
}
void toggle_display_mode() {
    display_mode_decimal = !display_mode_decimal;
    if (display_mode_decimal)
        printf("Decimal display flag now on, decimal representation\n");
    else
        printf("Decimal display flag now off, hexadecimal representation\n");
}

void print_unit(unsigned char* p) {
    int idx = (unit_size == 1) ? 0 : (unit_size == 2) ? 1 : (unit_size == 4) ? 3 : 2;

    if (idx == 2) {
        printf("No such unit\n");
        return;
    }

    unsigned int val = 0;
    if (unit_size == 1) val = *(unsigned char*)p;
    else if (unit_size == 2) val = *(unsigned short*)p;
    else if (unit_size == 4) val = *(unsigned int*)p;

    if (display_mode_decimal)
        printf(dec_formats[idx], (int)val);
    else
        printf(hex_formats[idx], val);
}
void memory_display() {
    char line[128];
    unsigned int addr = 0;
    unsigned int u = 0;

    printf("Enter address and length\n");
    if (!fgets(line, sizeof(line), stdin)) return;

    if (sscanf(line, "%x %u", &addr, &u) != 2) {
        printf("Error: invalid input\n");
        return;
    }

    unsigned char* start = (addr == 0) ? mem_buf : (unsigned char*)addr;

    printf(display_mode_decimal ? "Decimal\n=======\n" : "Hexadecimal\n===========\n");

    for (unsigned int i = 0; i < u; i++) {
        print_unit(start + i * unit_size);
    }
}

void save_into_file() {
    if (file_name[0] == '\0') {
        printf("Error: file name is not set\n");
        return;
    }

    char line[128];
    unsigned int source_addr = 0;
    unsigned int target_loc = 0;
    unsigned int length = 0;

    printf("Please enter <source-address> <target-location> <length>\n");
    if (!fgets(line, sizeof(line), stdin)) return;

    if (sscanf(line, "%x %x %u", &source_addr, &target_loc, &length) != 3) {
        printf("Error: invalid input\n");
        return;
    }

    if (debug_mode) {
        fprintf(stderr, "Debug: file_name = %s\n", file_name);
        fprintf(stderr, "Debug: source-address = 0x%x\n", source_addr);
        fprintf(stderr, "Debug: target-location = 0x%x\n", target_loc);
        fprintf(stderr, "Debug: length = %u\n", length);
    }

    FILE *f = fopen(file_name, "r+b");
    if (!f) {
        perror("Error opening file for writing");
        return;
    }

    // get file size
    if (fseek(f, 0, SEEK_END) != 0) {
        perror("Error seeking to end");
        fclose(f);
        return;
    }
    long file_size = ftell(f);
    if (file_size < 0) {
        perror("Error ftell");
        fclose(f);
        return;
    }

    size_t bytes_to_write = (size_t)length * (size_t)unit_size;

    if ((long)target_loc > file_size) {
        printf("Error: target location is beyond end of file\n");
        fclose(f);
        return;
    }

    unsigned char *src = (source_addr == 0) ? mem_buf : (unsigned char*)source_addr;

    if (fseek(f, (long)target_loc, SEEK_SET) != 0) {
        perror("Error seeking to target location");
        fclose(f);
        return;
    }

    size_t written = fwrite(src, 1, bytes_to_write, f);
    fclose(f);

    if (written != bytes_to_write) {
        printf("Warning: wrote only %zu bytes\n", written);
    } else {
        printf("Saved %u units into file\n", length);
    }
}

void memory_modify() {
    char line[128];
    unsigned int location = 0;
    unsigned int val = 0;

    printf("Please enter <location> <val>\n");
    if (!fgets(line, sizeof(line), stdin)) return;

    if (sscanf(line, "%x %x", &location, &val) != 2) {
        printf("Error: invalid input\n");
        return;
    }

    if (debug_mode) {
        fprintf(stderr, "Debug: location = 0x%x\n", location);
        fprintf(stderr, "Debug: val = 0x%x\n", val);
    }

    // bounds: location is offset inside mem_buf
    if (location + (unsigned int)unit_size > mem_count) {
        printf("Error: location out of bounds\n");
        return;
    }

    if (unit_size == 1) {
        mem_buf[location] = (unsigned char)val;
    } else if (unit_size == 2) {
        *(unsigned short*)(mem_buf + location) = (unsigned short)val;
    } else if (unit_size == 4) {
        *(unsigned int*)(mem_buf + location) = (unsigned int)val;
    } else {
        printf("Error: invalid unit size\n");
        return;
    }

    printf("Modified memory at 0x%x\n", location);
}



int main(int argc, char **argv) {
    struct fun_desc menu[] = {
        {"Toggle Debug Mode", toggle_debug},
        {"Set File Name", set_file_name},
        {"Set Unit Size", set_unit_size},
        {"Load Into Memory", load_into_memory},
        {"Toggle Display Mode", toggle_display_mode},
        {"Memory Display", memory_display},
        {"Save Into File", save_into_file},
        {"Memory Modify", memory_modify},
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
