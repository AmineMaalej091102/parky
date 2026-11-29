/* ui_agent.c - PARKY agent dashboard: assigned-parking hero with live spot
 * counters, reservation approval, services management, and 2s live polling. */
#include "ui_internal.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static GtkWidget *make_agent_button(const char *labelText, const char *stock,
                                    const char *bgHex, const char *prelightHex,
                                    const char *fgHex, int width, int height)
{
    GtkWidget *button = gtk_button_new();
    GtkWidget *content = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *icon = gtk_image_new_from_icon_name(stock, GTK_ICON_SIZE_BUTTON);
    GtkWidget *label = gtk_label_new(NULL);
    gchar *escaped = g_markup_escape_text(labelText, -1);
    char markup[160];

    snprintf(markup, sizeof(markup), "<span weight='bold'>%s</span>", escaped);
    g_free(escaped);
    gtk_label_set_markup(GTK_LABEL(label), markup);
    gtk_box_pack_start(GTK_BOX(content), icon, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(content), label, FALSE, FALSE, 0);
    gtk_widget_set_halign(content, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(content, GTK_ALIGN_CENTER);
    gtk_container_add(GTK_CONTAINER(button), content);
    gtk_widget_set_size_request(button, width, height);
    style_action_button(button, bgHex, prelightHex, fgHex);
    return button;
}


static GtkWidget *agent_entry_row(const char *iconStock,
                                  const char *placeholder,
                                  GtkWidget **entry)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *icon = gtk_image_new_from_icon_name(
        iconStock, GTK_ICON_SIZE_BUTTON);
    GtkWidget *text = gtk_entry_new();

    gtk_widget_set_size_request(icon, 20, 20);
    gtk_widget_set_size_request(text, -1, 34);
    gtk_entry_set_alignment(GTK_ENTRY(text), 0.0);
    gtk_box_pack_start(GTK_BOX(box), icon, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), text, TRUE, TRUE, 0);
    gtk_entry_set_placeholder_text(GTK_ENTRY(text), placeholder);
    *entry = text;
    return box;
}


static Parking *find_agent_parking(UiState *state)
{
    int i;
    int parkingId = 0;

    for (i = 0; i < state->data->userCount; ++i) {
        if (state->data->users[i].id == state->activeUserId) {
            parkingId = state->data->users[i].assignedParkingId;
            break;
        }
    }
    if (parkingId <= 0)
        return NULL;
    for (i = 0; i < state->data->parkingCount; ++i) {
        if (state->data->parkings[i].id == parkingId)
            return &state->data->parkings[i];
    }
    return NULL;
}


static int next_id_from_services(const ParkyData *data)
{
    int i, next = 1;
    for (i = 0; i < data->serviceCount; ++i) {
        if (data->services[i].id >= next)
            next = data->services[i].id + 1;
    }
    return next;
}


static void refresh_agent_hero(UiState *state)
{
    Parking *parking = find_agent_parking(state);
    char markup[512];

    if (state->agentParkingHeroTitle == NULL)
        return;

    if (parking != NULL) {
        char displayName[PARKY_NAME_LENGTH];
        char displayZone[PARKY_TEXT_LENGTH];
        gchar *escapedName;
        gchar *escapedZone;
        int occupied = parking->totalSpots - parking->availableSpots;
        if (occupied < 0)
            occupied = 0;

        format_display_text(displayName, sizeof(displayName), parking->name);
        format_display_text(displayZone, sizeof(displayZone), parking->address);
        escapedName = g_markup_escape_text(displayName, -1);
        escapedZone = g_markup_escape_text(displayZone, -1);
        snprintf(markup, sizeof(markup),
                 "<span foreground='#1B2A4A' size='x-large' weight='bold'>%s</span>\n"
                 "<span foreground='#475569' size='medium'>Zone: %s</span>",
                 escapedName, escapedZone);
        g_free(escapedName);
        g_free(escapedZone);
        gtk_label_set_markup(GTK_LABEL(state->agentParkingHeroTitle), markup);

        gtk_label_set_markup(GTK_LABEL(state->agentParkingRate),
            "<span foreground='#1F5FBF' size='medium' weight='bold'>"
            "Hourly Rate: 2.00 TND/hr</span>");

        snprintf(markup, sizeof(markup),
                 "<span foreground='#10B981' size='xx-large' weight='bold'>%d</span>",
                 parking->availableSpots);
        gtk_label_set_markup(GTK_LABEL(state->agentSpotsAvailable), markup);

        snprintf(markup, sizeof(markup),
                 "<span foreground='#EF4444' size='xx-large' weight='bold'>%d</span>",
                 occupied);
        gtk_label_set_markup(GTK_LABEL(state->agentSpotsOccupied), markup);

        snprintf(markup, sizeof(markup),
                 "<span foreground='#1B2A4A' size='xx-large' weight='bold'>%d</span>",
                 parking->totalSpots);
        gtk_label_set_markup(GTK_LABEL(state->agentSpotsTotal), markup);

        gtk_widget_set_sensitive(state->agentSpotPlusBtn, TRUE);
        gtk_widget_set_sensitive(state->agentSpotMinusBtn, TRUE);
    } else {
        gtk_label_set_markup(GTK_LABEL(state->agentParkingHeroTitle),
            "<span foreground='#EF4444' size='x-large' weight='bold'>"
            "No Assigned Parking</span>\n"
            "<span foreground='#475569' size='medium'>"
            "Ask an administrator to assign a parking lot.</span>");
        gtk_label_set_markup(GTK_LABEL(state->agentParkingRate),
            "<span foreground='#475569' size='medium' weight='bold'>"
            "Hourly Rate: -- TND/hr</span>");
        gtk_label_set_markup(GTK_LABEL(state->agentSpotsAvailable),
            "<span foreground='#10B981' size='xx-large' weight='bold'>0</span>");
        gtk_label_set_markup(GTK_LABEL(state->agentSpotsOccupied),
            "<span foreground='#EF4444' size='xx-large' weight='bold'>0</span>");
        gtk_label_set_markup(GTK_LABEL(state->agentSpotsTotal),
            "<span foreground='#1B2A4A' size='xx-large' weight='bold'>0</span>");
        gtk_widget_set_sensitive(state->agentSpotPlusBtn, FALSE);
        gtk_widget_set_sensitive(state->agentSpotMinusBtn, FALSE);
    }
}


