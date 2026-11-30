/* ui_admin.c - PARKY admin dashboard: KPI pills, five tabs, native Cairo
 * occupancy/revenue chart, CSV report export, and 2s live polling. */
#include "ui_internal.hpp"

#include <cairo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GtkWidget *admin_user_tree(AppContext *state, UserRole role)
{
    return role == USER_AGENT ? state->adminAgents : state->adminUsers;
}


static GtkWidget *admin_user_name(AppContext *state, UserRole role)
{
    return role == USER_AGENT ? state->adminAgentName :
                                state->adminCitizenName;
}


static GtkWidget *admin_user_email(AppContext *state, UserRole role)
{
    return role == USER_AGENT ? state->adminAgentEmail :
                                state->adminCitizenEmail;
}


static GtkWidget *admin_user_password(AppContext *state, UserRole role)
{
    return role == USER_AGENT ? state->adminAgentPassword :
                                state->adminCitizenPassword;
}


static UserRole admin_action_role(GtkWidget *widget)
{
    gpointer value = g_object_get_data(G_OBJECT(widget), "parky-role");
    return value != NULL ? (UserRole)GPOINTER_TO_INT(value) :
                           USER_CITIZEN;
}


static void set_admin_action_role(GtkWidget *widget, UserRole role)
{
    g_object_set_data(G_OBJECT(widget), "parky-role",
                      GINT_TO_POINTER((int)role));
}


void refresh_admin_tables(AppContext *state)
{
    GtkListStore *store;
    GtkListStore *agentStore;
    GtkTreeIter iter;
    char value[128];
    int i;
    int agentCount = 0;
    int pending = 0;
    int usersSelId = 0;
    int agentsSelId = 0;
    int parkingsSelId = 0;
    int complaintsSelId = 0;

    /* Remember the active row of each table so a timed reload keeps the
       selection instead of jumping back to the first row. */
    usersSelId = tree_selected_first_id(state, state->adminUsers);
    agentsSelId = tree_selected_first_id(state, state->adminAgents);
    parkingsSelId = tree_selected_first_id(state, state->adminParkings);
    complaintsSelId =
        tree_selected_first_id(state, state->adminComplaints);

    store = tree_store(state, state->adminUsers);
    agentStore = tree_store(state, state->adminAgents);
    gtk_list_store_clear(store);
    gtk_list_store_clear(agentStore);
    for (i = 0; i < static_cast<int>(state->repo.getUsersPOD().size()); ++i) {
        char assigned[PARKY_NAME_LENGTH];
        GtkListStore *targetStore;
        if (state->repo.getUsersPOD()[i].role == USER_ADMIN)
            continue;
        targetStore = state->repo.getUsersPOD()[i].role == USER_AGENT ?
                      agentStore : store;
        if (state->repo.getUsersPOD()[i].role == USER_AGENT)
            ++agentCount;
        assigned[0] = '\0';
        if (state->repo.getUsersPOD()[i].assignedParkingId > 0) {
            int p;
            for (p = 0; p < static_cast<int>(state->repo.getParkingsPOD().size()); ++p) {
                if (state->repo.getParkingsPOD()[p].id ==
                    state->repo.getUsersPOD()[i].assignedParkingId) {
                    snprintf(assigned, sizeof(assigned), "%s",
                             state->repo.getParkingsPOD()[p].name);
                    break;
                }
            }
        }
        if (assigned[0] == '\0')
            snprintf(assigned, sizeof(assigned), "Unassigned");
        gtk_list_store_append(targetStore, &iter);
        snprintf(value, sizeof(value), "%d", state->repo.getUsersPOD()[i].id);
        if (state->repo.getUsersPOD()[i].role == USER_AGENT) {
            gtk_list_store_set(targetStore, &iter, 0, value, 1,
                               state->repo.getUsersPOD()[i].name, 2,
                               state->repo.getUsersPOD()[i].email, 3,
                               assigned, 4,
                               (i % 2 == 0) ? "#FFFFFF" : "#EEF3F9", -1);
        } else {
            gtk_list_store_set(targetStore, &iter, 0, value, 1,
                               state->repo.getUsersPOD()[i].name, 2,
                               state->repo.getUsersPOD()[i].email, 3,
                               (i % 2 == 0) ? "#FFFFFF" : "#EEF3F9", -1);
        }
    }
    tree_select_id(state->adminUsers, usersSelId);
    tree_select_id(state->adminAgents, agentsSelId);

    store = tree_store(state, state->adminParkings);
    gtk_list_store_clear(store);
    for (i = 0; i < static_cast<int>(state->repo.getParkingsPOD().size()); ++i) {
        char total[32], available[32], price[32];
        char displayName[PARKY_NAME_LENGTH];
        char displayZone[PARKY_TEXT_LENGTH];
        const char *agentName = "Unassigned";
        int j;
        snprintf(total, sizeof(total), "%d",
                 state->repo.getParkingsPOD()[i].totalSpots);
        snprintf(available, sizeof(available), "%d",
                 state->repo.getParkingsPOD()[i].availableSpots);
        snprintf(price, sizeof(price), "2.00 TND/hr");
        format_display_text(displayName, sizeof(displayName),
                            state->repo.getParkingsPOD()[i].name);
        format_display_text(displayZone, sizeof(displayZone),
                            state->repo.getParkingsPOD()[i].address);
        for (j = 0; j < static_cast<int>(state->repo.getUsersPOD().size()); ++j) {
            if (state->repo.getUsersPOD()[j].role == USER_AGENT &&
                state->repo.getUsersPOD()[j].assignedParkingId ==
                state->repo.getParkingsPOD()[i].id) {
                agentName = state->repo.getUsersPOD()[j].name;
                break;
            }
        }
        gtk_list_store_append(store, &iter);
        snprintf(value, sizeof(value), "%d", state->repo.getParkingsPOD()[i].id);
        gtk_list_store_set(store, &iter, 0, value, 1,
                           displayName, 2,
                           displayZone, 3, total,
                           4, available, 5, price, 6, agentName, 7,
                           (i % 2 == 0) ? "#FFFFFF" : "#EEF3F9", -1);
    }
    tree_select_id(state->adminParkings, parkingsSelId);

    store = tree_store(state, state->adminComplaints);
    gtk_list_store_clear(store);
    for (i = 0; i < static_cast<int>(state->repo.getComplaintsPOD().size()); ++i) {
        const char *from = "Unknown";
        int j;
        if (state->repo.getComplaintsPOD()[i].status != 2)
            ++pending;
        for (j = 0; j < static_cast<int>(state->repo.getUsersPOD().size()); ++j) {
            if (state->repo.getUsersPOD()[j].id ==
                state->repo.getComplaintsPOD()[i].citizenId) {
                from = state->repo.getUsersPOD()[j].name;
                break;
            }
        }
        gtk_list_store_append(store, &iter);
        snprintf(value, sizeof(value), "%d", state->repo.getComplaintsPOD()[i].id);
        gtk_list_store_set(store, &iter, 0, value, 1,
                           from, 2, state->repo.getComplaintsPOD()[i].subject, 3,
                           state->repo.getComplaintsPOD()[i].status == 2 ?
                           "Resolved" : "Open", 4,
                           (i % 2 == 0) ? "#FFFFFF" : "#EEF3F9", -1);
    }
    tree_select_id(state->adminComplaints, complaintsSelId);

    {
        char markup[128];
        int totalSpots = 0;
        int occupiedSpots = 0;
        double globalRate;

        snprintf(markup, sizeof(markup),
                 "<span foreground='white' size='xx-large'"
                 " weight='bold'>%d</span>",
                 static_cast<int>(state->repo.getUsersPOD().size()));
        gtk_label_set_markup(GTK_LABEL(state->adminTotalUsers), markup);

        snprintf(markup, sizeof(markup),
                 "<span foreground='white' size='xx-large'"
                 " weight='bold'>%d</span>",
                 static_cast<int>(state->repo.getParkingsPOD().size()));
        gtk_label_set_markup(GTK_LABEL(state->adminTotalParkings), markup);

        snprintf(markup, sizeof(markup),
                 "<span foreground='white' size='xx-large'"
                 " weight='bold'>%d</span>",
                 agentCount);
        gtk_label_set_markup(GTK_LABEL(state->adminParkingAgents), markup);

        snprintf(markup, sizeof(markup),
                 "<span foreground='white' size='xx-large'"
                 " weight='bold'>%d</span>",
                 pending);
        gtk_label_set_markup(GTK_LABEL(state->adminPendingComplaints), markup);

        if (state->adminGlobalOccupancy != NULL) {
            for (i = 0; i < static_cast<int>(state->repo.getParkingsPOD().size()); ++i) {
                totalSpots += state->repo.getParkingsPOD()[i].totalSpots;
                occupiedSpots += state->repo.getParkingsPOD()[i].totalSpots -
                                 state->repo.getParkingsPOD()[i].availableSpots;
            }
            globalRate = totalSpots > 0 ?
                         ((double)occupiedSpots / (double)totalSpots) * 100.0 :
                         0.0;
            snprintf(markup, sizeof(markup),
                     "<span foreground='white' size='xx-large'"
                     " weight='bold'>%.1f%%</span>",
                     globalRate);
            gtk_label_set_markup(GTK_LABEL(state->adminGlobalOccupancy),
                                 markup);
        }
    }

    if (state->adminOccupancy != NULL) {
        GtkListStore *occupancyStore =
            tree_store(state, state->adminOccupancy);
        gtk_list_store_clear(occupancyStore);
        for (i = 0; i < static_cast<int>(state->repo.getParkingsPOD().size()); ++i) {
            int occupied =
                state->repo.getParkingsPOD()[i].totalSpots -
                state->repo.getParkingsPOD()[i].availableSpots;
            const char *agentName = "Unassigned";
            char capacityText[32], occupiedText[32], revenueText[32];
            char displayName[PARKY_NAME_LENGTH];
            int j;
            format_display_text(displayName, sizeof(displayName),
                                state->repo.getParkingsPOD()[i].name);
            for (j = 0; j < static_cast<int>(state->repo.getUsersPOD().size()); ++j) {
                if (state->repo.getUsersPOD()[j].role == USER_AGENT &&
                    state->repo.getUsersPOD()[j].assignedParkingId ==
                    state->repo.getParkingsPOD()[i].id) {
                    agentName = state->repo.getUsersPOD()[j].name;
                    break;
                }
            }
            snprintf(occupiedText, sizeof(occupiedText), "%d", occupied);
            snprintf(capacityText, sizeof(capacityText), "%d",
                     state->repo.getParkingsPOD()[i].totalSpots);
            snprintf(revenueText, sizeof(revenueText), "%.2f TND",
                     occupied * 2.0);
            gtk_list_store_append(occupancyStore, &iter);
            gtk_list_store_set(occupancyStore, &iter, 0,
                               displayName, 1,
                               capacityText, 2, occupiedText, 3, revenueText,
                               4, agentName, 5,
                               (i % 2 == 0) ? "#FFFFFF" : "#EEF3F9", -1);
        }
    }

    if (state->adminChart != NULL)
        gtk_widget_queue_draw(state->adminChart);
}


