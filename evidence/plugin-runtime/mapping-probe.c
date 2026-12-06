#define _GNU_SOURCE
#include <errno.h>
#include <gnu/libc-version.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#ifndef LOCAL_LIBRARY
int local_marker(void);

static int print_maps(const char *phase)
{
    printf("MAPS %s pid=%ld glibc=%s local=%d\n", phase, (long)getpid(),
           gnu_get_libc_version(), local_marker());
    FILE *maps = fopen("/proc/self/maps", "r");
    if (!maps) {
        return 3;
    }
    char *line = NULL;
    size_t length = 0;
    while (getline(&line, &length, maps) >= 0) {
        if (strstr(line, "ld-linux") || strstr(line, "libc.so") || strstr(line, "libmapping-probe.so")) {
            fputs(line, stdout);
        }
    }
    int status = ferror(maps);
    free(line);
    fclose(maps);
    fflush(stdout);
    return status ? 4 : 0;
}

int main(int argc, char **argv)
{
    if (argc < 2 || local_marker() != 42 || (close_range(UINT_MAX, UINT_MAX, 0) != 0 && errno != ENOSYS)) {
        return 2;
    }
    const int status = print_maps(argv[1]);
    if (status || strcmp(argv[1], "parent") != 0) {
        return status;
    }
    const char *helper = getenv("VEDIT_PLUGIN_EXEC");
    if (argc != 3 || !helper) {
        return 2;
    }
    const pid_t child = fork();
    if (child < 0) {
        return 5;
    }
    if (child == 0) {
        execl(helper, helper, "--", argv[2], "native-grandchild", (char *)NULL);
        _exit(126);
    }
    int child_status;
    return waitpid(child, &child_status, 0) == child && WIFEXITED(child_status) ? WEXITSTATUS(child_status) : 6;
}
#else
int local_marker(void)
{
    return 42;
}
#endif
