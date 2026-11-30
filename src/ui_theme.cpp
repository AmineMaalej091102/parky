/* ui_theme.c - PARKY centralized GTK+ 3 theme and shared widget
 * builders: embedded GtkCssProvider stylesheet, styled buttons, tree-view
 * factory, pixbuf logo/avatar rendering, and the modal dialog helpers. */
#include "ui_internal.hpp"

#include <cairo.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

GtkWidget *ui_main_window = NULL;
int ui_css_widget_counter = 0;

void load_parky_css(void)
{
    const char *css =
        "#parky-window, #parky-window notebook, "
        "#parky-window notebook > stack, #parky-window paned "
        "{ background-color: #C5D3E6; }\n"
        "#parky-header { background-color: #1B2A4A; }\n"
        "#parky-slate { background-color: #C5D3E6; }\n"
        "#auth-card { background-color: #FFFFFF; "
        "border-radius: 14px; border: 1px solid #CBD5E1; }\n"
        "#parky-card { background-color: #FFFFFF; "
        "border-radius: 10px; }\n"
        "#parky-window .kpi-tile { border-radius: 10px; }\n"
        "#parky-window entry { background-color: #FFFFFF; "
        "color: #1B2A4A; border-radius: 8px; }\n"
        "#parky-window button { border-radius: 8px; }\n"
        "#parky-window combobox button { border-radius: 8px; }\n"
        "#parky-window textview { background-color: #FFFFFF; "
        "color: #0F172A; border-radius: 8px; }\n"
        "#parky-window .form-textview { border: 1px solid #CBD5E1; "
        "border-radius: 8px; padding: 8px; }\n"
        "#parky-window treeview { background-color: #FFFFFF; "
        "color: #0F172A; border-radius: 0px; }\n"
        "#parky-window treeview header button { "
        "border-radius: 0px; }\n"
        "#parky-window treeview.view row { "
        "border-bottom: 1px solid #E2E8F0; }\n"
        "#parky-window treeview.view row:hover { "
        "background-color: #E2E8F0; }\n"
        "#parky-window treeview.view row:selected { "
        "background-color: #DBEAFE; color: #0F172A; }\n"
        "#parky-window treeview.view row:selected:hover { "
        "background-color: #BFDBFE; color: #0F172A; }\n"
        "#parky-window textview text { background-color: #FFFFFF; "
        "color: #0F172A; }\n"
        "#strength-bar trough { background-color: #E2E8F0; }\n"
        "#strength-bar progress { background-color: #EF4444; }\n"
        "#strength-bar.medium progress { background-color: #F59E0B; }\n"
        "#strength-bar.strong progress { background-color: #10B981; }\n";
    GtkCssProvider *provider = gtk_css_provider_new();

    gtk_css_provider_load_from_data(provider, css, -1, NULL);
    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(), GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(provider);
}

/* Attach per-widget colors (buttons, KPI pills) through a small
   GtkCssProvider keyed on a unique widget name. */