static gboolean on_admin_realtime_tick(gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    int i;
    int isAdmin = 0;

    if (state == NULL || state->activeUserId <= 0 ||
        state->notebook == NULL) {
        if (state != NULL)
            state->adminRefreshTimerId = 0;
        return FALSE;
    }
    for (i = 0; i < static_cast<int>(state->repo.getUsersPOD().size()); ++i) {
        if (state->repo.getUsersPOD()[i].id == state->activeUserId) {
            isAdmin = (state->repo.getUsersPOD()[i].role == USER_ADMIN);
            break;
        }
    }
    if (!isAdmin) {
        state->adminRefreshTimerId = 0;
        return FALSE;
    }
    if (gtk_notebook_get_current_page(GTK_NOTEBOOK(state->notebook)) == 1 &&
        state->repo.load())
        refresh_admin_tables(state);
    return TRUE;
}


void start_admin_realtime_timer(AppContext *state)
{
    stop_admin_realtime_timer(state);
    if (state != NULL) {
        state->adminRefreshTimerId =
            g_timeout_add(2000, on_admin_realtime_tick, state);
    }
}


void stop_admin_realtime_timer(AppContext *state)
{
    if (state != NULL && state->adminRefreshTimerId != 0) {
        g_source_remove(state->adminRefreshTimerId);
        state->adminRefreshTimerId = 0;
    }
}

/* Repopulate the parking dropdown in the Review form with current parking names.
   Called from refresh_citizen_tables() so it stays in sync. */

static void resolve_complaint_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    int complaintId =
        tree_selected_first_id(state, state->adminComplaints);
    (void)widget;
    if (complaintId == 0) {
        show_message(state, GTK_MESSAGE_WARNING, "No complaint selected",
                     "Select a complaint from the list first.");
        return;
    }
    if (state->admin.resolveComplaint(complaintId)) {
        show_message(state, GTK_MESSAGE_INFO, "Complaint resolved",
                     "The selected complaint was resolved.");
        refresh_admin_tables(state);
    } else {
        show_message(state, GTK_MESSAGE_ERROR, "Resolution failed",
                     "The selected complaint could not be resolved.");
    }
}


static void delete_user_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    UserRole role = admin_action_role(widget);
    int userId = tree_selected_first_id(state, admin_user_tree(state, role));
    if (userId == 0) {
        show_message(state, GTK_MESSAGE_WARNING, "No user selected",
                     "Select an account from the list first.");
        return;
    }
    if (confirm_destructive_action(state, "Delete selected user?",
                                   "This action cannot be undone.") &&
        (role == USER_AGENT ? state->admin.deleteAgent(userId) :
                              state->admin.deleteUser(userId))) {
        show_message(state, GTK_MESSAGE_INFO, "User deleted",
                     "The selected user was deleted.");
        refresh_admin_tables(state);
    } else if (userId > 0) {
        show_message(state, GTK_MESSAGE_ERROR, "Deletion failed",
                     "The selected user could not be deleted.");
    }
}


static void delete_parking_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    int parkingId =
        tree_selected_first_id(state, state->adminParkings);
    (void)widget;
    if (parkingId == 0) {
        show_message(state, GTK_MESSAGE_WARNING, "No parking selected",
                     "Select a parking from the list first.");
        return;
    }
    if (confirm_destructive_action(state, "Delete selected parking?",
                                   "This action cannot be undone.") &&
        state->admin.deleteParking(parkingId)) {
        show_message(state, GTK_MESSAGE_INFO, "Parking deleted",
                     "The selected parking was deleted.");
        refresh_admin_tables(state);
    } else {
        show_message(state, GTK_MESSAGE_ERROR, "Deletion failed",
                     "The selected parking could not be deleted.");
    }
}


static int next_id_from_users(const parky::StorageRepository &repo)
{
    int next = 1;
    for (const auto &u : repo.getUsersPOD())
        if (u.id >= next)
            next = u.id + 1;
    return next;
}


static int next_id_from_parkings(const parky::StorageRepository &repo)
{
    int next = 1;
    for (const auto &p : repo.getParkingsPOD())
        if (p.id >= next)
            next = p.id + 1;
    return next;
}


