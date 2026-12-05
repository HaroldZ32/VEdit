#define _GNU_SOURCE
#include <elf.h>
#include <errno.h>
#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

extern char **environ;

enum program_kind { INVALID, DIRECT, GNU_ELF };

static enum program_kind elf_kind(int fd, const Elf64_Ehdr *header, off_t size)
{
    if (header->e_ident[EI_CLASS] != ELFCLASS64 || header->e_ident[EI_DATA] != ELFDATA2LSB ||
        header->e_machine != EM_X86_64 || (header->e_type != ET_EXEC && header->e_type != ET_DYN) ||
        header->e_phentsize != sizeof(Elf64_Phdr) || header->e_phnum == 0 ||
        header->e_phnum == PN_XNUM || header->e_phoff < sizeof(*header) ||
        header->e_phoff > (uint64_t)size ||
        header->e_phnum > ((uint64_t)size - header->e_phoff) / sizeof(Elf64_Phdr)) {
        return INVALID;
    }
    enum program_kind kind = DIRECT;
    for (unsigned int i = 0; i < header->e_phnum; ++i) {
        Elf64_Phdr ph;
        const off_t offset = (off_t)(header->e_phoff + i * sizeof(ph));
        if (pread(fd, &ph, sizeof(ph), offset) != sizeof(ph)) {
            return INVALID;
        }
        if (ph.p_type != PT_INTERP) {
            continue;
        }
        char interpreter[128];
        if (kind != DIRECT || ph.p_filesz == 0 || ph.p_filesz > sizeof(interpreter) ||
            ph.p_offset > (uint64_t)size || ph.p_filesz > (uint64_t)size - ph.p_offset ||
            pread(fd, interpreter, ph.p_filesz, (off_t)ph.p_offset) != (ssize_t)ph.p_filesz ||
            interpreter[ph.p_filesz - 1] != '\0' || strlen(interpreter) + 1 != ph.p_filesz ||
            (strcmp(interpreter, "/lib64/ld-linux-x86-64.so.2") != 0 &&
             strcmp(interpreter, "/lib/x86_64-linux-gnu/ld-linux-x86-64.so.2") != 0)) {
            return INVALID;
        }
        kind = GNU_ELF;
    }
    return kind;
}

static enum program_kind classify(const char *program)
{
    const int fd = open(program, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    if (fd < 0) {
        return INVALID;
    }
    struct stat info;
    Elf64_Ehdr header;
    enum program_kind kind = INVALID;
    if (fstat(fd, &info) == 0 && S_ISREG(info.st_mode) &&
        !(info.st_mode & (S_ISUID | S_ISGID)) && access(program, X_OK) == 0) {
        const ssize_t length = pread(fd, &header, sizeof(header), 0);
        if (length >= 2 && header.e_ident[0] == '#' && header.e_ident[1] == '!') {
            kind = DIRECT;
        } else if (length == sizeof(header) && memcmp(header.e_ident, ELFMAG, SELFMAG) == 0) {
            kind = elf_kind(fd, &header, info.st_size);
        }
    }
    close(fd);
    return kind;
}

static bool reset_library_environment(void)
{
    for (size_t i = 0; environ[i] != NULL;) {
        if (strncmp(environ[i], "LD_", 3) != 0) {
            ++i;
            continue;
        }
        const char *equals = strchr(environ[i], '=');
        if (!equals) {
            ++i;
            continue;
        }
        char *key = strndup(environ[i], (size_t)(equals - environ[i]));
        if (!key) {
            return false;
        }
        const int result = unsetenv(key);
        free(key);
        if (result != 0) {
            return false;
        }
    }
    return unsetenv("GLIBC_TUNABLES") == 0 && unsetenv("LOCPATH") == 0;
}

int main(int argc, char **argv)
{
    if (argc < 5 || strcmp(argv[3], "--") != 0 || argv[4][0] != '/') {
        fprintf(stderr, "Usage: vedit-plugin-exec -- /absolute/program [args...]\n");
        return 2;
    }
    const char *program = argv[4];
    const enum program_kind kind = classify(program);
    if (kind == INVALID) {
        fprintf(stderr, "vedit-plugin-exec: unsupported or unreadable executable: %s\n", program);
        return 126;
    }
    if (!reset_library_environment()) {
        perror("vedit-plugin-exec: reset library environment");
        return 126;
    }
    if (kind == DIRECT) {
        execv(program, argv + 4);
    } else {
        char **command = calloc((size_t)argc + 3, sizeof(*command));
        if (!command) {
            perror("vedit-plugin-exec: allocate argv");
            return 126;
        }
        command[0] = argv[1];
        command[1] = "--inhibit-cache";
        command[2] = "--library-path";
        command[3] = argv[2];
        for (int i = 4; i < argc; ++i) {
            command[i] = argv[i];
        }
        execv(command[0], command);
    }
    const int error = errno;
    fprintf(stderr, "vedit-plugin-exec: %s: %s\n", program, strerror(error));
    return error == ENOENT ? 127 : 126;
}