void style_button_colors(GtkWidget *widget, const char *bgHex,
                                const char *hoverHex, const char *fgHex)
{
    char name[32];
    char css[512];

    snprintf(name, sizeof(name), "parky-styled-%d", ++ui_css_widget_counter);
    gtk_widget_set_name(widget, name);
    snprintf(css, sizeof(css),
             "#%s { background-color: %s; background-image: none; "
             "color: %s; text-shadow: none; }\n"
             "#%s:hover { background-color: %s; background-image: none; "
             "color: %s; }\n"
             "#%s:active { background-color: %s; background-image: none; "
             "color: %s; }",
             name, bgHex, fgHex,
             name, hoverHex, fgHex,
             name, hoverHex, fgHex);
    {
        GtkCssProvider *provider = gtk_css_provider_new();
        gtk_css_provider_load_from_data(provider, css, -1, NULL);
        gtk_style_context_add_provider(
            gtk_widget_get_style_context(widget),
            GTK_STYLE_PROVIDER(provider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        g_object_unref(provider);
    }
}


gint show_dialog(GtkWindow *parent, GtkMessageType type,
                        const char *title, const char *msg)
{
    GtkWidget *dialog;
    GtkButtonsType buttons =
        title != NULL && strstr(title, "Confirm") != NULL ?
        GTK_BUTTONS_YES_NO : GTK_BUTTONS_OK;
    GtkWindow *dialogParent =
        parent != NULL ? parent : GTK_WINDOW(ui_main_window);

    dialog = gtk_message_dialog_new(
        dialogParent,
        GTK_DIALOG_MODAL,
        type,
        buttons,
        "%s",
        msg);
    gtk_window_set_title(GTK_WINDOW(dialog), title);
    gtk_window_set_transient_for(GTK_WINDOW(dialog),
                                 GTK_WINDOW(ui_main_window));
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);
    gtk_window_set_position(GTK_WINDOW(dialog),
                            GTK_WIN_POS_CENTER_ON_PARENT);
    {
        gint response = gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return response;
    }
}


void show_message(AppContext *state, GtkMessageType type,
                         const char *title, const char *message)
{
    (void)state;
    show_dialog(NULL, type, title, message);
}


GtkWidget *make_stock_button(const char *label, const char *stock)
{
    GtkWidget *button = gtk_button_new();
    GtkWidget *content = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *icon = gtk_image_new_from_icon_name(
        stock, GTK_ICON_SIZE_BUTTON);
    gtk_box_pack_start(GTK_BOX(content), icon, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(content), gtk_label_new(label),
                       FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(button), content);
    return button;
}


GtkWidget *make_icon_button(const char *stock,
                                   const char *tooltip)
{
    GtkWidget *button = gtk_button_new();
    GtkWidget *icon = gtk_image_new_from_icon_name(
        stock, GTK_ICON_SIZE_BUTTON);
    gtk_container_add(GTK_CONTAINER(button), icon);
    gtk_widget_set_size_request(button, 34, 34);
    gtk_widget_set_tooltip_text(button, tooltip);
    return button;
}


GdkPixbuf *load_parky_logo(void)
{
    GdkPixbuf *logo = gdk_pixbuf_new_from_file_at_scale(
        "assets/logo.png", 72, 72, TRUE, NULL);
    if (logo == NULL)
        logo = gdk_pixbuf_new_from_file_at_scale(
            "assets/logo.jpg", 72, 72, TRUE, NULL);
    return logo;
}


GtkWidget *make_stock_tab(const char *label, const char *stock)
{
    GtkWidget *tab = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    GtkWidget *icon = gtk_image_new_from_icon_name(
        stock, GTK_ICON_SIZE_MENU);
    gtk_box_pack_start(GTK_BOX(tab), icon, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(tab), gtk_label_new(label),
                       FALSE, FALSE, 0);
    return tab;
}


GdkPixbuf *make_parky_logo(void)
{
    GdkPixbuf *pixbuf = gdk_pixbuf_new(GDK_COLORSPACE_RGB,
                                       TRUE, 8, 96, 96);
    cairo_surface_t *surface;
    cairo_t *cr;
    gdk_pixbuf_fill(pixbuf, 0x00000000);
    surface = cairo_image_surface_create_for_data(
        gdk_pixbuf_get_pixels(pixbuf),
        CAIRO_FORMAT_ARGB32,
        96, 96,
        gdk_pixbuf_get_rowstride(pixbuf));
    cr = cairo_create(surface);
    cairo_set_source_rgb(cr, 0.106, 0.165, 0.290);
    cairo_rectangle(cr, 4, 4, 88, 88);
    cairo_fill(cr);
    cairo_set_line_width(cr, 4);
    cairo_set_source_rgb(cr, 0.949, 0.663, 0.000);
    cairo_rectangle(cr, 8, 8, 80, 80);
    cairo_stroke(cr);
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_set_font_size(cr, 54);
    cairo_move_to(cr, 29, 67);
    cairo_show_text(cr, "P");
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    return pixbuf;
}


GdkPixbuf *make_default_avatar(const char *initials)
{
    GdkPixbuf *pixbuf = gdk_pixbuf_new(GDK_COLORSPACE_RGB,
                                       TRUE, 8, 36, 36);
    cairo_surface_t *surface;
    cairo_t *cr;
    char letter[2] = {'U', '\0'};
    gdk_pixbuf_fill(pixbuf, 0x00000000);
    surface = cairo_image_surface_create_for_data(
        gdk_pixbuf_get_pixels(pixbuf),
        CAIRO_FORMAT_ARGB32,
        36, 36,
        gdk_pixbuf_get_rowstride(pixbuf));
    cr = cairo_create(surface);
    cairo_set_source_rgb(cr, 0.122, 0.373, 0.302);
    cairo_arc(cr, 18, 18, 16, 0.0, 6.28318);
    cairo_fill(cr);
    if (initials != NULL && initials[0] != '\0')
        letter[0] = initials[0];
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_set_font_size(cr, 15);
    cairo_move_to(cr, 12, 23);
    cairo_show_text(cr, letter);
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    return pixbuf;
}


void style_button(GtkWidget *button, const char *background,
                         const char *foreground)
{
    style_button_colors(button, background, background, foreground);
}


int confirm_destructive_action(AppContext *state,
                                      const char *action,
                                      const char *details)
{
    gint response;
    char message[256];
    snprintf(message, sizeof(message), "%s\n%s", action, details);
    (void)state;
    response = show_dialog(NULL, GTK_MESSAGE_WARNING,
                           "Confirm destructive action", message);
    return response == GTK_RESPONSE_YES;
}


GtkWidget *make_tree_view_markup(const char *frameTitle,
                                         GtkListStore **store,
                                         const char **titles, int columnCount,
                                         int markupColumn)
{
    GtkWidget *tree = gtk_tree_view_new();
    GtkWidget *scroller = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *frame = gtk_frame_new(frameTitle);
    GType types[9];
    int i;
    if (columnCount > 8) {
        columnCount = 8;
    }
    for (i = 0; i < columnCount + 1; ++i) {
        types[i] = G_TYPE_STRING;
    }
    gtk_container_set_border_width(GTK_CONTAINER(frame), 6);
    gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_ETCHED_IN);
    *store = gtk_list_store_newv(columnCount + 1, types);
    gtk_tree_view_set_model(GTK_TREE_VIEW(tree), GTK_TREE_MODEL(*store));
    g_object_unref(*store);
    /* Subtle horizontal row dividers on every dashboard table. */
    gtk_tree_view_set_grid_lines(GTK_TREE_VIEW(tree),
                                 GTK_TREE_VIEW_GRID_LINES_HORIZONTAL);
    gtk_style_context_add_class(gtk_widget_get_style_context(tree), "view");
    for (i = 0; i < columnCount; ++i) {
        GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *column = gtk_tree_view_column_new_with_attributes(
            titles[i], renderer, i == markupColumn ? "markup" : "text", i, NULL);
        gtk_tree_view_column_add_attribute(column, renderer, "cell-background", columnCount);
        gtk_tree_view_append_column(GTK_TREE_VIEW(tree), column);
        gtk_tree_view_column_set_sizing(column,
                                        GTK_TREE_VIEW_COLUMN_AUTOSIZE);
        gtk_tree_view_column_set_expand(column, TRUE);
        if (strcmp(titles[i], "ID") == 0)
            gtk_tree_view_column_set_visible(column, FALSE);
    }
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroller),
                                   GTK_POLICY_AUTOMATIC,
                                   GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroller), tree);
    gtk_container_add(GTK_CONTAINER(frame), scroller);
    gtk_widget_set_size_request(scroller, -1, 90);
    return frame;
}


