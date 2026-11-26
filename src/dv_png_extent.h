#pragma once
#include <glib.h>

typedef enum {
    DV_PNG_NOT_PNG,    /* no PNG signature, or unreadable */
    DV_PNG_CLEAN,      /* chunks run to IEND and IEND is the last thing in the file */
    DV_PNG_TRAILING,   /* IEND found, bytes follow it (recovered and padded files: gigabytes of them) */
    DV_PNG_NO_END      /* chunks run out of file before IEND: truncated */
} DvPngEnd;

/* How a PNG file ends, found by walking chunk headers only (a few bytes read per chunk, however
 * large the file). For DV_PNG_TRAILING, *end is the offset just past IEND, so the real image is the
 * first *end bytes. libav would otherwise read everything after it as a further "frame". */
DvPngEnd dv_png_check_end (const char *path, goffset *end);
