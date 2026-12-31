/* tools/mkinitrd.c — Host tool to pack files into a flat initrd.img archive */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INITRD_MAGIC 0x4D4F4F4CU /* "MOOL" */
#define INITRD_MAX_FILES 32

typedef struct {
    char     name[64];
    uint32_t offset;
    uint32_t size;
} initrd_entry_t;

typedef struct {
    uint32_t magic;
    uint32_t count;
} initrd_header_t;

static const char* basename_of(const char* path) {
    const char* slash = strrchr(path, '/');
    return slash ? (slash + 1) : path;
}

int main(int argc, char** argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <output.img> <file1> [file2 ...]\n", argv[0]);
        return 1;
    }

    int count = argc - 2;
    if (count > INITRD_MAX_FILES) {
        fprintf(stderr, "Too many files (max %d)\n", INITRD_MAX_FILES);
        return 1;
    }

    FILE* out = fopen(argv[1], "wb");
    if (!out) {
        perror("fopen output");
        return 1;
    }

    initrd_header_t hdr;
    hdr.magic = INITRD_MAGIC;
    hdr.count = (uint32_t)count;

    initrd_entry_t entries[INITRD_MAX_FILES];
    memset(entries, 0, sizeof(entries));

    uint32_t data_offset = (uint32_t)(sizeof(hdr) + sizeof(initrd_entry_t) * (uint32_t)count);

    for (int i = 0; i < count; i++) {
        FILE* f = fopen(argv[i + 2], "rb");
        if (!f) {
            perror(argv[i + 2]);
            fclose(out);
            return 1;
        }
        fseek(f, 0, SEEK_END);
        long sz = ftell(f);
        fclose(f);

        strncpy(entries[i].name, basename_of(argv[i + 2]), 63);
        entries[i].offset = data_offset;
        entries[i].size   = (uint32_t)sz;
        data_offset += (uint32_t)sz;
    }

    fwrite(&hdr, sizeof(hdr), 1, out);
    fwrite(entries, sizeof(initrd_entry_t), (size_t)count, out);

    for (int i = 0; i < count; i++) {
        FILE* f = fopen(argv[i + 2], "rb");
        if (!f) {
            perror(argv[i + 2]);
            fclose(out);
            return 1;
        }
        uint8_t buf[1024];
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
            fwrite(buf, 1, n, out);
        }
        fclose(f);
    }

    fclose(out);
    return 0;
}