static void admin_add_user_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    UserRole role = admin_action_role(widget);
    const char *name =
        gtk_entry_get_text(GTK_ENTRY(admin_user_name(state, role)));
    const char *email =
        gtk_entry_get_text(GTK_ENTRY(admin_user_email(state, role)));
    const char *password =
        gtk_entry_get_text(GTK_ENTRY(admin_user_password(state, role)));
    User user;
    int active = role == USER_AGENT ?
                 gtk_combo_box_get_active(GTK_COMBO_BOX(
                     state->adminAgentParking)) : 0;
    if (!valid_auth_field(name) || !valid_email(email) ||
        !valid_auth_field(password)) {
        show_message(state, GTK_MESSAGE_ERROR, "Invalid user details",
                     "Enter a valid name, email, and password.");
        return;
    }
    user = User{};
    user.id = next_id_from_users(state->repo);
    snprintf(user.name, sizeof(user.name), "%s", name);
    snprintf(user.email, sizeof(user.email), "%s", email);
    snprintf(user.password, sizeof(user.password), "%s", password);
    user.role = role;
    user.assignedParkingId = active > 0 && active - 1 < static_cast<int>(state->repo.getParkingsPOD().size()) ?
                             state->repo.getParkingsPOD()[active - 1].id : 0;
    if ((role == USER_AGENT ? state->admin.addAgent(parky::User::fromPOD(user)) :
                              state->admin.addUser(parky::User::fromPOD(user)))) {
        show_message(state, GTK_MESSAGE_INFO, "User added",
                     "The selected account was added.");
        refresh_admin_tables(state);
    } else {
        show_message(state, GTK_MESSAGE_ERROR, "User add failed",
                     "PARKY could not add the account.");
    }
}


static void admin_edit_user_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    UserRole role = admin_action_role(widget);
    int id = tree_selected_first_id(state, admin_user_tree(state, role));
    User user;
    int active;
    auto existing = state->admin.getUser(id);
    if (id == 0 || !existing) {
        show_message(state, GTK_MESSAGE_WARNING, "No user selected",
                     "Select an account from the list first.");
        return;
    }
    user = existing->toPOD();
    snprintf(user.name, sizeof(user.name), "%s",
             gtk_entry_get_text(GTK_ENTRY(admin_user_name(state, role))));
    snprintf(user.email, sizeof(user.email), "%s",
             gtk_entry_get_text(GTK_ENTRY(admin_user_email(state, role))));
    snprintf(user.password, sizeof(user.password), "%s",
             gtk_entry_get_text(GTK_ENTRY(admin_user_password(state, role))));
    active = role == USER_AGENT ?
             gtk_combo_box_get_active(GTK_COMBO_BOX(
                 state->adminAgentParking)) : 0;
    user.assignedParkingId = role == USER_AGENT &&
                             active > 0 &&
                             active - 1 < static_cast<int>(state->repo.getParkingsPOD().size()) ?
                             state->repo.getParkingsPOD()[active - 1].id : 0;
    user.role = role;
    active = role == USER_AGENT ?
             state->admin.updateAgent(parky::User::fromPOD(user)) :
             state->admin.updateUser(parky::User::fromPOD(user));
    if (active) {
        show_message(state, GTK_MESSAGE_INFO, "User updated",
                     "The selected account was updated.");
        refresh_admin_tables(state);
    } else {
        show_message(state, GTK_MESSAGE_ERROR, "User update failed",
                     "PARKY could not update the account.");
    }
}


static void admin_assign_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    int agentId = tree_selected_first_id(state, state->adminAgents);
    int active = gtk_combo_box_get_active(GTK_COMBO_BOX(
        state->adminAgentParking));
    (void)widget;
    if (agentId == 0 || active <= 0) {
        show_message(state, GTK_MESSAGE_WARNING, "Assignment incomplete",
                     "Select an agent and a destination parking.");
        return;
    }
    if (state->admin.assignAgent(agentId,
                            state->repo.getParkingsPOD()[active - 1].id)) {
        show_message(state, GTK_MESSAGE_INFO, "Agent assigned",
                     "The selected agent was assigned to the parking.");
        refresh_admin_tables(state);
    } else {
        show_message(state, GTK_MESSAGE_ERROR, "Assignment failed",
                     "Select an agent and assign a valid parking.");
    }
}


static void admin_user_row_selected(GtkTreeSelection *selection,
                                    gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    UserRole role = (UserRole)GPOINTER_TO_INT(
        g_object_get_data(G_OBJECT(selection), "parky-role"));
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *textId = NULL;
    User user;
    int i;

    if (!gtk_tree_selection_get_selected(selection, &model, &iter))
        return;
    gtk_tree_model_get(model, &iter, 0, &textId, -1);
    if (textId == NULL)
        return;
    auto existing = state->admin.getUser(atoi(textId));
    g_free(textId);
    if (!existing)
        return;
    user = existing->toPOD();
    gtk_entry_set_text(GTK_ENTRY(admin_user_name(state, role)), user.name);
    gtk_entry_set_text(GTK_ENTRY(admin_user_email(state, role)), user.email);
    gtk_entry_set_text(GTK_ENTRY(admin_user_password(state, role)),
                       user.password);
    if (role == USER_AGENT) {
        gtk_combo_box_set_active(GTK_COMBO_BOX(state->adminAgentParking), 0);
        for (i = 0; i < static_cast<int>(state->repo.getParkingsPOD().size()); ++i) {
            if (state->repo.getParkingsPOD()[i].id == user.assignedParkingId) {
                gtk_combo_box_set_active(GTK_COMBO_BOX(
                    state->adminAgentParking), i + 1);
                break;
            }
        }
    }
}


static void admin_add_parking_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    Parking parking;
    (void)widget;
    parking = Parking{};
    parking.id = next_id_from_parkings(state->repo);
    snprintf(parking.name, sizeof(parking.name), "%s",
             gtk_entry_get_text(GTK_ENTRY(state->adminParkingName)));
    snprintf(parking.address, sizeof(parking.address), "%s",
             gtk_entry_get_text(GTK_ENTRY(state->adminParkingAddress)));
    parking.totalSpots =
        atoi(gtk_entry_get_text(GTK_ENTRY(state->adminParkingTotal)));
    parking.availableSpots =
        atoi(gtk_entry_get_text(GTK_ENTRY(state->adminParkingAvailable)));
    if (parking.name[0] == '\0' || parking.address[0] == '\0' ||
        parking.totalSpots <= 0 ||
        parking.availableSpots < 0 ||
        parking.availableSpots > parking.totalSpots) {
        show_message(state, GTK_MESSAGE_ERROR, "Invalid parking details",
                     "Enter a name, address, valid total spots, and available spots.");
        return;
    }
    if (state->admin.addParking(parky::Parking::fromPOD(parking))) {
        show_message(state, GTK_MESSAGE_INFO, "Parking added",
                     "The parking was added successfully.");
        refresh_admin_tables(state);
    } else {
        show_message(state, GTK_MESSAGE_ERROR, "Parking add failed",
                     "PARKY could not add the parking.");
    }
}


static void admin_update_parking_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    int id = tree_selected_first_id(state, state->adminParkings);
    Parking parking;
    int i;
    (void)widget;
    if (id == 0) {
        show_message(state, GTK_MESSAGE_WARNING, "No parking selected",
                     "Select a parking to update.");
        return;
    }
    parking = Parking{};
    parking.id = id;
    snprintf(parking.name, sizeof(parking.name), "%s",
             gtk_entry_get_text(GTK_ENTRY(state->adminParkingName)));
    snprintf(parking.address, sizeof(parking.address), "%s",
             gtk_entry_get_text(GTK_ENTRY(state->adminParkingAddress)));
    parking.totalSpots =
        atoi(gtk_entry_get_text(GTK_ENTRY(state->adminParkingTotal)));
    parking.availableSpots =
        atoi(gtk_entry_get_text(GTK_ENTRY(state->adminParkingAvailable)));
    if (parking.name[0] == '\0' || parking.address[0] == '\0' ||
        parking.totalSpots <= 0 ||
        parking.availableSpots < 0 ||
        parking.availableSpots > parking.totalSpots) {
        show_message(state, GTK_MESSAGE_ERROR, "Invalid parking details",
                     "Enter valid parking values.");
        return;
    }
    for (i = 0; i < static_cast<int>(state->repo.getParkingsPOD().size()); ++i) {
        if (state->repo.getParkingsPOD()[i].id == id)
            parking.status = state->repo.getParkingsPOD()[i].status;
    }
    if (state->admin.updateParking(parky::Parking::fromPOD(parking))) {
        show_message(state, GTK_MESSAGE_INFO, "Parking updated",
                     "The selected parking was updated.");
        refresh_admin_tables(state);
    } else {
        show_message(state, GTK_MESSAGE_ERROR, "Parking update failed",
                     "PARKY could not update the parking.");
    }
}


