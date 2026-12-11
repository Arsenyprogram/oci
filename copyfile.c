#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

static int copy_bytes(FILE *source, FILE *target)
{
    int ch;
    while ((ch = fgetc(source)) != EOF) {
        if (fputc(ch, target) == EOF) {
            perror("write");
            return 1;
        }
    }
    if (ferror(source)) {
        perror("read");
        return 1;
    }
    if (fflush(target) == EOF) {
        perror("write");
        return 1;
    }
    return 0;
}

static int copy_to(FILE *source, const char *path, struct stat source_info)
{
    /* Сначала сравниваем inode, затем очищаем файл назначения. */
    int fd = open(path, O_WRONLY | O_CREAT, 0600);
    if (fd == -1) {
        perror(path);
        return 1;
    }

    struct stat target_info;
    int failed = 1;
    if (fstat(fd, &target_info) == -1) {
        perror("fstat");
    } else if (source_info.st_dev == target_info.st_dev &&
               source_info.st_ino == target_info.st_ino) {
        fputs("Source and destination are the same file.\n", stderr);
    } else if (!S_ISREG(target_info.st_mode)) {
        fputs("Destination must be a regular file.\n", stderr);
    } else if (ftruncate(fd, 0) == -1) {
        perror("ftruncate");
    } else {
        FILE *target = fdopen(fd, "w");
        if (target != NULL) {
            failed = copy_bytes(source, target);
            if (!failed && fchmod(fd, source_info.st_mode & 0777) == -1) {
                perror("fchmod");
                failed = 1;
            }
            if (fclose(target) == EOF) {
                perror(path);
                failed = 1;
            }
            return failed;
        }
        perror("fdopen");
    }

    if (close(fd) == -1)
        perror("close");
    return failed;
}

int main(int argc, char *argv[])
{
    if (argc != 3) {
        fprintf(stderr, "Usage: %s SOURCE DESTINATION\n", argv[0]);
        return 1;
    }

    FILE *source = fopen(argv[1], "r");
    if (source == NULL) {
        perror(argv[1]);
        return 1;
    }

    struct stat info;
    int failed = 1;
    if (fstat(fileno(source), &info) == -1)
        perror("fstat");
    else if (!S_ISREG(info.st_mode))
        fputs("Source must be a regular file.\n", stderr);
    else
        failed = copy_to(source, argv[2], info);

    if (fclose(source) == EOF) {
        perror(argv[1]);
        failed = 1;
    }
    return failed;
}
