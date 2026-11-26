#define _GNU_SOURCE
#include "dv_svg_open.h"
#include "dv_debug.h"
#include <stdio.h>
#include <string.h>
#include <glib/gstdio.h>
#include <gio/gio.h>

/* Larger files are opened straight from disk: holding them in memory is not worth it. */
#define SVG_SALVAGE_MAX_BYTES (256 * 1024 * 1024)

gsize
dv_svg_trimmed_length (const guint8 *data, gsize len)
{
    if (len < 2)
        return len;
    gboolean utf16 = data[0] == 0 || data[1] == 0 ||
                     (data[0] == 0xFF && data[1] == 0xFE) || (data[0] == 0xFE && data[1] == 0xFF);
    if (utf16)
        return len;
    while (len > 0 && data[len - 1] == 0)
        len--;
    return len;
}

/* TRUE when the file's last byte is NUL and the file is small enough to salvage. */
static gboolean
ends_in_nul (const char *path)
{
    FILE *f = fopen (path, "rb");
    if (!f)
        return FALSE;
    gboolean yes = FALSE;
    if (fseeko (f, 0, SEEK_END) == 0) {
        off_t size = ftello (f);
        if (size > 0 && size <= SVG_SALVAGE_MAX_BYTES && fseeko (f, size - 1, SEEK_SET) == 0)
            yes = fgetc (f) == 0;
    }
    fclose (f);
    return yes;
}

/* Offset just past the last "</svg>" that ends at or before lim. FALSE when there is none. */
static gboolean
find_tag_end (const guint8 *data, gsize lim, gsize *end)
{
    static const char tag[] = "</svg>";
    const gsize tl = sizeof tag - 1;
    for (gsize i = lim; i >= tl; i--)
        if (memcmp (data + i - tl, tag, tl) == 0) {
            *end = i;
            return TRUE;
        }
    return FALSE;
}

gsize
dv_svg_end_of_document (const guint8 *data, gsize len)
{
    gsize end;
    return find_tag_end (data, len, &end) ? end : len;
}

char *
dv_svg_substitute_context_paint (const char *svg, const char *colour)
{
    /* the opacity names contain the paint names, so they go first */
    static const char *const from[] = { "context-fill-opacity", "context-stroke-opacity", "context-fill", "context-stroke" };
    char *cur = g_strdup (svg);
    for (guint i = 0; i < G_N_ELEMENTS (from); i++) {
        gchar **parts = g_strsplit (cur, from[i], -1);
        g_free (cur);
        cur = g_strjoinv (i < 2 ? "1" : colour, parts);
        g_strfreev (parts);
    }
    return cur;
}

/* The first keep bytes of all, opened as a document that still resolves relative links. */
static RsvgHandle *
open_prefix (const char *path, GBytes *all, gsize keep, GError **err)
{
    GBytes       *part = g_bytes_new_from_bytes (all, 0, keep);
    GInputStream *in   = g_memory_input_stream_new_from_bytes (part);
    GFile        *base = g_file_new_for_path (path);
    RsvgHandle   *h    = rsvg_handle_new_from_stream_sync (in, base, RSVG_HANDLE_FLAGS_NONE, NULL, err);
    g_object_unref (base);
    g_object_unref (in);
    g_bytes_unref (part);
    return h;
}

/* Whole file in memory when it is small enough, else NULL. */
static GBytes *
read_small (const char *path)
{
    gchar *data = NULL;
    gsize  len  = 0;
    GStatBuf st;
    if (g_stat (path, &st) != 0 || st.st_size <= 0 || st.st_size > SVG_SALVAGE_MAX_BYTES ||
        !g_file_get_contents (path, &data, &len, NULL))
        return NULL;
    return g_bytes_new_take (data, len);
}

RsvgHandle *
dv_svg_open (const char *path, GError **err, gboolean *salvaged)
{
    if (salvaged) *salvaged = FALSE;
    if (ends_in_nul (path)) {
        GBytes *all = read_small (path);
        if (all) {
            gsize len = 0;
            const guint8 *d = g_bytes_get_data (all, &len);
            gsize keep = dv_svg_trimmed_length (d, len);
            if (keep > 0 && keep < len) {
                dv_debug_log ("svg open: trimmed %zu bytes of NUL padding from %s", len - keep, path);
                RsvgHandle *h = open_prefix (path, all, keep, err);
                g_bytes_unref (all);
                if (h && salvaged) *salvaged = TRUE;
                return h;
            }
            g_bytes_unref (all);
        }
    }

    GError     *first = NULL;
    RsvgHandle *h     = rsvg_handle_new_from_file (path, &first);
    if (h)
        return h;

    /* Anything after the closing tag (carved or recovered files) is not part of the picture. */
    GBytes *all = read_small (path);
    if (all) {
        gsize len = 0;
        const guint8 *d = g_bytes_get_data (all, &len);
        /* Last closing tag first. If it still fails (a second document, or junk holding a tag of its
         * own), step back to the one before. The whole file already failed, so only shorter cuts count. */
        gsize lim = len, end;
        for (int tries = 0; tries < 16 && !h && find_tag_end (d, lim, &end); tries++) {
            if (end < len) {
                h = open_prefix (path, all, end, NULL);
                if (h) {
                    dv_debug_log ("svg open: dropped %zu bytes after a closing tag of %s", len - end, path);
                    if (salvaged) *salvaged = TRUE;
                    g_clear_error (&first);
                }
            }
            lim = end - 1;
        }
        g_bytes_unref (all);
    }
    if (!h)
        g_propagate_error (err, first);
    return h;
}

RsvgHandle *
dv_svg_open_painted (const char *path, const char *colour, GError **err)
{
    GBytes *all = read_small (path);
    if (!all) {
        g_set_error (err, G_IO_ERROR, G_IO_ERROR_FAILED, "svg too large or unreadable for repainting");
        return NULL;
    }
    gsize len = 0;
    const guint8 *d = g_bytes_get_data (all, &len);
    gsize keep = dv_svg_end_of_document (d, dv_svg_trimmed_length (d, len));
    char *text = g_strndup ((const char *) d, keep);
    char *fixed = (strlen (text) == keep) ? dv_svg_substitute_context_paint (text, colour) : NULL;  /* NUL inside: UTF-16, leave */
    RsvgHandle *h = NULL;
    if (fixed && strcmp (fixed, text) != 0) {
        GBytes *repainted = g_bytes_new_take (fixed, strlen (fixed));
        fixed = NULL;
        h = open_prefix (path, repainted, g_bytes_get_size (repainted), err);
        g_bytes_unref (repainted);
    } else {
        g_set_error (err, G_IO_ERROR, G_IO_ERROR_FAILED, "svg has no context paint to replace");
    }
    g_free (fixed);
    g_free (text);
    g_bytes_unref (all);
    return h;
}
