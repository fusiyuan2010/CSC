#include <csc_stdio.h>

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s input output\n", argv[0]);
        return 1;
    }
    return processFile(argv[1], argv[2], decode);
}
