/* ui_agent.cpp - Temporary GTK 4 stub for the Agent dashboard.
 * The full dashboard migration is completed in Lot V5.3. */
#include "ui_internal.hpp"

void refresh_agent_tables(AppContext *state)
{
    (void)state;
}

void start_agent_realtime_timer(AppContext *state)
{
    stop_agent_realtime_timer(state);
}

void stop_agent_realtime_timer(AppContext *state)
{
    if (state->agentRefreshTimerId != 0) {
        g_source_remove(state->agentRefreshTimerId);
        state->agentRefreshTimerId = 0;
    }
}

GtkWidget *agent_view(AppContext *state)
{
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    GtkWidget *label = gtk_label_new(
        "Agent dashboard migration is in progress (Lot V5.3).");

    gtk_widget_set_hexpand(root, TRUE);
    gtk_widget_set_vexpand(root, TRUE);
    gtk_widget_set_halign(label, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(label, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(root), label);
    (void)state;
    return root;
}