static void refresh_agent_reservations_and_hero(UiState *state)
{
    GtkListStore *store;
    GtkWidget *tree;
    GtkTreeSelection *selection;
    GtkTreeIter iter;
    Parking *parking = find_agent_parking(state);
    int assignedParkingId = parking != NULL ? parking->id : 0;
    int selectedId;
    char idText[32];
    int i;

    refresh_agent_hero(state);

    selectedId = tree_selected_first_id(state, state->agentReservations);
    tree = gtk_bin_get_child(GTK_BIN(
        gtk_bin_get_child(GTK_BIN(state->agentReservations))));
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    store = tree_store(state, state->agentReservations);
    gtk_list_store_clear(store);
    for (i = 0; i < state->data->reservationCount; ++i) {
        const Reservation *res = &state->data->reservations[i];
        const char *citizenName = "Unknown";
        const char *dateText;
        const char *timeText;
        const char *statusMarkup;
        char serviceText[PARKY_NAME_LENGTH];
        char totalText[32];
        double total = 0.0;
        int j;

        if (assignedParkingId > 0 && res->parkingId != assignedParkingId)
            continue;

        for (j = 0; j < state->data->userCount; ++j) {
            if (state->data->users[j].id == res->citizenId) {
                citizenName = state->data->users[j].name;
                break;
            }
        }

        if (strncmp(res->time, "service-", 8) == 0) {
            int serviceId = atoi(res->time + 8);
            int foundService = 0;
            dateText = strcmp(res->date, "service") == 0 ?
                       "On-Demand" : res->date;
            timeText = "-";
            for (j = 0; j < state->data->serviceCount; ++j) {
                if (state->data->services[j].id == serviceId) {
                    format_display_text(serviceText, sizeof(serviceText),
                                        state->data->services[j].name);
                    total = (double)state->data->services[j].price;
                    foundService = 1;
                    break;
                }
            }
            if (!foundService)
                snprintf(serviceText, sizeof(serviceText),
                         "Service #%d", serviceId);
        } else {
            dateText = res->date;
            timeText = res->time;
            if (res->spotNumber > 0)
                snprintf(serviceText, sizeof(serviceText),
                         "Spot #%d", res->spotNumber);
            else
                snprintf(serviceText, sizeof(serviceText), "Standard Spot");
            total = citoyen_compute_billing(state->data, res->parkingId, 0, 1);
        }
        snprintf(totalText, sizeof(totalText), "%.2f TND", total);

        if (res->status == RESERVATION_APPROVED)
            statusMarkup = "<span foreground='#10B981' weight='bold'>Approved</span>";
        else if (res->status == RESERVATION_REJECTED)
            statusMarkup = "<span foreground='#EF4444' weight='bold'>Rejected</span>";
        else if (res->status == 3)
            statusMarkup = "<span foreground='#1F5FBF' weight='bold'>Completed</span>";
        else
            statusMarkup = "<span foreground='#D97706' weight='bold'>Pending</span>";

        gtk_list_store_append(store, &iter);
        snprintf(idText, sizeof(idText), "%d", res->id);
        gtk_list_store_set(store, &iter,
                           0, idText,
                           1, citizenName,
                           2, dateText,
                           3, timeText,
                           4, serviceText,
                           5, totalText,
                           6, statusMarkup,
                           -1);
        if (selectedId > 0 && res->id == selectedId)
            gtk_tree_selection_select_iter(selection, &iter);
    }
}