static void admin_parking_row_selected(GtkTreeSelection *selection,
                                       gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *textId = NULL;
    int id;
    int i;
    if (!gtk_tree_selection_get_selected(selection, &model, &iter))
        return;
    gtk_tree_model_get(model, &iter, 0, &textId, -1);
    id = textId != NULL ? atoi(textId) : 0;
    g_free(textId);
    for (i = 0; i < static_cast<int>(state->repo.getParkingsPOD().size()); ++i) {
        if (state->repo.getParkingsPOD()[i].id == id) {
            char number[32];
            gtk_entry_set_text(GTK_ENTRY(state->adminParkingName),
                               state->repo.getParkingsPOD()[i].name);
            gtk_entry_set_text(GTK_ENTRY(state->adminParkingAddress),
                               state->repo.getParkingsPOD()[i].address);
            snprintf(number, sizeof(number), "%d",
                     state->repo.getParkingsPOD()[i].totalSpots);
            gtk_entry_set_text(GTK_ENTRY(state->adminParkingTotal), number);
            snprintf(number, sizeof(number), "%d",
                     state->repo.getParkingsPOD()[i].availableSpots);
            gtk_entry_set_text(GTK_ENTRY(state->adminParkingAvailable), number);
            return;
        }
    }
}


static void admin_complaint_row_selected(GtkTreeSelection *selection,
                                         gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *textId = NULL;
    int id;
    int i;
    if (!gtk_tree_selection_get_selected(selection, &model, &iter))
        return;
    gtk_tree_model_get(model, &iter, 0, &textId, -1);
    id = textId != NULL ? atoi(textId) : 0;
    g_free(textId);
    for (i = 0; i < static_cast<int>(state->repo.getComplaintsPOD().size()); ++i) {
        if (state->repo.getComplaintsPOD()[i].id == id) {
            GtkTextBuffer *buffer =
                gtk_text_view_get_buffer(GTK_TEXT_VIEW(state->adminComplaintDetail));
            char detail[PARKY_TEXT_LENGTH + PARKY_NAME_LENGTH + 64];
            snprintf(detail, sizeof(detail), "Subject: %s\n\n%s",
                     state->repo.getComplaintsPOD()[i].subject,
                     state->repo.getComplaintsPOD()[i].description);
            gtk_text_buffer_set_text(buffer, detail, -1);
            return;
        }
    }
}


static void delete_complaint_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    int id = tree_selected_first_id(state, state->adminComplaints);
    (void)widget;
    if (id == 0) {
        show_message(state, GTK_MESSAGE_WARNING, "No complaint selected",
                     "Select a complaint from the list first.");
        return;
    }
    if (!confirm_destructive_action(state, "Delete selected complaint?",
                                    "This action cannot be undone."))
        return;
    if (state->admin.deleteComplaint(id)) {
        show_message(state, GTK_MESSAGE_INFO, "Complaint deleted",
                     "The selected complaint was deleted.");
        refresh_admin_tables(state);
    }
}


static GtkWidget *make_kpi_pill(const char *caption, GtkWidget **valueLabel,
                                const char *pillColorHex,
                                const char *valueColorHex)
{
    GtkWidget *event = gtk_event_box_new();
    GtkWidget *vbox  = gtk_box_new(GTK_ORIENTATION_VERTICAL, 3);
    GtkWidget *val   = gtk_label_new(NULL);
    GtkWidget *cap   = gtk_label_new(NULL);
    char capMarkup[160];
    char pillName[32];
    char pillCss[128];

    snprintf(pillName, sizeof(pillName), "parky-pill-%d", ++ui_css_widget_counter);
    gtk_widget_set_name(event, pillName);
    /* Rounded 10px corners come from the shared .kpi-tile CSS rule. */
    gtk_style_context_add_class(gtk_widget_get_style_context(event),
                                "kpi-tile");
    snprintf(pillCss, sizeof(pillCss), "#%s { background-color: %s; }",
             pillName, pillColorHex);
    {
        GtkCssProvider *provider = gtk_css_provider_new();
        gtk_css_provider_load_from_data(provider, pillCss, -1, NULL);
        gtk_style_context_add_provider(
            gtk_widget_get_style_context(event),
            GTK_STYLE_PROVIDER(provider),
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
        g_object_unref(provider);
    }
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);

    snprintf(capMarkup, sizeof(capMarkup),
             "<span foreground='white' size='small' weight='bold'>%s</span>",
             caption);
    gtk_label_set_markup(GTK_LABEL(cap), capMarkup);
    gtk_label_set_xalign(GTK_LABEL(cap), 0.5);
    gtk_label_set_yalign(GTK_LABEL(cap), 0.5);

    (void)valueColorHex; /* value markup set dynamically in refresh */
    gtk_label_set_xalign(GTK_LABEL(val), 0.5);
    gtk_label_set_yalign(GTK_LABEL(val), 0.5);

    gtk_box_pack_start(GTK_BOX(vbox), val, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), cap, FALSE, FALSE, 0);
    gtk_container_add(GTK_CONTAINER(event), vbox);

    *valueLabel = val;
    return event;
}


