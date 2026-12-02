/* ui_citoyen.cpp - Temporary GTK 4 stub for the Citizen dashboard.
 * The full dashboard migration is completed in Lot V5.3. */
#include "ui_internal.hpp"

void refresh_citizen_tables(AppContext *state)
{
    (void)state;
}

void start_citizen_realtime_timer(AppContext *state)
{
    stop_citizen_realtime_timer(state);
}

void stop_citizen_realtime_timer(AppContext *state)
{
    if (state->citizenRefreshTimerId != 0) {
        g_source_remove(state->citizenRefreshTimerId);
        state->citizenRefreshTimerId = 0;
    }
}

GtkWidget *citizen_view(AppContext *state)
{
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    GtkWidget *label = gtk_label_new(
        "Citizen dashboard migration is in progress (Lot V5.3).");

    gtk_widget_set_hexpand(root, TRUE);
    gtk_widget_set_vexpand(root, TRUE);
    gtk_widget_set_halign(label, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(label, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(root), label);
    (void)state;
    return root;
}