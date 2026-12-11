#include <errno.h>
#include <stdlib.h>

#include "terminal.h"

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s FILE N\n", argv[0]);
        return 1;
    }

    char *end;
    errno = 0;
    long page_size = strtol(argv[2], &end, 10);
    if (errno || end == argv[2] || *end != '\0' || page_size < 0) {
        fputs("N must be a non-negative integer.\n", stderr);
        return 1;
    }

    FILE *file = fopen(argv[1], "r");
    if (file == NULL) {
        perror(argv[1]);
        return 1;
    }

    int failed = 0;
    if (page_size > 0 && read_keys(0) == -1)
        failed = 1;

    long lines = 0;
    int ch;
    while (!failed && !interrupted && (ch = fgetc(file)) != EOF) {
        /* Ждём перед первой буквой следующей группы, если она есть. */
        if (page_size > 0 && lines == page_size) {
            if (fflush(stdout) == EOF) {
                perror("stdout");
                failed = 1;
                break;
            }
            fputs("[Press any key]\n", stderr);
            if (fgetc(stdin) == EOF) {
                if (ferror(stdin) && !interrupted)
                    perror("stdin");
                if (!ferror(stdin))
                    fputs("No key received.\n", stderr);
                failed = 1;
                break;
            }
            lines = 0;
        }
        if (fputc(ch, stdout) == EOF) {
            perror("stdout");
            failed = 1;
            break;
        }
        if (page_size > 0 && ch == '\n')
            ++lines;
    }

    if (ferror(file)) {
        perror("read");
        failed = 1;
    }
    if (fflush(stdout) == EOF) {
        perror("stdout");
        failed = 1;
    }
    if (restore_terminal() == -1)
        failed = 1;
    if (fclose(file) == EOF) {
        perror(argv[1]);
        failed = 1;
    }
    return failed || interrupted;
}