static gboolean draw_occupancy_chart(GtkWidget *widget, cairo_t *cr,
                                     gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    int width = gtk_widget_get_allocated_width(widget);
    int height = gtk_widget_get_allocated_height(widget);
    const double left = 48.0, right = 12.0, top = 30.0, bottom = 32.0;
    double plotW = (double)width - left - right;
    double plotH = (double)height - top - bottom;
    double maxRevenue = 1.0;
    cairo_text_extents_t te;
    int i, n;

    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_paint(cr);
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL,
                           CAIRO_FONT_WEIGHT_NORMAL);
    if (plotW <= 10.0 || plotH <= 10.0)
        return FALSE;

    n = static_cast<int>(state->repo.getParkingsPOD().size());
    if (n <= 0) {
        cairo_set_font_size(cr, 12);
        cairo_set_source_rgb(cr, 0.278, 0.333, 0.412);
        cairo_text_extents(cr, "No parking data to chart.", &te);
        cairo_move_to(cr, (width - te.width) / 2.0,
                      (height + te.height) / 2.0);
        cairo_show_text(cr, "No parking data to chart.");
        return FALSE;
    }
    for (i = 0; i < n; ++i) {
        double revenue = (double)(state->repo.getParkingsPOD()[i].totalSpots -
                                  state->repo.getParkingsPOD()[i].availableSpots) *
                         2.0;
        if (revenue > maxRevenue)
            maxRevenue = revenue;
    }

    /* Horizontal gridlines with percentage labels */
    cairo_set_font_size(cr, 9);
    for (i = 0; i <= 4; ++i) {
        double y = top + plotH - plotH * (double)i / 4.0;
        char label[16];
        cairo_set_source_rgb(cr, 0.886, 0.910, 0.941);
        cairo_set_line_width(cr, 1.0);
        cairo_move_to(cr, left, y);
        cairo_line_to(cr, left + plotW, y);
        cairo_stroke(cr);
        snprintf(label, sizeof(label), "%d%%", i * 25);
        cairo_set_source_rgb(cr, 0.278, 0.333, 0.412);
        cairo_text_extents(cr, label, &te);
        cairo_move_to(cr, left - te.width - 6.0, y + te.height / 2.0);
        cairo_show_text(cr, label);
    }

    /* Grouped bars: occupancy % (emerald) and revenue (navy) */
    {
        double groupW = plotW / (double)n;
        double barW = groupW * 0.30;
        double baseY = top + plotH;

        if (barW > 14.0) barW = 14.0;
        if (barW * 2.0 + 6.0 > groupW)
            barW = (groupW - 6.0) / 2.0;
        if (barW < 1.5) barW = 1.5;

        for (i = 0; i < n; ++i) {
            const Parking *p = &state->repo.getParkingsPOD()[i];
            int occupied = p->totalSpots - p->availableSpots;
            double pct = p->totalSpots > 0 ?
                         ((double)occupied / (double)p->totalSpots) * 100.0 :
                         0.0;
            double revenue = (double)occupied * 2.0;
            double x0 = left + (double)i * groupW +
                        (groupW - (barW * 2.0 + 6.0)) / 2.0;
            double pctH = plotH * pct / 100.0;
            double revH = plotH * revenue / maxRevenue;
            char displayName[PARKY_NAME_LENGTH];
            char valueText[32];

            if (x0 < left)
                x0 = left;
            cairo_set_source_rgb(cr, 0.063, 0.725, 0.506);
            cairo_rectangle(cr, x0, baseY - pctH, barW, pctH);
            cairo_fill(cr);
            cairo_set_source_rgb(cr, 0.106, 0.165, 0.290);
            cairo_rectangle(cr, x0 + barW + 6.0, baseY - revH, barW, revH);
            cairo_fill(cr);

            cairo_set_font_size(cr, 9);
            if (n <= 10) {
                /* Value labels only when bars stay readable */
                cairo_set_source_rgb(cr, 0.278, 0.333, 0.412);
                snprintf(valueText, sizeof(valueText), "%.0f%%", pct);
                cairo_text_extents(cr, valueText, &te);
                cairo_move_to(cr, x0 + (barW - te.width) / 2.0,
                              baseY - pctH - 3.0);
                cairo_show_text(cr, valueText);
                snprintf(valueText, sizeof(valueText), "%.0f", revenue);
                cairo_text_extents(cr, valueText, &te);
                cairo_move_to(cr, x0 + barW + 6.0 + (barW - te.width) / 2.0,
                              baseY - revH - 3.0);
                cairo_show_text(cr, valueText);
            }

            format_display_text(displayName, sizeof(displayName), p->name);
            if (std::char_traits<char>::length(displayName) > 14) {
                parky::safeCopy(displayName + 11, sizeof(displayName) - 11, "...");
            }
            cairo_text_extents(cr, displayName, &te);
            cairo_move_to(cr,
                          left + (double)i * groupW +
                          (groupW - te.width) / 2.0,
                          baseY + te.height + 6.0);
            cairo_show_text(cr, displayName);
        }
        /* Baseline axis */
        cairo_set_source_rgb(cr, 0.475, 0.545, 0.573);
        cairo_set_line_width(cr, 1.0);
        cairo_move_to(cr, left, baseY);
        cairo_line_to(cr, left + plotW, baseY);
        cairo_stroke(cr);
    }

    /* Legend */
    {
        double lx = left;
        double ly = 12.0;
        cairo_set_font_size(cr, 10);
        cairo_set_source_rgb(cr, 0.063, 0.725, 0.506);
        cairo_rectangle(cr, lx, ly - 8.0, 10.0, 10.0);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.278, 0.333, 0.412);
        cairo_move_to(cr, lx + 14.0, ly);
        cairo_show_text(cr, "Occupancy %");
        cairo_text_extents(cr, "Occupancy %", &te);
        lx += 14.0 + te.width + 18.0;
        cairo_set_source_rgb(cr, 0.106, 0.165, 0.290);
        cairo_rectangle(cr, lx, ly - 8.0, 10.0, 10.0);
        cairo_fill(cr);
        cairo_set_source_rgb(cr, 0.278, 0.333, 0.412);
        cairo_move_to(cr, lx + 14.0, ly);
        cairo_show_text(cr, "Revenue (TND)");
    }
    return FALSE;
}

/* Writes one text field wrapped in double quotes, doubling any embedded
   quotes so the value stays a single valid CSV field. */

static void write_csv_field(FILE *fp, const char *text)
{
    fputc('"', fp);
    for (; *text != '\0'; ++text) {
        if (*text == '"')
            fputc('"', fp);
        fputc(*text, fp);
    }
    fputc('"', fp);
}


static void export_csv_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    GtkWidget *dialog;
    gchar *filename = NULL;
    FILE *fp;
    int i;
    (void)widget;

    dialog = gtk_file_chooser_dialog_new(
        "Export Occupancy Report (CSV)",
        GTK_WINDOW(ui_main_window),
        GTK_FILE_CHOOSER_ACTION_SAVE,
        "Cancel", GTK_RESPONSE_CANCEL,
        "Save", GTK_RESPONSE_ACCEPT,
        NULL);
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);
    gtk_file_chooser_set_do_overwrite_confirmation(
        GTK_FILE_CHOOSER(dialog), TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog),
                                      "parky_occupancy_report.csv");
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT)
        filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
    gtk_widget_destroy(dialog);
    if (filename == NULL)
        return;

    fp = fopen(filename, "w");
    if (fp == NULL) {
        show_dialog(NULL, GTK_MESSAGE_ERROR, "Export failed",
                    "PARKY could not write the CSV report file.");
        g_free(filename);
        return;
    }
    fprintf(fp, "Name,Zone,Capacity,Occupied,Available,"
                "Occupancy %%,Hourly Rate (TND),Revenue (TND),"
                "Assigned Agent\n");
    for (i = 0; i < static_cast<int>(state->repo.getParkingsPOD().size()); ++i) {
        const Parking *p = &state->repo.getParkingsPOD()[i];
        const char *agentName = "Unassigned";
        int occupied = p->totalSpots - p->availableSpots;
        double rate = p->totalSpots > 0 ?
                      ((double)occupied / (double)p->totalSpots) * 100.0 : 0.0;
        int j;
        for (j = 0; j < static_cast<int>(state->repo.getUsersPOD().size()); ++j) {
            if (state->repo.getUsersPOD()[j].role == USER_AGENT &&
                state->repo.getUsersPOD()[j].assignedParkingId == p->id) {
                agentName = state->repo.getUsersPOD()[j].name;
                break;
            }
        }
        write_csv_field(fp, p->name);
        fputc(',', fp);
        write_csv_field(fp, p->address);
        fprintf(fp, ",%d,%d,%d,%.1f,%.2f,%.2f,", p->totalSpots, occupied,
                p->availableSpots, rate, 2.0, occupied * 2.0);
        write_csv_field(fp, agentName);
        fputc('\n', fp);
    }
    fclose(fp);
    show_dialog(NULL, GTK_MESSAGE_INFO, "Report exported",
                "The occupancy report was saved as a CSV file.");
    g_free(filename);
}

/* ---------------------------------------------------------------------
   Citizen printable HTML receipt export
   --------------------------------------------------------------------- */


