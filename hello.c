#include <stdio.h>

int main(void)
{
    if (puts("Hello, Linux!") == EOF || fflush(stdout) == EOF) {
        perror("stdout");
        return 1;
    }
    return 0;
}