void refresh_agent_tables(UiState *state)
{
    GtkListStore *store;
    GtkTreeIter iter;
    char idText[32];
    int i;

    refresh_agent_reservations_and_hero(state);

    store = tree_store(state, state->agentServices);
    gtk_list_store_clear(store);
    for (i = 0; i < state->data->serviceCount; ++i) {
        char displayName[PARKY_NAME_LENGTH];
        char displayDesc[PARKY_TEXT_LENGTH];
        char priceText[32];
        const char *statusMarkup;

        format_display_text(displayName, sizeof(displayName),
                            state->data->services[i].name);
        format_display_text(displayDesc, sizeof(displayDesc),
                            state->data->services[i].description);
        snprintf(priceText, sizeof(priceText), "%.2f TND",
                 state->data->services[i].price);
        statusMarkup = state->data->services[i].status ?
                       "<span foreground='#10B981' weight='bold'>Active</span>" :
                       "<span foreground='#EF4444' weight='bold'>Inactive</span>";

        gtk_list_store_append(store, &iter);
        snprintf(idText, sizeof(idText), "%d", state->data->services[i].id);
        gtk_list_store_set(store, &iter,
                           0, idText,
                           1, displayName,
                           2, displayDesc,
                           3, priceText,
                           4, statusMarkup,
                           -1);
    }
}


static gboolean on_agent_realtime_tick(gpointer user_data)
{
    UiState *state = (UiState *)user_data;
    int i;
    int isAgent = 0;

    if (state == NULL || state->activeUserId <= 0 || state->notebook == NULL) {
        if (state != NULL)
            state->agentRefreshTimerId = 0;
        return FALSE;
    }
    for (i = 0; i < state->data->userCount; ++i) {
        if (state->data->users[i].id == state->activeUserId) {
            isAgent = (state->data->users[i].role == USER_AGENT);
            break;
        }
    }
    if (!isAgent) {
        state->agentRefreshTimerId = 0;
        return FALSE;
    }
    if (gtk_notebook_get_current_page(GTK_NOTEBOOK(state->notebook)) == 2 &&
        storage_load(state->data)) {
        refresh_agent_reservations_and_hero(state);
    }
    return TRUE;
}


void start_agent_realtime_timer(UiState *state)
{
    stop_agent_realtime_timer(state);
    if (state != NULL) {
        state->agentRefreshTimerId =
            g_timeout_add(2000, on_agent_realtime_tick, state);
    }
}


void stop_agent_realtime_timer(UiState *state)
{
    if (state != NULL && state->agentRefreshTimerId != 0) {
        g_source_remove(state->agentRefreshTimerId);
        state->agentRefreshTimerId = 0;
    }
}


static void adjust_agent_spot(UiState *state, int delta)
{
    Parking *parking;

    storage_load(state->data);
    parking = find_agent_parking(state);
    if (parking == NULL) {
        show_dialog(NULL, GTK_MESSAGE_WARNING, "No Assigned Parking",
                    "No parking is currently assigned to your account.");
        set_status(state, "Assigned parking not found");
        return;
    }
    if (delta > 0 && parking->availableSpots >= parking->totalSpots) {
        show_dialog(NULL, GTK_MESSAGE_INFO, "Parking Already Empty",
                    "All spots in this parking are already free.");
        set_status(state, "All spots are already free");
        return;
    }
    if (delta < 0 && parking->availableSpots <= 0) {
        show_dialog(NULL, GTK_MESSAGE_WARNING, "Parking Full",
                    "All spots in this parking are currently occupied.");
        set_status(state, "Parking is already full");
        return;
    }
    parking->availableSpots += delta;
    parking->status = parking->availableSpots > 0 ?
                      PARKING_AVAILABLE : PARKING_OCCUPIED;
    if (storage_save(state->data)) {
        refresh_agent_reservations_and_hero(state);
        refresh_citizen_tables(state);
        refresh_admin_tables(state);
        set_status(state, delta > 0 ? "Added 1 free spot" :
                   "Marked 1 spot occupied");
    }
}


static void mark_available_clicked(GtkWidget *widget, gpointer user_data)
{
    (void)widget;
    adjust_agent_spot((UiState *)user_data, 1);
}


static void mark_occupied_clicked(GtkWidget *widget, gpointer user_data)
{
    (void)widget;
    adjust_agent_spot((UiState *)user_data, -1);
}


