#pragma once
#include <glib.h>
#include <librsvg/rsvg.h>

/* Length of an SVG buffer without its trailing NUL padding. Recovered and
 * carved files are often a whole SVG followed by zeros up to the disk block
 * size; XML forbids NUL, and newer libxml2 refuses the file for it. UTF-16
 * text is full of NUL bytes, so it is returned unchanged. */
gsize dv_svg_trimmed_length (const guint8 *data, gsize len);

/* Opens an SVG file for rendering. Files that end in NUL padding (and fit in
 * memory) are loaded with the padding trimmed; a file the parser refuses is retried cut after a
 * closing tag; everything else is read straight from the file. *salvaged (may be NULL) is set TRUE
 * when bytes had to be dropped, i.e. the file is damaged. Returns NULL and sets err on failure. */
RsvgHandle *dv_svg_open (const char *path, GError **err, gboolean *salvaged);

/* Offset just past the last "</svg>", or len when there is none. Anything after it is junk that
 * strict XML parsers refuse ("Extra content at the end of the document"). */
gsize dv_svg_end_of_document (const guint8 *data, gsize len);

/* Firefox-style icons paint with fill="context-fill", which only means something inside a host that
 * supplies a colour. Standing alone they draw nothing. Returns a copy of svg with every context-fill
 * and context-stroke replaced by colour, and their -opacity forms by 1. Free with g_free. */
char *dv_svg_substitute_context_paint (const char *svg, const char *colour);

/* dv_svg_open for such a file: reads it (trimmed as dv_svg_open does), substitutes the context paint
 * and opens the result. Fails with an error when the file has no context paint or is too large. */
RsvgHandle *dv_svg_open_painted (const char *path, const char *colour, GError **err);

/* Colour used for context paint when nothing supplies one: mid grey shows on black and on white. */
#define DV_SVG_CONTEXT_COLOUR "#808080"