GtkWidget *admin_view(AppContext *state)
{
    /* ---- outer shell ---- */
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *heroBar;                     /* KPI hero bar */
    GtkWidget *heroBarInner;
    GtkWidget *tabs = gtk_notebook_new();
    GtkWidget *tabLabel;

    /* ---- KPI pill widgets ---- */
    GtkWidget *kpiRow;

    /* ---- Overview tab ---- */
    GtkWidget *overview = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *overviewInner;
    GtkWidget *overviewEvent;
    GtkWidget *occupancyHeader = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *occupancyTitle  = gtk_label_new(NULL);
    GtkListStore *occupancyStore;
    GtkWidget *occupancyCard;
    const char *occupancyTitles[] = {
        "Parking", "Capacity", "Occupied", "Revenue (TND)", "Agent"
    };

    /* ---- per-tab panes ---- */
    GtkWidget *usersTab      = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *agentsTab     = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *parkingsTab   = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *complaintsTab = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);

    GtkWidget *usersPanelBox, *agentsPanelBox, *parkingPanelBox,
              *complaintPanelBox;
    GtkWidget *usersPanelCard, *agentsPanelCard, *parkingPanelCard,
              *complaintPanelCard;

    GtkListStore *store;
    GtkWidget *tree;
    GtkTreeSelection *selection;

    /* Shared parking combo for Agents tab */
    GtkWidget *parkingCombo = gtk_combo_box_text_new();

    /* Action buttons */
    GtkWidget *addUser, *editUser, *deleteUser;
    GtkWidget *addAgent, *editAgent, *deleteAgent, *assignAgent;
    GtkWidget *addParking, *updateParking, *deleteParking;
    GtkWidget *resolveComplaint, *deleteComplaint;
    GtkWidget *detailScroller;

    const char *userTitles[]    = {"ID", "Username", "Email"};
    const char *agentTitles[]   = {"ID", "Username", "Email",
                                   "Assigned Parking"};
    const char *parkingTitles[] = {"ID", "Name", "Address/Zone",
                                   "Total Spots", "Available",
                                   "Price/Hr", "Agent"};
    const char *complaintTitles[] = {"ID", "From", "Subject", "Status"};

    int i;

    gtk_container_set_border_width(GTK_CONTAINER(root), 0);

    /* ================================================================
       1. DASHBOARD HEADER  (#1B2A4A)
       ================================================================ */
    gtk_box_pack_start(GTK_BOX(root),
                       make_dashboard_header(state, "ADMIN"),
                       FALSE, FALSE, 0);

    /* ================================================================
       2. SYSTEM OVERVIEW HERO BAR — KPI pills on slate background
       ================================================================ */
    state->adminTotalUsers         = gtk_label_new(NULL);
    state->adminTotalParkings      = gtk_label_new(NULL);
    state->adminParkingAgents      = gtk_label_new(NULL);
    state->adminPendingComplaints  = gtk_label_new(NULL);
    state->adminGlobalOccupancy    = gtk_label_new(NULL);

    kpiRow = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_set_homogeneous(GTK_BOX(kpiRow), TRUE);
    {
        /* pill colours: Total Users=blue, Parkings=indigo,
           Agents=teal, Complaints=amber-red, Occupancy=emerald */
        const char *pillColors[5] = {
            "#1F5FBF", "#4B3FA0", "#1A6B5C",
            "#B33A3A", "#287A4D"
        };
        const char *pillCaptions[5] = {
            "Total Users", "Total Parkings", "Parking Agents",
            "Pending Complaints", "Occupancy Rate"
        };
        GtkWidget *pillWidgets[5];
        pillWidgets[0] = make_kpi_pill(pillCaptions[0],
                             &state->adminTotalUsers,
                             pillColors[0], "#FFFFFF");
        pillWidgets[1] = make_kpi_pill(pillCaptions[1],
                             &state->adminTotalParkings,
                             pillColors[1], "#FFFFFF");
        pillWidgets[2] = make_kpi_pill(pillCaptions[2],
                             &state->adminParkingAgents,
                             pillColors[2], "#FFFFFF");
        pillWidgets[3] = make_kpi_pill(pillCaptions[3],
                             &state->adminPendingComplaints,
                             pillColors[3], "#FFFFFF");
        pillWidgets[4] = make_kpi_pill(pillCaptions[4],
                             &state->adminGlobalOccupancy,
                             pillColors[4], "#FFFFFF");
        for (i = 0; i < 5; ++i)
            gtk_box_pack_start(GTK_BOX(kpiRow), pillWidgets[i],
                               TRUE, TRUE, 0);
    }

    heroBarInner = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_set_border_width(GTK_CONTAINER(heroBarInner), 8);
    gtk_box_pack_start(GTK_BOX(heroBarInner), kpiRow, FALSE, FALSE, 0);

    heroBar = gtk_event_box_new();
    gtk_widget_set_name(heroBar, "parky-slate");
    gtk_container_add(GTK_CONTAINER(heroBar), heroBarInner);
    gtk_box_pack_start(GTK_BOX(root), heroBar, FALSE, FALSE, 0);

    /* ================================================================
       3. NOTEBOOK with icon+text tabs (gtk_widget_show_all on labels)
       ================================================================ */
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(tabs), TRUE);
    gtk_container_set_border_width(GTK_CONTAINER(tabs), 4);

    /* -- Overview & Stats tab -- */
    overviewEvent = gtk_event_box_new();
    gtk_widget_set_name(overviewEvent, "parky-slate");
    overviewInner = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(overviewInner), 10);

    gtk_label_set_markup(GTK_LABEL(occupancyTitle),
                         "<span foreground='#1B2A4A' size='large'"
                         " weight='bold'>"
                         "Parking Occupancy &amp; Revenue Summary"
                         "</span>");
    gtk_label_set_xalign(GTK_LABEL(occupancyTitle), 0.0);
    gtk_label_set_yalign(GTK_LABEL(occupancyTitle), 0.5);
    gtk_box_pack_start(GTK_BOX(occupancyHeader), occupancyTitle,
                       TRUE, TRUE, 0);
    {
        GtkWidget *exportBtn = make_icon_action_button(
            "document-save-symbolic", "Export occupancy report (CSV)",
            "#1F5FBF", "#174AA0", "#FFFFFF");
        gtk_widget_set_size_request(exportBtn, 36, 36);
        g_signal_connect(exportBtn, "clicked",
                         G_CALLBACK(export_csv_clicked), state);
        gtk_box_pack_start(GTK_BOX(occupancyHeader), exportBtn,
                           FALSE, FALSE, 0);
    }

    occupancyCard = make_tree_view("Occupancy Summary", &occupancyStore,
                                   occupancyTitles, 5);
    state->adminOccupancy = occupancyCard;
    gtk_widget_set_size_request(occupancyCard, -1, 220);

    state->adminChart = gtk_drawing_area_new();
    gtk_widget_set_size_request(state->adminChart, -1, 170);
    g_signal_connect(state->adminChart, "draw",
                     G_CALLBACK(draw_occupancy_chart), state);

    gtk_box_pack_start(GTK_BOX(overviewInner), occupancyHeader,
                       FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(overviewInner), occupancyCard,
                       TRUE, TRUE, 4);
    gtk_box_pack_start(GTK_BOX(overviewInner),
                       make_white_card(-1, state->adminChart),
                       FALSE, FALSE, 4);
    gtk_container_add(GTK_CONTAINER(overviewEvent), overviewInner);
    gtk_container_add(GTK_CONTAINER(overview), overviewEvent);

    tabLabel = make_stock_tab("Overview & Stats", "go-home-symbolic");
    gtk_widget_show_all(tabLabel);
    gtk_notebook_append_page(GTK_NOTEBOOK(tabs), overview, tabLabel);

    /* ================================================================
       4a. USERS TAB (Citizens only)
       ================================================================ */
    gtk_container_set_border_width(GTK_CONTAINER(usersTab), 8);

    state->adminUsers = make_tree_view("Citizens", &store, userTitles, 3);
    gtk_widget_set_size_request(state->adminUsers, -1, 400);
    gtk_box_pack_start(GTK_BOX(usersTab), state->adminUsers,
                       TRUE, TRUE, 0);

    /* right-hand management panel */
    usersPanelBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(usersPanelBox), 12);
    {
        GtkWidget *panelTitle = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(panelTitle),
            "<span foreground='#1B2A4A' size='large' weight='bold'>"
            "Citizen Management</span>");
        gtk_label_set_xalign(GTK_LABEL(panelTitle), 0.0);
        gtk_label_set_yalign(GTK_LABEL(panelTitle), 0.5);
        gtk_box_pack_start(GTK_BOX(usersPanelBox), panelTitle,
                           FALSE, FALSE, 2);
    }
    gtk_box_pack_start(GTK_BOX(usersPanelBox),
                       admin_panel_entry_row("avatar-default-symbolic",
                                             "Username",
                                             &state->adminCitizenName),
                       FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(usersPanelBox),
                       admin_panel_entry_row("mail-unread-symbolic", "Email",
                                             &state->adminCitizenEmail),
                       FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(usersPanelBox),
                       admin_panel_entry_row("dialog-password-symbolic",
                                             "Password",
                                             &state->adminCitizenPassword),
                       FALSE, FALSE, 2);

