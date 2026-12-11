#include <dirent.h>
#include <errno.h>
#include <stdio.h>

static int list_directory(const char *path)
{
    DIR *directory = opendir(path);
    if (directory == NULL) {
        perror(path);
        return 1;
    }

    printf("Directory: %s\n", path);
    int failed = 0;
    for (;;) {
        /* NULL от readdir означает конец списка, если errno равен нулю. */
        errno = 0;
        struct dirent *entry = readdir(directory);
        if (entry == NULL) {
            if (errno) {
                perror(path);
                failed = 1;
            }
            break;
        }
        if (puts(entry->d_name) == EOF) {
            perror("stdout");
            failed = 1;
            break;
        }
    }

    if (closedir(directory) == -1) {
        perror(path);
        failed = 1;
    }
    return failed;
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s DIRECTORY\n", argv[0]);
        return 1;
    }
    int failed = list_directory(".");
    if (list_directory(argv[1]))
        failed = 1;
    if (fflush(stdout) == EOF) {
        perror("stdout");
        failed = 1;
    }
    return failed;
}
