/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <fcntl.h>
#include <unistd.h>
#include <cups/raster.h>

static int test(const char *path, unsigned lines) {
    int fd = open(path, O_RDONLY);

    if (fd < 0) {
        perror("open");
        return 1;
    }
    cups_raster_t *r = cupsRasterOpen(fd, CUPS_RASTER_READ);

    if (!r) {
        close(fd);
        return 1;
    }

    cups_page_header2_t h = {0};
    int status = 1;

    if (!cupsRasterReadHeader2(r, &h) ||
        !h.cupsBytesPerLine ||
        h.cupsHeight < lines ||
        h.cupsBytesPerLine > UINT_MAX / lines
    ) {
        fprintf(stderr, "Invalid header or insufficient lines\n");
        goto done;
    }

    unsigned requested = h.cupsBytesPerLine * lines;
    unsigned char *buf = malloc(requested);

    if (!buf) {
        perror("malloc");
        goto done;
    }

    unsigned received = cupsRasterReadPixels(r, buf, requested);
    printf("Lines: %u, requested: %u, received: %u\n", lines, requested, received);
    free(buf);
    status = 0;

done:
    cupsRasterClose(r);
    close(fd);
    return status;
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s raster-file\n", argv[0]);
        return 1;
    }
    int single = test(argv[1], 1);
    int multi = test(argv[1], 128);
    return single || multi;
}
