#include <stdio.h>

int count_digits(char *s) {
    int c = 0;
    for (; *s; s++) {
        if (*s >= '0' && *s <= '9')
            c++;
    }
    return c;
}

int main(int argc, char **argv) {
    if (argc < 2) return 0;
    printf("%d\n", count_digits(argv[1]));
    return 0;
}
