/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 */

#include <config.h>

#include <string.h>
#include <glib/gstdio.h>
#include <cairo-pdf.h>
#include <pango/pangocairo.h>

#include "ev-document-text.h"
#include "ev-module.h"

/* Each line has its own color, so that each one is a separate run */
static const gchar *lines[] = {
	"ASCII: Hello.",
	"Accents: caf\303\251 na\303\257ve.",
	"Symbols: \342\202\254 \342\200\224 \342\200\234yes\342\200\235."
};

static void
create_pdf (const gchar *path)
{
	cairo_surface_t      *surface;
	cairo_t              *cr;
	PangoLayout          *layout;
	PangoFontDescription *font;
	guint                 i;

	surface = cairo_pdf_surface_create (path, 400, 200);
	cr = cairo_create (surface);
	layout = pango_cairo_create_layout (cr);
	font = pango_font_description_from_string ("Sans 12");
	pango_layout_set_font_description (layout, font);

	for (i = 0; i < G_N_ELEMENTS (lines); i++) {
		cairo_set_source_rgb (cr, 0, 0, i * 0.4);
		cairo_move_to (cr, 20, 20 + 30 * i);
		pango_layout_set_text (layout, lines[i], -1);
		pango_cairo_show_layout (cr, layout);
	}

	pango_font_description_free (font);
	g_object_unref (layout);
	cairo_destroy (cr);
	cairo_surface_finish (surface);
	g_assert_cmpint (cairo_surface_status (surface), ==, CAIRO_STATUS_SUCCESS);
	cairo_surface_destroy (surface);
}

/* PangoAttrList ranges are in bytes, also for non-ASCII text */
static void
test_text_attrs_ranges (void)
{
	EvModule          *module;
	EvDocument        *document;
	EvPage            *page;
	PangoAttrList     *attrs;
	PangoAttrIterator *iter;
	gchar             *dir, *path, *uri, *text;
	const gchar       *line;
	GError            *error = NULL;
	guint              i;

	dir = g_dir_make_tmp ("test-ev-poppler-XXXXXX", &error);
	g_assert_no_error (error);
	path = g_build_filename (dir, "text.pdf", NULL);
	create_pdf (path);
	uri = g_filename_to_uri (path, NULL, &error);
	g_assert_no_error (error);

	module = ev_module_new (PDF_BACKEND_PATH, TRUE);
	g_assert_true (g_type_module_use (G_TYPE_MODULE (module)));
	document = EV_DOCUMENT (ev_module_new_object (module));
	g_assert_true (ev_document_load (document, uri, &error));
	g_assert_no_error (error);

	page = ev_document_get_page (document, 0);
	text = ev_document_text_get_text (EV_DOCUMENT_TEXT (document), page);
	attrs = ev_document_text_get_text_attrs (EV_DOCUMENT_TEXT (document), page);
	g_assert_nonnull (attrs);

	iter = pango_attr_list_get_iterator (attrs);
	line = text;
	for (i = 0; i < G_N_ELEMENTS (lines); i++) {
		const gchar    *next;
		PangoAttrColor *color;
		gint            start, end;

		g_assert_true (g_str_has_prefix (line, lines[i]));
		/* A run includes the line break that follows it */
		next = line + strlen (lines[i]);
		if (*next == '\n')
			next++;

		/* The line may be split in several runs, which together
		 * cover exactly the bytes of the line.
		 */
		for (end = line - text; end < next - text; pango_attr_iterator_next (iter)) {
			gint expected_start = end;

			pango_attr_iterator_range (iter, &start, &end);
			g_assert_cmpint (start, ==, expected_start);
			g_assert_cmpint (end, <=, next - text);
			/* Not in the middle of a multibyte character */
			g_assert_cmpint (text[end] & 0xc0, !=, 0x80);

			color = (PangoAttrColor *) pango_attr_iterator_get (iter, PANGO_ATTR_FOREGROUND);
			g_assert_nonnull (color);
			g_assert_cmpint (ABS (color->color.blue - (gint) (i * 0.4 * 65535)), <, 256);
		}

		line = next;
	}
	g_assert_cmpint (*line, ==, '\0');

	pango_attr_iterator_destroy (iter);
	pango_attr_list_unref (attrs);
	g_free (text);
	g_object_unref (page);
	g_object_unref (document);

	g_unlink (path);
	g_rmdir (dir);
	g_free (uri);
	g_free (path);
	g_free (dir);
}

int
main (int   argc,
      char *argv[])
{
	g_test_init (&argc, &argv, NULL);

	g_test_add_func ("/pdf/text-attrs/ranges", test_text_attrs_ranges);

	return g_test_run ();
}
