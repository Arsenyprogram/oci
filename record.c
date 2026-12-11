#include "terminal.h"

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s FILE\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "w");
    if (file == NULL) {
        perror(argv[1]);
        return 1;
    }

    int failed = read_keys(1) == -1;
    if (!failed) {
        fputs("Type text. Ctrl+F finishes the input.\n", stderr);
        int ch;
        /* Ctrl+F имеет код 6 и в файл не попадает. */
        while (!interrupted && (ch = fgetc(stdin)) != EOF && ch != 6) {
            if (fputc(ch, file) == EOF) {
                perror("write");
                failed = 1;
                break;
            }
        }
        if (ferror(stdin) && !interrupted) {
            perror("stdin");
            failed = 1;
        }
    }

    if (restore_terminal() == -1)
        failed = 1;
    if (fclose(file) == EOF) {
        perror(argv[1]);
        failed = 1;
    }
    if (terminal_changed)
        fputc('\n', stderr);
    return failed || interrupted;
}