addUser    = make_icon_action_button("list-add-symbolic",
                                           "Add new citizen",
                                           "#287A4D", "#1A5C38", "#FFFFFF");
    editUser   = make_icon_action_button("document-edit-symbolic",
                                           "Edit selected citizen",
                                           "#1F5FBF", "#174AA0", "#FFFFFF");
    deleteUser = make_icon_action_button("edit-delete-symbolic",
                                           "Delete selected citizen",
                                           "#B33A3A", "#8B2929", "#FFFFFF");
    gtk_widget_set_size_request(addUser, 48, 36);
    gtk_widget_set_size_request(editUser, 48, 36);
    gtk_widget_set_size_request(deleteUser, 48, 36);

    {
        GtkWidget *actionsRow   = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_box_pack_start(GTK_BOX(actionsRow), addUser,    FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(actionsRow), editUser,   FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(actionsRow), deleteUser, FALSE, FALSE, 0);
        gtk_widget_set_halign(actionsRow, GTK_ALIGN_CENTER);
        gtk_box_pack_start(GTK_BOX(usersPanelBox), actionsRow,
                           FALSE, FALSE, 6);
    }

    usersPanelCard = make_admin_panel_card(usersPanelBox, 280);
    gtk_box_pack_start(GTK_BOX(usersTab), usersPanelCard, FALSE, FALSE, 0);

    tabLabel = make_stock_tab("Users", "avatar-default-symbolic");
    gtk_widget_show_all(tabLabel);
    gtk_notebook_append_page(GTK_NOTEBOOK(tabs), usersTab, tabLabel);

    set_admin_action_role(addUser,    USER_CITIZEN);
    set_admin_action_role(editUser,   USER_CITIZEN);
    set_admin_action_role(deleteUser, USER_CITIZEN);
    g_signal_connect(addUser,    "clicked",
                     G_CALLBACK(admin_add_user_clicked),  state);
    g_signal_connect(editUser,   "clicked",
                     G_CALLBACK(admin_edit_user_clicked), state);
    g_signal_connect(deleteUser, "clicked",
                     G_CALLBACK(delete_user_clicked),     state);
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(
        gtk_bin_get_child(GTK_BIN(gtk_bin_get_child(GTK_BIN(
            state->adminUsers))))));
    g_object_set_data(G_OBJECT(selection), "parky-role",
                      GINT_TO_POINTER(USER_CITIZEN));
    g_signal_connect(selection, "changed",
                     G_CALLBACK(admin_user_row_selected), state);

    /* ================================================================
       4b. AGENTS TAB (with Assigned Parking dropdown)
       ================================================================ */
    gtk_container_set_border_width(GTK_CONTAINER(agentsTab), 8);

    state->adminAgents = make_tree_view("Parking Agents", &store,
                                        agentTitles, 4);
    gtk_widget_set_size_request(state->adminAgents, -1, 400);
    gtk_box_pack_start(GTK_BOX(agentsTab), state->adminAgents,
                       TRUE, TRUE, 0);

    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(parkingCombo), "Unassigned");
    for (i = 0; i < static_cast<int>(state->repo.getParkingsPOD().size()); ++i) {
        char displayName[PARKY_NAME_LENGTH];
        format_display_text(displayName, sizeof(displayName),
                            state->repo.getParkingsPOD()[i].name);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(parkingCombo),
                                  displayName);
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(parkingCombo), 0);
    state->adminAgentParking = parkingCombo;

    agentsPanelBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(agentsPanelBox), 12);
    {
        GtkWidget *panelTitle = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(panelTitle),
            "<span foreground='#1B2A4A' size='large' weight='bold'>"
            "Agent Management</span>");
        gtk_label_set_xalign(GTK_LABEL(panelTitle), 0.0);
        gtk_label_set_yalign(GTK_LABEL(panelTitle), 0.5);
        gtk_box_pack_start(GTK_BOX(agentsPanelBox), panelTitle,
                           FALSE, FALSE, 2);
    }
    gtk_box_pack_start(GTK_BOX(agentsPanelBox),
                       admin_panel_entry_row("avatar-default-symbolic",
                                             "Username",
                                             &state->adminAgentName),
                       FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(agentsPanelBox),
                       admin_panel_entry_row("mail-unread-symbolic", "Email",
                                             &state->adminAgentEmail),
                       FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(agentsPanelBox),
                       admin_panel_entry_row("dialog-password-symbolic",
                                             "Password",
                                             &state->adminAgentPassword),
                       FALSE, FALSE, 2);
    {
        GtkWidget *assignLbl = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(assignLbl),
            "<span foreground='#475569' size='small'"
            " weight='bold'>Assigned Parking</span>");
        gtk_label_set_xalign(GTK_LABEL(assignLbl), 0.0);
        gtk_label_set_yalign(GTK_LABEL(assignLbl), 0.5);
        gtk_box_pack_start(GTK_BOX(agentsPanelBox), assignLbl,
                           FALSE, FALSE, 2);
    }
    gtk_box_pack_start(GTK_BOX(agentsPanelBox), parkingCombo,
                       FALSE, FALSE, 2);

addAgent    = make_icon_action_button("list-add-symbolic",
                                            "Add new parking agent",
                                            "#287A4D", "#1A5C38", "#FFFFFF");
    editAgent   = make_icon_action_button("document-edit-symbolic",
                                            "Edit selected agent",
                                            "#1F5FBF", "#174AA0", "#FFFFFF");
    deleteAgent = make_icon_action_button("edit-delete-symbolic",
                                            "Delete selected agent",
                                            "#B33A3A", "#8B2929", "#FFFFFF");
    assignAgent = make_icon_action_button("emblem-ok-symbolic",
                                            "Assign selected agent to parking",
                                            "#F2A900", "#D97706", "#1B2A4A");
    gtk_widget_set_size_request(addAgent, 48, 36);
    gtk_widget_set_size_request(editAgent, 48, 36);
    gtk_widget_set_size_request(deleteAgent, 48, 36);
    gtk_widget_set_size_request(assignAgent, 48, 36);

    {
        GtkWidget *actionsRow   = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_box_pack_start(GTK_BOX(actionsRow), addAgent,    FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(actionsRow), editAgent,   FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(actionsRow), deleteAgent, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(actionsRow), assignAgent, FALSE, FALSE, 0);
        gtk_widget_set_halign(actionsRow, GTK_ALIGN_CENTER);
        gtk_box_pack_start(GTK_BOX(agentsPanelBox), actionsRow,
                           FALSE, FALSE, 6);
    }

    agentsPanelCard = make_admin_panel_card(agentsPanelBox, 280);
    gtk_box_pack_start(GTK_BOX(agentsTab), agentsPanelCard, FALSE, FALSE, 0);

    tabLabel = make_stock_tab("Agents", "system-run-symbolic");
    gtk_widget_show_all(tabLabel);
    gtk_notebook_append_page(GTK_NOTEBOOK(tabs), agentsTab, tabLabel);

    set_admin_action_role(addAgent,    USER_AGENT);
    set_admin_action_role(editAgent,   USER_AGENT);
    set_admin_action_role(deleteAgent, USER_AGENT);
    set_admin_action_role(assignAgent, USER_AGENT);
    g_signal_connect(addAgent,    "clicked",
                     G_CALLBACK(admin_add_user_clicked),  state);
    g_signal_connect(editAgent,   "clicked",
                     G_CALLBACK(admin_edit_user_clicked), state);
    g_signal_connect(deleteAgent, "clicked",
                     G_CALLBACK(delete_user_clicked),     state);
    g_signal_connect(assignAgent, "clicked",
                     G_CALLBACK(admin_assign_clicked),    state);
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(
        gtk_bin_get_child(GTK_BIN(gtk_bin_get_child(GTK_BIN(
            state->adminAgents))))));
    g_object_set_data(G_OBJECT(selection), "parky-role",
                      GINT_TO_POINTER(USER_AGENT));
    g_signal_connect(selection, "changed",
                     G_CALLBACK(admin_user_row_selected), state);

    /* ================================================================
       4c. PARKINGS TAB
       ================================================================ */
    gtk_container_set_border_width(GTK_CONTAINER(parkingsTab), 8);

    state->adminParkings = make_tree_view("Parkings", &store,
                                          parkingTitles, 7);
    gtk_widget_set_size_request(state->adminParkings, -1, 400);
    gtk_box_pack_start(GTK_BOX(parkingsTab), state->adminParkings,
                       TRUE, TRUE, 0);

    parkingPanelBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(parkingPanelBox), 12);
    {
        GtkWidget *panelTitle = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(panelTitle),
            "<span foreground='#1B2A4A' size='large' weight='bold'>"
            "Parking Management</span>");
        gtk_label_set_xalign(GTK_LABEL(panelTitle), 0.0);
        gtk_label_set_yalign(GTK_LABEL(panelTitle), 0.5);
        gtk_box_pack_start(GTK_BOX(parkingPanelBox), panelTitle,
                           FALSE, FALSE, 2);
    }
    gtk_box_pack_start(GTK_BOX(parkingPanelBox),
                       admin_panel_entry_row("text-x-generic-symbolic", "Name",
                                             &state->adminParkingName),
                       FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(parkingPanelBox),
                       admin_panel_entry_row("system-search-symbolic",
                                             "Address/Zone",
                                             &state->adminParkingAddress),
                       FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(parkingPanelBox),
                       admin_panel_entry_row("view-list-symbolic", "Total Spots",
                                             &state->adminParkingTotal),
                       FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(parkingPanelBox),
                       admin_panel_entry_row("emblem-ok-symbolic", "Available",
                                             &state->adminParkingAvailable),
                       FALSE, FALSE, 2);

