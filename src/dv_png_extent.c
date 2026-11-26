#define _GNU_SOURCE
#include "dv_png_extent.h"
#include <stdio.h>
#include <string.h>

#define MAX_CHUNKS 4000000   /* a hostile file cannot keep the walk going forever */

DvPngEnd
dv_png_check_end (const char *path, goffset *end)
{
    static const guint8 sig[8] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
    FILE *f = fopen (path, "rb");
    if (!f)
        return DV_PNG_NOT_PNG;
    DvPngEnd result = DV_PNG_NOT_PNG;
    guint8   hdr[8];
    if (fseeko (f, 0, SEEK_END) != 0)
        goto out;
    off_t size = ftello (f);
    if (size < 8 + 12 || fseeko (f, 0, SEEK_SET) != 0 || fread (hdr, 1, 8, f) != 8 || memcmp (hdr, sig, 8) != 0)
        goto out;

    off_t pos = 8;
    result = DV_PNG_NO_END;
    for (int i = 0; i < MAX_CHUNKS && pos + 12 <= size; i++) {
        if (fseeko (f, pos, SEEK_SET) != 0 || fread (hdr, 1, 8, f) != 8)
            break;
        guint32 len = ((guint32) hdr[0] << 24) | ((guint32) hdr[1] << 16) | ((guint32) hdr[2] << 8) | hdr[3];
        if (len > 0x7fffffffu)
            break;                                   /* not a legal chunk length */
        off_t next = pos + 12 + (off_t) len;         /* length, type, data, CRC */
        if (next > size)
            break;
        if (memcmp (hdr + 4, "IEND", 4) == 0) {
            if (end)
                *end = next;
            result = next == size ? DV_PNG_CLEAN : DV_PNG_TRAILING;
            break;
        }
        pos = next;
    }
out:
    fclose (f);
    return result;
}