static void agent_service_row_selected(GtkTreeSelection *selection,
                                       gpointer user_data)
{
    UiState *state = (UiState *)user_data;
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
    for (i = 0; i < state->data->serviceCount; ++i) {
        if (state->data->services[i].id == id) {
            char displayName[PARKY_NAME_LENGTH];
            char displayDesc[PARKY_TEXT_LENGTH];
            char priceText[32];

            format_display_text(displayName, sizeof(displayName),
                                state->data->services[i].name);
            format_display_text(displayDesc, sizeof(displayDesc),
                                state->data->services[i].description);
            snprintf(priceText, sizeof(priceText), "%.2f",
                     state->data->services[i].price);
            gtk_entry_set_text(GTK_ENTRY(state->agentServiceName), displayName);
            gtk_entry_set_text(GTK_ENTRY(state->agentServiceDescription),
                               displayDesc);
            gtk_entry_set_text(GTK_ENTRY(state->agentServicePrice), priceText);
            return;
        }
    }
}


static void add_service_clicked(GtkWidget *widget, gpointer user_data)
{
    UiState *state = (UiState *)user_data;
    Service service;
    const char *rawName = gtk_entry_get_text(GTK_ENTRY(state->agentServiceName));
    const char *rawDesc = gtk_entry_get_text(GTK_ENTRY(state->agentServiceDescription));
    const char *priceText = gtk_entry_get_text(GTK_ENTRY(state->agentServicePrice));
    double price = atof(priceText);
    (void)widget;

    memset(&service, 0, sizeof(service));
    if (!sanitize_storage_text(service.name, sizeof(service.name), rawName) ||
        !sanitize_storage_text(service.description, sizeof(service.description),
                               rawDesc) ||
        price <= 0.0) {
        show_dialog(NULL, GTK_MESSAGE_ERROR, "Invalid Service Details",
                    "Enter a service name, description, and positive price in TND.");
        return;
    }
    service.id = next_id_from_services(state->data);
    service.price = (float)price;
    service.status = 1;
    if (agent_add_service(state->data, &service)) {
        clear_entry_to_placeholder(state->agentServiceName);
        clear_entry_to_placeholder(state->agentServiceDescription);
        clear_entry_to_placeholder(state->agentServicePrice);
        show_dialog(NULL, GTK_MESSAGE_INFO, "Service Added",
                    "The parking service was added.");
        refresh_agent_tables(state);
        set_status(state, "Service added");
    } else {
        show_dialog(NULL, GTK_MESSAGE_ERROR, "Add Service Failed",
                    "PARKY could not add the parking service.");
    }
}


static void edit_service_clicked(GtkWidget *widget, gpointer user_data)
{
    UiState *state = (UiState *)user_data;
    int serviceId = tree_selected_first_id(state, state->agentServices);
    Service service;
    const char *rawName = gtk_entry_get_text(GTK_ENTRY(state->agentServiceName));
    const char *rawDesc = gtk_entry_get_text(GTK_ENTRY(state->agentServiceDescription));
    const char *priceText = gtk_entry_get_text(GTK_ENTRY(state->agentServicePrice));
    double price = atof(priceText);
    int i;
    (void)widget;

    if (serviceId == 0) {
        show_dialog(NULL, GTK_MESSAGE_WARNING, "No Service Selected",
                    "Select a service from the table first.");
        return;
    }
    memset(&service, 0, sizeof(service));
    service.id = serviceId;
    service.status = 1;
    for (i = 0; i < state->data->serviceCount; ++i) {
        if (state->data->services[i].id == serviceId) {
            service.status = state->data->services[i].status;
            break;
        }
    }
    if (!sanitize_storage_text(service.name, sizeof(service.name), rawName) ||
        !sanitize_storage_text(service.description, sizeof(service.description),
                               rawDesc) ||
        price <= 0.0) {
        show_dialog(NULL, GTK_MESSAGE_ERROR, "Invalid Service Details",
                    "Enter a valid service name, description, and positive price in TND.");
        return;
    }
    service.price = (float)price;
    if (agent_update_service(state->data, &service)) {
        show_dialog(NULL, GTK_MESSAGE_INFO, "Service Updated",
                    "The selected parking service was updated.");
        refresh_agent_tables(state);
        set_status(state, "Service updated");
    } else {
        show_dialog(NULL, GTK_MESSAGE_ERROR, "Update Service Failed",
                    "PARKY could not update the selected service.");
    }
}


static void toggle_service_clicked(GtkWidget *widget, gpointer user_data)
{
    UiState *state = (UiState *)user_data;
    int serviceId = tree_selected_first_id(state, state->agentServices);
    Service service;
    int found = 0;
    int i;
    (void)widget;

    if (serviceId == 0) {
        show_dialog(NULL, GTK_MESSAGE_WARNING, "No Service Selected",
                    "Select a service from the table first.");
        return;
    }
    for (i = 0; i < state->data->serviceCount; ++i) {
        if (state->data->services[i].id == serviceId) {
            service = state->data->services[i];
            service.status = service.status ? 0 : 1;
            found = 1;
            break;
        }
    }
    if (found && agent_update_service(state->data, &service)) {
        refresh_agent_tables(state);
        set_status(state, service.status ? "Service activated" :
                   "Service deactivated");
    }
}


