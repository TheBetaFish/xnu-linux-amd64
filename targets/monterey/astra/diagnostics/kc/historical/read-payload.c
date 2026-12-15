// SPDX-License-Identifier: APSL-2.0
/* User-space front end for the exact R95 payload reader. No mapping, upload or execution. */
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include "xnu_payload.h"

int main(int argc, char **argv) {
    char *end;
    unsigned long size;
    unsigned char *data;
    struct xnu_payload payload;
    u64_t entry = 0;
    int result;
    if (argc != 2) return 2;
    errno = 0;
    size = strtoul(argv[1], &end, 10);
    if (errno || *end || size < sizeof(struct mh64) || size > (80UL << 20)) return 2;
    data = malloc(size);
    if (!data || fread(data, 1, size, stdin) != size || fgetc(stdin) != EOF || ferror(stdin)) {
        free(data);
        return 3;
    }
    result = xnu_payload_check(&payload, data, size);
    printf("{\"xnu_payload_check\":%d", result);
    if (result == 0) {
        int direct = xnu_payload_direct_entry(&payload, &entry);
        printf(",\"direct_entry_check\":%d,\"local_relocations\":%u,\"has_entry\":%s",
               direct, payload.nlocrel, (direct == 0 && entry) ? "true" : "false");
    }
    puts("}");
    free(data);
    return result ? 1 : 0;
}