addParking    = make_icon_action_button("list-add-symbolic",
                                               "Add new parking",
                                               "#287A4D", "#1A5C38", "#FFFFFF");
    updateParking = make_icon_action_button("document-edit-symbolic",
                                               "Update selected parking",
                                               "#1F5FBF", "#174AA0", "#FFFFFF");
    deleteParking = make_icon_action_button("edit-delete-symbolic",
                                               "Delete selected parking",
                                               "#B33A3A", "#8B2929", "#FFFFFF");
    gtk_widget_set_size_request(addParking, 48, 36);
    gtk_widget_set_size_request(updateParking, 48, 36);
    gtk_widget_set_size_request(deleteParking, 48, 36);

    {
        GtkWidget *actionsRow   = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_box_pack_start(GTK_BOX(actionsRow), addParking,    FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(actionsRow), updateParking, FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(actionsRow), deleteParking, FALSE, FALSE, 0);
        gtk_widget_set_halign(actionsRow, GTK_ALIGN_CENTER);
        gtk_box_pack_start(GTK_BOX(parkingPanelBox), actionsRow,
                           FALSE, FALSE, 6);
    }

    parkingPanelCard = make_admin_panel_card(parkingPanelBox, 280);
    gtk_box_pack_start(GTK_BOX(parkingsTab), parkingPanelCard,
                       FALSE, FALSE, 0);

    tabLabel = make_stock_tab("Parkings", "folder-symbolic");
    gtk_widget_show_all(tabLabel);
    gtk_notebook_append_page(GTK_NOTEBOOK(tabs), parkingsTab, tabLabel);

    g_signal_connect(addParking,    "clicked",
                     G_CALLBACK(admin_add_parking_clicked),    state);
    g_signal_connect(updateParking, "clicked",
                     G_CALLBACK(admin_update_parking_clicked), state);
    g_signal_connect(deleteParking, "clicked",
                     G_CALLBACK(delete_parking_clicked),       state);
    tree = gtk_bin_get_child(GTK_BIN(
               gtk_bin_get_child(GTK_BIN(state->adminParkings))));
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    g_signal_connect(selection, "changed",
                     G_CALLBACK(admin_parking_row_selected), state);

    /* ================================================================
       4d. COMPLAINTS TAB
       ================================================================ */
    gtk_container_set_border_width(GTK_CONTAINER(complaintsTab), 8);

    state->adminComplaints = make_tree_view("Complaints", &store,
                                            complaintTitles, 4);
    gtk_widget_set_size_request(state->adminComplaints, -1, 400);
    gtk_box_pack_start(GTK_BOX(complaintsTab), state->adminComplaints,
                       TRUE, TRUE, 0);

    complaintPanelBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_container_set_border_width(GTK_CONTAINER(complaintPanelBox), 12);
    {
        GtkWidget *panelTitle = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(panelTitle),
            "<span foreground='#1B2A4A' size='large' weight='bold'>"
            "Complaint Details</span>");
        gtk_label_set_xalign(GTK_LABEL(panelTitle), 0.0);
        gtk_label_set_yalign(GTK_LABEL(panelTitle), 0.5);
        gtk_box_pack_start(GTK_BOX(complaintPanelBox), panelTitle,
                           FALSE, FALSE, 2);
    }
    detailScroller = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(detailScroller),
                                   GTK_POLICY_AUTOMATIC,
                                   GTK_POLICY_AUTOMATIC);
    state->adminComplaintDetail = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(
        GTK_TEXT_VIEW(state->adminComplaintDetail), GTK_WRAP_WORD);
    gtk_text_view_set_editable(
        GTK_TEXT_VIEW(state->adminComplaintDetail), FALSE);
    gtk_widget_set_size_request(detailScroller, -1, 240);
    gtk_container_add(GTK_CONTAINER(detailScroller),
                      state->adminComplaintDetail);
    gtk_box_pack_start(GTK_BOX(complaintPanelBox), detailScroller,
                       TRUE, TRUE, 4);

    resolveComplaint = make_icon_action_button(
        "emblem-ok-symbolic", "Resolve selected complaint",
        "#287A4D", "#1A5C38", "#FFFFFF");
    deleteComplaint  = make_icon_action_button(
        "edit-delete-symbolic", "Delete selected complaint",
        "#B33A3A", "#8B2929", "#FFFFFF");
    gtk_widget_set_size_request(resolveComplaint, 48, 36);
    gtk_widget_set_size_request(deleteComplaint, 48, 36);

    {
        GtkWidget *actionsRow   = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_box_pack_start(GTK_BOX(actionsRow), resolveComplaint,
                           FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(actionsRow), deleteComplaint,
                           FALSE, FALSE, 0);
        gtk_widget_set_halign(actionsRow, GTK_ALIGN_CENTER);
        gtk_box_pack_start(GTK_BOX(complaintPanelBox), actionsRow,
                           FALSE, FALSE, 6);
    }

    complaintPanelCard = make_admin_panel_card(complaintPanelBox, 280);
    gtk_box_pack_start(GTK_BOX(complaintsTab), complaintPanelCard,
                       FALSE, FALSE, 0);

    tabLabel = make_stock_tab("Complaints", "dialog-warning-symbolic");
    gtk_widget_show_all(tabLabel);
    gtk_notebook_append_page(GTK_NOTEBOOK(tabs), complaintsTab, tabLabel);

    g_signal_connect(resolveComplaint, "clicked",
                     G_CALLBACK(resolve_complaint_clicked), state);
    g_signal_connect(deleteComplaint,  "clicked",
                     G_CALLBACK(delete_complaint_clicked),  state);
    tree = gtk_bin_get_child(GTK_BIN(
               gtk_bin_get_child(GTK_BIN(state->adminComplaints))));
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    g_signal_connect(selection, "changed",
                     G_CALLBACK(admin_complaint_row_selected), state);

    /* ================================================================
       5. Pack notebook and populate tables
       ================================================================ */
    gtk_box_pack_start(GTK_BOX(root), tabs, TRUE, TRUE, 0);
    refresh_admin_tables(state);
    return root;
}