static void delete_service_clicked(GtkWidget *widget, gpointer user_data)
{
    UiState *state = (UiState *)user_data;
    int serviceId = tree_selected_first_id(state, state->agentServices);
    (void)widget;

    if (serviceId == 0) {
        show_dialog(NULL, GTK_MESSAGE_WARNING, "No Service Selected",
                    "Select a service from the table first.");
        return;
    }
    if (!confirm_destructive_action(state, "Delete selected service?",
                                    "This action cannot be undone."))
        return;
    if (agent_delete_service(state->data, serviceId)) {
        clear_entry_to_placeholder(state->agentServiceName);
        clear_entry_to_placeholder(state->agentServiceDescription);
        clear_entry_to_placeholder(state->agentServicePrice);
        show_dialog(NULL, GTK_MESSAGE_INFO, "Service Deleted",
                    "The selected parking service was deleted.");
        refresh_agent_tables(state);
        set_status(state, "Service deleted");
    } else {
        show_dialog(NULL, GTK_MESSAGE_ERROR, "Deletion Failed",
                    "The selected service could not be deleted.");
    }
}


static void send_agent_complaint_clicked(GtkWidget *widget,
                                         gpointer user_data)
{
    UiState *state = (UiState *)user_data;
    const char *rawSubject =
        gtk_entry_get_text(GTK_ENTRY(state->agentComplaintSubject));
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(
        GTK_TEXT_VIEW(state->agentComplaintText));
    GtkTextIter start, end;
    char *text;
    char cleanSubject[PARKY_NAME_LENGTH];
    char cleanDesc[PARKY_TEXT_LENGTH];
    (void)widget;

    gtk_text_buffer_get_bounds(buffer, &start, &end);
    text = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);
    if (!sanitize_storage_text(cleanSubject, sizeof(cleanSubject), rawSubject)) {
        show_dialog(NULL, GTK_MESSAGE_ERROR, "Missing Issue Subject",
                    "Enter a short subject describing the issue.");
        g_free(text);
        return;
    }
    if (!sanitize_storage_text(cleanDesc, sizeof(cleanDesc), text)) {
        show_dialog(NULL, GTK_MESSAGE_ERROR, "Missing Issue Description",
                    "Describe the issue before sending the report.");
        g_free(text);
        return;
    }
    if (agent_submit_complaint(state->data, state->activeUserId,
                               cleanSubject, cleanDesc)) {
        clear_entry_to_placeholder(state->agentComplaintSubject);
        gtk_text_buffer_set_text(buffer, "", 0);
        show_dialog(NULL, GTK_MESSAGE_INFO, "Report Sent",
                    "Your issue report has been sent to the administrator.");
        refresh_admin_tables(state);
        set_status(state, "Issue report sent");
    } else {
        show_dialog(NULL, GTK_MESSAGE_ERROR, "Report Failed",
                    "PARKY could not save the issue report.");
    }
    g_free(text);
}


static void resolve_agent_reservation_action(UiState *state, int approved)
{
    int reservationId =
        tree_selected_first_id(state, state->agentReservations);

    if (reservationId <= 0) {
        show_dialog(NULL, GTK_MESSAGE_WARNING, "No Reservation Selected",
                    approved ?
                    "Select a reservation in the table before approving it." :
                    "Select a reservation in the table before rejecting it.");
        set_status(state, "No reservation selected");
        return;
    }
    if (!approved &&
        !confirm_destructive_action(state, "Reject the selected reservation?",
                                    "The citizen will see the status as Rejected.")) {
        return;
    }
    storage_load(state->data);
    if (agent_resolve_reservation(state->data, reservationId, approved)) {
        show_dialog(NULL, GTK_MESSAGE_INFO,
                    approved ? "Reservation Approved" : "Reservation Rejected",
                    approved ?
                    "The selected reservation has been approved." :
                    "The selected reservation has been rejected.");
        set_status(state, approved ?
                   "Selected reservation approved" :
                   "Selected reservation rejected");
    } else {
        show_dialog(NULL, GTK_MESSAGE_ERROR,
                    approved ? "Approval Failed" : "Rejection Failed",
                    approved ?
                    "Could not approve the selected reservation." :
                    "Could not reject the selected reservation.");
    }
    refresh_agent_reservations_and_hero(state);
    refresh_citizen_tables(state);
    refresh_admin_tables(state);
}


static void approve_reservation_clicked(GtkWidget *widget, gpointer user_data)
{
    (void)widget;
    resolve_agent_reservation_action((UiState *)user_data, 1);
}


static void reject_reservation_clicked(GtkWidget *widget, gpointer user_data)
{
    (void)widget;
    resolve_agent_reservation_action((UiState *)user_data, 0);
}