GtkWidget *make_tree_view(const char *frameTitle,
                                 GtkListStore **store,
                                 const char **titles, int columnCount)
{
    return make_tree_view_markup(frameTitle, store, titles, columnCount, -1);
}


GtkListStore *tree_store(AppContext *state, GtkWidget *treeWidget)
{
    GtkWidget *tree;
    (void)state;
    tree = gtk_bin_get_child(GTK_BIN(
        gtk_bin_get_child(GTK_BIN(treeWidget))));
    return GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(tree)));
}


int tree_selected_first_id(AppContext *state, GtkWidget *treeWidget)
{
    GtkWidget *frameChild;
    GtkWidget *scroller;
    GtkWidget *tree;
    GtkTreeSelection *selection;
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *text = NULL;
    int id = 0;

    frameChild = gtk_bin_get_child(GTK_BIN(treeWidget));
    scroller = GTK_IS_SCROLLED_WINDOW(frameChild) ?
               frameChild : frameChild;
    tree = gtk_bin_get_child(GTK_BIN(scroller));
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    model = gtk_tree_view_get_model(GTK_TREE_VIEW(tree));
    if (gtk_tree_selection_get_selected(selection, &model, &iter)) {
        gtk_tree_model_get(model, &iter, 0, &text, -1);
        if (text != NULL) {
            id = atoi(text);
            g_free(text);
        }
    }
    (void)state;
    return id;
}

