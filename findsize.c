#include <dirent.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static int parse_size(const char *text, uintmax_t *size)
{
    if (*text == '\0' || text[strspn(text, "0123456789")] != '\0')
        return -1;
    errno = 0;
    *size = strtoumax(text, NULL, 10);
    return errno ? -1 : 0;
}

static int scan(const char *path, uintmax_t min, uintmax_t max,
                FILE *output, const struct stat *output_info, uintmax_t *count)
{
    DIR *directory = opendir(path);
    if (directory == NULL) {
        perror(path);
        return 1;
    }

    int failed = 0;
    while (!failed) {
        errno = 0;
        struct dirent *entry = readdir(directory);
        if (entry == NULL) {
            if (errno) {
                perror(path);
                failed = 1;
            }
            break;
        }
        const char *name = entry->d_name;
        if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
            continue;

        size_t length = strlen(path) + strlen(name) + 2;
        char *full_path = malloc(length);
        if (full_path == NULL) {
            perror("malloc");
            failed = 1;
            break;
        }
        snprintf(full_path, length, "%s%s%s", path,
                 strcmp(path, "/") == 0 ? "" : "/", name);

        /* lstat оставляет символьные ссылки ссылками и не ведёт по ним. */
        struct stat info;
        if (lstat(full_path, &info) == -1) {
            perror(full_path);
            failed = 1;
        } else if (S_ISDIR(info.st_mode)) {
            failed = scan(full_path, min, max, output, output_info, count);
        } else if (S_ISREG(info.st_mode) &&
                   (info.st_dev != output_info->st_dev ||
                    info.st_ino != output_info->st_ino)) {
            /* Считаем каждый обычный файл, включая не попавшие в диапазон. */
            ++*count;
            uintmax_t size = (uintmax_t)info.st_size;
            if (size >= min && size <= max &&
                fprintf(output, "%s\t%s\t%ju\n", full_path, name, size) < 0) {
                perror("write");
                failed = 1;
            }
        }
        free(full_path);
    }
    if (closedir(directory) == -1) {
        perror(path);
        failed = 1;
    }
    return failed;
}

int main(int argc, char *argv[])
{
    if (argc != 5) {
        fprintf(stderr, "Usage: %s DIRECTORY MIN MAX RESULT\n", argv[0]);
        return 1;
    }
    uintmax_t min, max;
    if (parse_size(argv[2], &min) || parse_size(argv[3], &max) || min > max) {
        fputs("Expected non-negative integer sizes with MIN <= MAX.\n", stderr);
        return 1;
    }

    char *root = realpath(argv[1], NULL);
    if (root == NULL) {
        perror(argv[1]);
        return 1;
    }
    struct stat root_info;
    if (stat(root, &root_info) == -1) {
        perror(root);
        free(root);
        return 1;
    }
    if (!S_ISDIR(root_info.st_mode)) {
        fputs("The first argument must be a directory.\n", stderr);
        free(root);
        return 1;
    }

    FILE *output = fopen(argv[4], "w");
    if (output == NULL) {
        perror(argv[4]);
        free(root);
        return 1;
    }

    uintmax_t count = 0;
    struct stat output_info;
    int failed = 1;
    if (fstat(fileno(output), &output_info) == -1)
        perror("fstat");
    else
        failed = scan(root, min, max, output, &output_info, &count);

    if (fclose(output) == EOF) {
        perror(argv[4]);
        failed = 1;
    }
    free(root);

    if (!failed &&
        (printf("Files inspected: %ju\n", count) < 0 || fflush(stdout) == EOF)) {
        perror("stdout");
        failed = 1;
    }
    return failed;
}