GtkWidget *agent_view(UiState *state)
{
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    GtkWidget *header = make_dashboard_header(state, "AGENT");
    GtkWidget *heroInner = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 16);
    GtkWidget *heroCard;
    GtkWidget *heroInfo = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget *heroCounters = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    gtk_box_set_homogeneous(GTK_BOX(heroCounters), TRUE);
    GtkWidget *heroButtons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget *tabs = gtk_notebook_new();

    GtkWidget *reservationsTab = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget *resTabLabel;
    GtkWidget *resPanelBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    GtkWidget *resPanelCard;
    GtkWidget *resPanelTitle = gtk_label_new(NULL);
    GtkWidget *resPanelHint = gtk_label_new(NULL);
    GtkWidget *approveBtn;
    GtkWidget *rejectBtn;

    GtkWidget *servicesTab = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    GtkWidget *svcTabLabel;
    GtkWidget *svcPanelBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    GtkWidget *svcPanelCard;
    GtkWidget *svcPanelTitle = gtk_label_new(NULL);
    GtkWidget *svcActions = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *addSvcBtn;
    GtkWidget *editSvcBtn;
    GtkWidget *toggleSvcBtn;
    GtkWidget *deleteSvcBtn;

    GtkWidget *issueTab = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *issueTabLabel;
    GtkWidget *issueCardBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    GtkWidget *issueCard;
    GtkWidget *issueTitle = gtk_label_new(NULL);
    GtkWidget *issueSubtitle = gtk_label_new(NULL);
    GtkWidget *issueDescLabel = gtk_label_new(NULL);
    GtkWidget *issueDescFrame = gtk_frame_new(NULL);
    GtkWidget *issueScroller = gtk_scrolled_window_new(NULL, NULL);
    GtkWidget *sendReportBtn;

    GtkListStore *store;
    GtkWidget *tree;
    GtkTreeSelection *selection;
    const char *reservationTitles[] = {
        "ID", "Citizen", "Date", "Time", "Services", "Total (TND)", "Status"
    };
    const char *serviceTitles[] = {
        "ID", "Service Name", "Description", "Price (TND)", "Status"
    };

    gtk_container_set_border_width(GTK_CONTAINER(root), 8);
    gtk_box_pack_start(GTK_BOX(root), header, FALSE, FALSE, 0);

    /* Assigned Parking Hero Card */
    state->agentParkingHeroTitle = gtk_label_new(NULL);
    state->agentParkingRate = gtk_label_new(NULL);
    gtk_label_set_xalign(GTK_LABEL(state->agentParkingHeroTitle), 0.0);
    gtk_label_set_yalign(GTK_LABEL(state->agentParkingHeroTitle), 0.5);
    gtk_label_set_xalign(GTK_LABEL(state->agentParkingRate), 0.0);
    gtk_label_set_yalign(GTK_LABEL(state->agentParkingRate), 0.5);
    gtk_box_pack_start(GTK_BOX(heroInfo), state->agentParkingHeroTitle,
                       FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(heroInfo), state->agentParkingRate,
                       FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(heroCounters),
                       make_spot_counter_tile("Available Spots",
                                              &state->agentSpotsAvailable),
                       TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(heroCounters),
                       make_spot_counter_tile("Occupied Spots",
                                              &state->agentSpotsOccupied),
                       TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(heroCounters),
                       make_spot_counter_tile("Total Capacity",
                                              &state->agentSpotsTotal),
                       TRUE, TRUE, 0);

    state->agentSpotPlusBtn = make_agent_button(
        "+1 Free Spot", "list-add-symbolic",
        "#10B981", "#059669", "#FFFFFF", 160, 48);
    state->agentSpotMinusBtn = make_agent_button(
        "-1 Spot Occupied", "list-remove-symbolic",
        "#EF4444", "#DC2626", "#FFFFFF", 178, 48);
    gtk_box_pack_start(GTK_BOX(heroButtons), state->agentSpotPlusBtn,
                       FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(heroButtons), state->agentSpotMinusBtn,
                       FALSE, FALSE, 0);

    gtk_container_set_border_width(GTK_CONTAINER(heroInner), 14);
    gtk_box_pack_start(GTK_BOX(heroInner), heroInfo, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(heroInner), heroCounters, FALSE, FALSE, 12);
    gtk_box_pack_start(GTK_BOX(heroInner), heroButtons, FALSE, FALSE, 0);
    heroCard = make_white_card(-1, heroInner);
    gtk_box_pack_start(GTK_BOX(root), heroCard, FALSE, FALSE, 0);

    /* 3 Simple Visual Tabs */
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(tabs), TRUE);

    /* Tab 1: Reservations */
    gtk_container_set_border_width(GTK_CONTAINER(reservationsTab), 8);
    state->agentReservations = make_tree_view_markup(
        "Assigned Parking Reservations", &store, reservationTitles, 7, 6);
    gtk_box_pack_start(GTK_BOX(reservationsTab), state->agentReservations,
                       TRUE, TRUE, 0);

    gtk_container_set_border_width(GTK_CONTAINER(resPanelBox), 14);
    gtk_label_set_markup(GTK_LABEL(resPanelTitle),
        "<span foreground='#1B2A4A' size='large' weight='bold'>"
        "Reservation Actions</span>");
    gtk_label_set_xalign(GTK_LABEL(resPanelTitle), 0.0);
    gtk_label_set_yalign(GTK_LABEL(resPanelTitle), 0.5);
    gtk_label_set_markup(GTK_LABEL(resPanelHint),
        "<span foreground='#475569'>Select a reservation in the list, "
        "then tap Approve or Reject.</span>");
    gtk_label_set_line_wrap(GTK_LABEL(resPanelHint), TRUE);
    gtk_label_set_xalign(GTK_LABEL(resPanelHint), 0.0);
    gtk_label_set_yalign(GTK_LABEL(resPanelHint), 0.5);
    gtk_widget_set_size_request(resPanelHint, 224, -1);

    approveBtn = make_agent_button(
        "Approve", "emblem-ok-symbolic", "#10B981", "#059669", "#FFFFFF", -1, 48);
    rejectBtn = make_agent_button(
        "Reject", "process-stop-symbolic", "#EF4444", "#DC2626", "#FFFFFF", -1, 48);

    gtk_box_pack_start(GTK_BOX(resPanelBox), resPanelTitle, FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(resPanelBox), resPanelHint, FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(resPanelBox), approveBtn, FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(resPanelBox), rejectBtn, FALSE, FALSE, 4);
    resPanelCard = make_white_card(260, resPanelBox);
    gtk_box_pack_start(GTK_BOX(reservationsTab), resPanelCard, FALSE, FALSE, 0);
    resTabLabel = make_stock_tab("Reservations", "view-list-symbolic");
    gtk_widget_show_all(resTabLabel);
    gtk_notebook_append_page(GTK_NOTEBOOK(tabs), reservationsTab, resTabLabel);

    /* Tab 2: Services */
    gtk_container_set_border_width(GTK_CONTAINER(servicesTab), 8);
    state->agentServices = make_tree_view_markup(
        "Parking Services", &store, serviceTitles, 5, 4);
    gtk_box_pack_start(GTK_BOX(servicesTab), state->agentServices,
                       TRUE, TRUE, 0);

    gtk_container_set_border_width(GTK_CONTAINER(svcPanelBox), 14);
    gtk_label_set_markup(GTK_LABEL(svcPanelTitle),
        "<span foreground='#1B2A4A' size='large' weight='bold'>"
        "Service Details</span>");
    gtk_label_set_xalign(GTK_LABEL(svcPanelTitle), 0.0);
    gtk_label_set_yalign(GTK_LABEL(svcPanelTitle), 0.5);
    gtk_box_pack_start(GTK_BOX(svcPanelBox), svcPanelTitle, FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(svcPanelBox),
                       agent_entry_row("document-edit-symbolic", "Service Name",
                                       &state->agentServiceName),
                       FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(svcPanelBox),
                       agent_entry_row("document-properties-symbolic", "Description",
                                       &state->agentServiceDescription),
                       FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(svcPanelBox),
                       agent_entry_row("emblem-ok-symbolic", "Price (TND)",
                                       &state->agentServicePrice),
                       FALSE, FALSE, 2);

    addSvcBtn = make_icon_button("list-add-symbolic", "Add Service");
    editSvcBtn = make_icon_button("document-edit-symbolic", "Edit Selected Service");
    toggleSvcBtn = make_icon_button("view-refresh-symbolic",
                                    "Toggle Active / Inactive");
    deleteSvcBtn = make_icon_button("edit-delete-symbolic",
                                    "Delete Selected Service");
    style_action_button(addSvcBtn, "#10B981", "#059669", "#FFFFFF");
    style_action_button(editSvcBtn, "#1F5FBF", "#1D4ED8", "#FFFFFF");
    style_action_button(toggleSvcBtn, "#F2A900", "#D97706", "#1B2A4A");
    style_action_button(deleteSvcBtn, "#EF4444", "#DC2626", "#FFFFFF");
    gtk_widget_set_size_request(addSvcBtn, 46, 38);
    gtk_widget_set_size_request(editSvcBtn, 46, 38);
    gtk_widget_set_size_request(toggleSvcBtn, 46, 38);
    gtk_widget_set_size_request(deleteSvcBtn, 46, 38);
    gtk_box_pack_start(GTK_BOX(svcActions), addSvcBtn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(svcActions), editSvcBtn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(svcActions), toggleSvcBtn, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(svcActions), deleteSvcBtn, FALSE, FALSE, 0);
    gtk_widget_set_halign(svcActions, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(svcActions, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(svcPanelBox), svcActions,
                       FALSE, FALSE, 8);

    svcPanelCard = make_white_card(260, svcPanelBox);
    gtk_box_pack_start(GTK_BOX(servicesTab), svcPanelCard, FALSE, FALSE, 0);
    svcTabLabel = make_stock_tab("Services", "preferences-system-symbolic");
    gtk_widget_show_all(svcTabLabel);
    gtk_notebook_append_page(GTK_NOTEBOOK(tabs), servicesTab, svcTabLabel);

    /* Tab 3: Report Issue */
    gtk_container_set_border_width(GTK_CONTAINER(issueCardBox), 20);
    gtk_label_set_markup(GTK_LABEL(issueTitle),
        "<span foreground='#1B2A4A' size='x-large' weight='bold'>"
        "Report an Issue</span>");
    gtk_label_set_xalign(GTK_LABEL(issueTitle), 0.5);
    gtk_label_set_yalign(GTK_LABEL(issueTitle), 0.5);
    gtk_label_set_markup(GTK_LABEL(issueSubtitle),
        "<span foreground='#475569'>"
        "Notify the administrator about a spot, gate, or customer issue."
        "</span>");
    gtk_label_set_xalign(GTK_LABEL(issueSubtitle), 0.5);
    gtk_label_set_yalign(GTK_LABEL(issueSubtitle), 0.5);
    gtk_label_set_line_wrap(GTK_LABEL(issueSubtitle), TRUE);
    gtk_label_set_markup(GTK_LABEL(issueDescLabel),
        "<span foreground='#1B2A4A' weight='bold'>Issue Description</span>");
    gtk_label_set_xalign(GTK_LABEL(issueDescLabel), 0.0);
    gtk_label_set_yalign(GTK_LABEL(issueDescLabel), 0.5);

    state->agentComplaintText = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(state->agentComplaintText),
                                GTK_WRAP_WORD);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(issueScroller),
                                   GTK_POLICY_AUTOMATIC,
                                   GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(issueScroller, -1, 160);
    gtk_container_add(GTK_CONTAINER(issueScroller), state->agentComplaintText);
    gtk_frame_set_shadow_type(GTK_FRAME(issueDescFrame), GTK_SHADOW_IN);
    gtk_container_add(GTK_CONTAINER(issueDescFrame), issueScroller);

    sendReportBtn = make_agent_button(
        "Send Report", "emblem-ok-symbolic",
        "#1F5FBF", "#1D4ED8", "#FFFFFF", 220, 48);

    gtk_box_pack_start(GTK_BOX(issueCardBox), issueTitle, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(issueCardBox), issueSubtitle, FALSE, FALSE, 2);
    gtk_box_pack_start(GTK_BOX(issueCardBox),
                       agent_entry_row("dialog-warning-symbolic",
                                       "Issue Subject",
                                       &state->agentComplaintSubject),
                       FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(issueCardBox), issueDescLabel, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(issueCardBox), issueDescFrame, TRUE, TRUE, 0);
    gtk_widget_set_halign(sendReportBtn, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(issueCardBox), sendReportBtn, FALSE, FALSE, 6);

    issueCard = make_white_card(460, issueCardBox);
    gtk_widget_set_halign(issueCard, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(issueCard, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(issueTab), issueCard, TRUE, TRUE, 0);
    issueTabLabel = make_stock_tab("Report Issue", "dialog-warning-symbolic");
    gtk_widget_show_all(issueTabLabel);
    gtk_notebook_append_page(GTK_NOTEBOOK(tabs), issueTab, issueTabLabel);

    gtk_box_pack_start(GTK_BOX(root), tabs, TRUE, TRUE, 0);

    g_signal_connect(state->agentSpotPlusBtn, "clicked",
                     G_CALLBACK(mark_available_clicked), state);
    g_signal_connect(state->agentSpotMinusBtn, "clicked",
                     G_CALLBACK(mark_occupied_clicked), state);
    g_signal_connect(approveBtn, "clicked",
                     G_CALLBACK(approve_reservation_clicked), state);
    g_signal_connect(rejectBtn, "clicked",
                     G_CALLBACK(reject_reservation_clicked), state);
    g_signal_connect(addSvcBtn, "clicked",
                     G_CALLBACK(add_service_clicked), state);
    g_signal_connect(editSvcBtn, "clicked",
                     G_CALLBACK(edit_service_clicked), state);
    g_signal_connect(toggleSvcBtn, "clicked",
                     G_CALLBACK(toggle_service_clicked), state);
    g_signal_connect(deleteSvcBtn, "clicked",
                     G_CALLBACK(delete_service_clicked), state);
    g_signal_connect(sendReportBtn, "clicked",
                     G_CALLBACK(send_agent_complaint_clicked), state);

    tree = gtk_bin_get_child(GTK_BIN(
        gtk_bin_get_child(GTK_BIN(state->agentServices))));
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    g_signal_connect(selection, "changed",
                     G_CALLBACK(agent_service_row_selected), state);

    refresh_agent_tables(state);
    return root;
}

/* ---- Citizen real-time helpers ---- */