/* Re-select the row with the given ID (column 0) in a tree view, if present.
   Used by refresh_admin_tables() to keep the active selection across reloads. */

void tree_select_id(GtkWidget *treeWidget, int id)
{
    GtkWidget *frameChild;
    GtkWidget *scroller;
    GtkWidget *tree;
    GtkListStore *store;
    GtkTreeSelection *selection;
    GtkTreeIter iter;
    gboolean valid;
    gchar *text = NULL;

    frameChild = gtk_bin_get_child(GTK_BIN(treeWidget));
    scroller = GTK_IS_SCROLLED_WINDOW(frameChild) ? frameChild : frameChild;
    tree = gtk_bin_get_child(GTK_BIN(scroller));
    store = GTK_LIST_STORE(gtk_tree_view_get_model(GTK_TREE_VIEW(tree)));
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    valid = gtk_tree_model_get_iter_first(GTK_TREE_MODEL(store), &iter);
    while (valid) {
        text = NULL;
        gtk_tree_model_get(GTK_TREE_MODEL(store), &iter, 0, &text, -1);
        if (text != NULL && atoi(text) == id) {
            gtk_tree_selection_select_iter(selection, &iter);
            g_free(text);
            return;
        }
        g_free(text);
        valid = gtk_tree_model_iter_next(GTK_TREE_MODEL(store), &iter);
    }
}


int sanitize_storage_text(char *dst, size_t size, const char *src)
{
    size_t len;
    size_t start = 0;
    size_t end;
    size_t out = 0;

    if (size == 0)
        return 0;
    dst[0] = '\0';
    if (src == NULL)
        return 0;
    len = std::char_traits<char>::length(src);
    while (start < len && isspace((unsigned char)src[start]))
        ++start;
    end = len;
    while (end > start && isspace((unsigned char)src[end - 1]))
        --end;
    if (start >= end)
        return 0;
    for (; start < end && out + 1 < size; ++start) {
        unsigned char ch = (unsigned char)src[start];
        if (isspace(ch) || ch == '|') {
            if (out == 0 || dst[out - 1] != '_')
                dst[out++] = '_';
        } else {
            dst[out++] = (char)ch;
        }
    }
    dst[out] = '\0';
    return out > 0;
}


void clear_entry_to_placeholder(GtkWidget *entry)
{
    /* Native placeholders render automatically once the text is empty. */
    gtk_entry_set_text(GTK_ENTRY(entry), "");
}


void style_action_button(GtkWidget *button, const char *bgHex,
                                const char *prelightHex, const char *fgHex)
{
    style_button_colors(button, bgHex, prelightHex, fgHex);
}


GtkWidget *make_white_card(int width, GtkWidget *child)
{
    GtkWidget *frame = gtk_frame_new(NULL);
    GtkWidget *event = gtk_event_box_new();

    gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_ETCHED_IN);
    if (width > 0)
        gtk_widget_set_size_request(frame, width, -1);
    gtk_widget_set_name(event, "parky-card");
    gtk_container_add(GTK_CONTAINER(event), child);
    gtk_container_add(GTK_CONTAINER(frame), event);
    return frame;
}


