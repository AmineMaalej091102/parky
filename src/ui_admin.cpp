/* ui_admin.cpp - Temporary GTK 4 stub for the Admin dashboard.
 * The full dashboard migration is completed in Lot V5.3. */
#include "ui_internal.hpp"

void refresh_admin_tables(AppContext *state)
{
    (void)state;
}

void start_admin_realtime_timer(AppContext *state)
{
    stop_admin_realtime_timer(state);
}

void stop_admin_realtime_timer(AppContext *state)
{
    if (state->adminRefreshTimerId != 0) {
        g_source_remove(state->adminRefreshTimerId);
        state->adminRefreshTimerId = 0;
    }
}

GtkWidget *admin_view(AppContext *state)
{
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    GtkWidget *label = gtk_label_new(
        "Admin dashboard migration is in progress (Lot V5.3).");

    gtk_widget_set_hexpand(root, TRUE);
    gtk_widget_set_vexpand(root, TRUE);
    gtk_widget_set_halign(label, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(label, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(root), label);
    (void)state;
    return root;
}