GtkWidget *make_spot_counter_tile(const char *caption,
                                         GtkWidget **valueLabel)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    GtkWidget *val = gtk_label_new(NULL);
    GtkWidget *cap = gtk_label_new(NULL);
    char capMarkup[128];

    gtk_label_set_xalign(GTK_LABEL(val), 0.5);
    gtk_label_set_yalign(GTK_LABEL(val), 0.5);
    gtk_label_set_xalign(GTK_LABEL(cap), 0.5);
    gtk_label_set_yalign(GTK_LABEL(cap), 0.5);
    snprintf(capMarkup, sizeof(capMarkup),
             "<span foreground='#475569' size='small' weight='bold'>%s</span>",
             caption);
    gtk_label_set_markup(GTK_LABEL(cap), capMarkup);
    gtk_box_pack_start(GTK_BOX(box), val, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), cap, FALSE, FALSE, 0);
    *valueLabel = val;
    return box;
}


GtkWidget *make_admin_panel_card(GtkWidget *child, int width)
{
    GtkWidget *frame = gtk_frame_new(NULL);
    GtkWidget *event = gtk_event_box_new();

    gtk_frame_set_shadow_type(GTK_FRAME(frame), GTK_SHADOW_ETCHED_IN);
    gtk_widget_set_size_request(frame, width, -1);
    gtk_widget_set_name(event, "parky-card");
    gtk_container_add(GTK_CONTAINER(event), child);
    gtk_container_add(GTK_CONTAINER(frame), event);
    return frame;
}


GtkWidget *admin_panel_entry_row(const char *iconStock,
                                        const char *placeholder,
                                        GtkWidget **entry)
{
    GtkWidget *box  = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *icon = gtk_image_new_from_icon_name(iconStock, GTK_ICON_SIZE_BUTTON);
    GtkWidget *text = gtk_entry_new();

    gtk_widget_set_size_request(icon, 20, 20);
    gtk_widget_set_size_request(text, -1, 34);
    gtk_entry_set_alignment(GTK_ENTRY(text), 0.0);
    gtk_entry_set_placeholder_text(GTK_ENTRY(text), placeholder);
    gtk_box_pack_start(GTK_BOX(box), icon, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), text, TRUE, TRUE, 0);
    *entry = text;
    return box;
}


GtkWidget *make_admin_action_button(const char *labelText,
                                            const char *stock,
                                            const char *bgHex,
                                            const char *prelightHex,
                                            const char *fgHex)
{
    GtkWidget *button  = gtk_button_new();
    GtkWidget *content = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *icon    = gtk_image_new_from_icon_name(stock, GTK_ICON_SIZE_BUTTON);
    GtkWidget *label   = gtk_label_new(NULL);
    gchar *escaped     = g_markup_escape_text(labelText, -1);
    char markup[160];

    snprintf(markup, sizeof(markup),
             "<span weight='bold'>%s</span>", escaped);
    g_free(escaped);
    gtk_label_set_markup(GTK_LABEL(label), markup);
    gtk_box_pack_start(GTK_BOX(content), icon,  FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(content), label, FALSE, FALSE, 0);
    gtk_widget_set_halign(content, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(content, GTK_ALIGN_CENTER);
    gtk_container_add(GTK_CONTAINER(button), content);
    gtk_widget_set_size_request(button, -1, 36);
    style_action_button(button, bgHex, prelightHex, fgHex);
    return button;
}


GtkWidget *make_icon_action_button(const char *stock,
                                          const char *tooltip,
                                          const char *bgHex,
                                          const char *prelightHex,
                                          const char *fgHex)
{
    GtkWidget *button = gtk_button_new();
    GtkWidget *icon   = gtk_image_new_from_icon_name(stock, GTK_ICON_SIZE_BUTTON);
    gtk_container_add(GTK_CONTAINER(button), icon);
    gtk_widget_set_size_request(button, 36, 36);
    gtk_widget_set_tooltip_text(button, tooltip);
    style_action_button(button, bgHex, prelightHex, fgHex);
    return button;
}

/* ---------------------------------------------------------------------
   Admin analytics: native Cairo bar chart + CSV report export
   --------------------------------------------------------------------- */

/* "draw" handler for the Overview chart: one grouped bar pair per
   parking comparing Occupancy % (emerald) and Revenue in TND (navy). */
