/* ui_citoyen.c - PARKY citizen dashboard: find & book with calendar/clock
 * picker, my reservations with HTML receipt export, reviews and complaints,
 * and 2s live polling. */
#include "ui_internal.hpp"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static void refresh_citizen_review_combo(AppContext *state)
{
    int i;
    int active;
    int activeParkingId = 0;
    GtkComboBox *combo;

    if (state->reviewParkingCombo == NULL)
        return;
    combo = GTK_COMBO_BOX(state->reviewParkingCombo);

    /* Remember which parking was selected so we can restore it */
    active = gtk_combo_box_get_active(combo);
    if (active > 0 && active - 1 < static_cast<int>(state->repo.getParkingsPOD().size()))
        activeParkingId = state->repo.getParkingsPOD()[active - 1].id;

    gtk_list_store_clear(GTK_LIST_STORE(
        gtk_combo_box_get_model(combo)));

    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo), "Select a parking...");
    for (i = 0; i < static_cast<int>(state->repo.getParkingsPOD().size()); ++i) {
        char displayName[PARKY_NAME_LENGTH];
        format_display_text(displayName, sizeof(displayName),
                            state->repo.getParkingsPOD()[i].name);
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(combo),
                                  displayName);
    }

    /* Restore previous selection */
    gtk_combo_box_set_active(combo, 0);
    if (activeParkingId > 0) {
        for (i = 0; i < static_cast<int>(state->repo.getParkingsPOD().size()); ++i) {
            if (state->repo.getParkingsPOD()[i].id == activeParkingId) {
                gtk_combo_box_set_active(combo, i + 1);
                break;
            }
        }
    }
}

/* Applies the current filter-bar values (name, address, only-available) to
   repopulate the Available Parkings tree.  Called from refresh_citizen_tables
   and from search_clicked so both paths always honour the active filter.
   The previously selected parking row is reselected if it still matches. */

static void refresh_citizen_parkings(AppContext *state)
{
    GtkListStore *store;
    GtkTreeIter iter;
    GtkWidget *tree;
    GtkTreeSelection *sel;
    Parking results[PARKY_MAX_PARKINGS];
    int count, i;
    int selId = 0;
    const char *nameFilter;
    const char *addrFilter;
    int onlyAvail;

    if (state->citizenParkings == NULL)
        return;

    /* Read filter values — treat placeholder text as empty string */
    nameFilter = gtk_entry_get_text(GTK_ENTRY(state->citizenName));
    addrFilter = gtk_entry_get_text(GTK_ENTRY(state->citizenAddress));
    onlyAvail  = gtk_toggle_button_get_active(
                     GTK_TOGGLE_BUTTON(state->citizenAvailable));

    /* Remember selected parking ID so we can reselect it after reload */
    tree = gtk_bin_get_child(GTK_BIN(
               gtk_bin_get_child(GTK_BIN(state->citizenParkings))));
    sel  = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    {
        GtkTreeModel *model = gtk_tree_view_get_model(GTK_TREE_VIEW(tree));
        GtkTreeIter  si;
        if (gtk_tree_selection_get_selected(sel, &model, &si)) {
            gchar *txt = NULL;
            gtk_tree_model_get(model, &si, 0, &txt, -1);
            if (txt != NULL) { selId = atoi(txt); g_free(txt); }
        }
    }

    {
        auto matches = state->citizen.searchParkings(nameFilter, addrFilter,
                                                     onlyAvail != 0);
        count = static_cast<int>(matches.size());
        if (count > PARKY_MAX_PARKINGS)
            count = PARKY_MAX_PARKINGS;
        for (i = 0; i < count; ++i)
            results[i] = matches[i].toPOD();
    }

    store = tree_store(state, state->citizenParkings);
    gtk_list_store_clear(store);
    for (i = 0; i < count; ++i) {
        char idBuf[32], availBuf[32];
        char displayName[PARKY_NAME_LENGTH];
        char displayZone[PARKY_TEXT_LENGTH];
        snprintf(idBuf,    sizeof(idBuf),    "%d", results[i].id);
        snprintf(availBuf, sizeof(availBuf), "%d", results[i].availableSpots);
        format_display_text(displayName, sizeof(displayName),
                            results[i].name);
        format_display_text(displayZone, sizeof(displayZone),
                            results[i].address);
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter,
                           0, idBuf,
                           1, displayName,
                           2, displayZone,
                           3, availBuf,
                           4, "2.00 TND/hr",
                           5, (i % 2 == 0) ? "#FFFFFF" : "#EEF3F9",
                           -1);
        /* Restore selection if this row matches the previously selected ID */
        if (selId > 0 && results[i].id == selId)
            gtk_tree_selection_select_iter(sel, &iter);
    }

    /* Update the inline status badge above the parkings table */
    if (state->citizenSearchStatus != NULL) {
        char markup[128];
        snprintf(markup, sizeof(markup),
                 "<span background='#E2E8F0' foreground='#475569'"
                 " size='small'> %d matched </span>",
                 count);
        gtk_label_set_markup(GTK_LABEL(state->citizenSearchStatus),
                             markup);
    }
}


void refresh_citizen_tables(AppContext *state)
{
    GtkListStore *store;
    GtkTreeIter iter;
    int i;

    /* ---- Tab 1: Available Parkings (filtered, honours search bar) ---- */
    refresh_citizen_parkings(state);

    /* ---- Tab 2: My Reservations
            (ID hidden col 0, Parking Name, Spot, Date, Time,
             Total TND, Status markup) ---- */
    if (state->citizenReservations != NULL) {
        GtkWidget *resTree = gtk_bin_get_child(GTK_BIN(
            gtk_bin_get_child(GTK_BIN(state->citizenReservations))));
        GtkTreeSelection *resSel =
            gtk_tree_view_get_selection(GTK_TREE_VIEW(resTree));
        GtkTreeModel *resModel =
            gtk_tree_view_get_model(GTK_TREE_VIEW(resTree));
        GtkTreeIter selIter;
        int selId = 0;

        /* Remember selected ID to restore after reload */
        if (gtk_tree_selection_get_selected(resSel, &resModel, &selIter)) {
            gchar *txt = NULL;
            gtk_tree_model_get(resModel, &selIter, 0, &txt, -1);
            if (txt != NULL) { selId = atoi(txt); g_free(txt); }
        }

        store = tree_store(state, state->citizenReservations);
        gtk_list_store_clear(store);
        for (i = 0; i < static_cast<int>(state->repo.getReservationsPOD().size()); ++i) {
            const Reservation *res = &state->repo.getReservationsPOD()[i];
            char parkingName[PARKY_NAME_LENGTH];
            const char *statusMarkup;
            char spotText[32], totalText[32], idText[32];
            int j;
            double total;

            if (res->citizenId != state->activeUserId)
                continue;

            /* Derive parking name (underscores rendered as spaces) */
            snprintf(parkingName, sizeof(parkingName), "Unknown");
            for (j = 0; j < static_cast<int>(state->repo.getParkingsPOD().size()); ++j) {
                if (state->repo.getParkingsPOD()[j].id == res->parkingId) {
                    format_display_text(parkingName,
                                        sizeof(parkingName),
                                        state->repo.getParkingsPOD()[j].name);
                    break;
                }
            }

            if (res->spotNumber > 0)
                snprintf(spotText, sizeof(spotText), "%d", res->spotNumber);
            else
                snprintf(spotText, sizeof(spotText), "-");

            /* Compute total: service bookings store service id in time field */
            if (strncmp(res->time, "service-", 8) == 0) {
                int svcId = atoi(res->time + 8);
                total = 0.0;
                for (j = 0; j < static_cast<int>(state->repo.getServicesPOD().size()); ++j) {
                    if (state->repo.getServicesPOD()[j].id == svcId) {
                        total = (double)state->repo.getServicesPOD()[j].price;
                        break;
                    }
                }
            } else {
                total = state->citizen.computeBilling(res->parkingId, 0, 1);
            }
            snprintf(totalText, sizeof(totalText), "%.2f TND", total);

            if (res->status == RESERVATION_APPROVED)
                statusMarkup =
                    "<span foreground='#10B981' weight='bold'>Approved</span>";
            else if (res->status == RESERVATION_REJECTED)
                statusMarkup =
                    "<span foreground='#EF4444' weight='bold'>Rejected</span>";
            else if (res->status == 3)
                statusMarkup =
                    "<span foreground='#1F5FBF' weight='bold'>Completed</span>";
            else
                statusMarkup =
                    "<span foreground='#D97706' weight='bold'>Pending</span>";

            snprintf(idText, sizeof(idText), "%d", res->id);
            gtk_list_store_append(store, &iter);
            gtk_list_store_set(store, &iter,
                               0, idText,
                               1, parkingName,
                               2, spotText,
                               3, res->date,
                               4, res->time,
                               5, totalText,
                               6, statusMarkup,
                               7, (i % 2 == 0) ? "#FFFFFF" : "#EEF3F9",
                               -1);
            if (selId > 0 && res->id == selId)
                gtk_tree_selection_select_iter(resSel, &iter);
        }
    }

    /* ---- Tab 3: Community Reviews (Rating, Comment) ---- */
    store = tree_store(state, state->citizenReviews);
    gtk_list_store_clear(store);
    for (i = 0; i < static_cast<int>(state->repo.getReviewsPOD().size()); ++i) {
        char ratingText[8];
        char commentText[PARKY_TEXT_LENGTH];
        snprintf(ratingText, sizeof(ratingText), "%d★",
                 state->repo.getReviewsPOD()[i].rating);
        format_display_text(commentText, sizeof(commentText),
                            state->repo.getReviewsPOD()[i].comment);
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter,
                           0, ratingText,
                           1, commentText,
                           2, (i % 2 == 0) ? "#FFFFFF" : "#EEF3F9",
                           -1);
    }

    refresh_citizen_review_combo(state);
}


static void update_tariff(AppContext *state)
{
    int hours = atoi(gtk_entry_get_text(GTK_ENTRY(state->citizenHours)));
    int comboIdx = gtk_combo_box_get_active(
        GTK_COMBO_BOX(state->citizenService));
    int serviceId = 0;
    char message[160];
    double total;
    int activePos, i;

    /* Map combo position (1-based, skipping index 0 = "No extra service")
       to the actual service ID in the active services list. */
    if (comboIdx > 0) {
        activePos = 0;
        for (i = 0; i < static_cast<int>(state->repo.getServicesPOD().size()); ++i) {
            if (state->repo.getServicesPOD()[i].status == 1) {
                ++activePos;
                if (activePos == comboIdx) {
                    serviceId = state->repo.getServicesPOD()[i].id;
                    break;
                }
            }
        }
    }

    if (hours <= 0) hours = 1;
    total = state->citizen.computeBilling(1, serviceId, hours);
    snprintf(message, sizeof(message),
             "Estimated Tariff: %.2f TND", total);
    if (state->tariff != NULL) {
        char markup[200];
        gchar *escaped = g_markup_escape_text(message, -1);
        snprintf(markup, sizeof(markup),
                 "<span foreground='#287A4D' weight='bold'>%s</span>",
                 escaped);
        g_free(escaped);
        gtk_label_set_markup(GTK_LABEL(state->tariff), markup);
    }
}


static void tariff_changed(GtkWidget *widget, gpointer user_data)
{
    (void)widget;
    update_tariff((AppContext *)user_data);
}


static void clear_filters_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    (void)widget;
    clear_entry_to_placeholder(state->citizenName);
    clear_entry_to_placeholder(state->citizenAddress);
    gtk_toggle_button_set_active(
        GTK_TOGGLE_BUTTON(state->citizenAvailable), FALSE);
    /* refresh_citizen_parkings is triggered automatically via the
       "changed" / "toggled" signals connected to those widgets, but
       call it explicitly here in case signals are blocked or inactive. */
    refresh_citizen_parkings(state);
}


static void search_clicked(GtkWidget *widget, gpointer user_data)
{
    (void)widget;
    refresh_citizen_parkings((AppContext *)user_data);
}


static void reserve_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    int parkingId = atoi(gtk_entry_get_text(GTK_ENTRY(state->citizenParking)));
    int spot = atoi(gtk_entry_get_text(GTK_ENTRY(state->citizenSpot)));
    int serviceIdx;
    int serviceId = 0;
    int i;
    int found = 0;
    int full  = 0;
    const char *date;
    char timeBuf[8];
    int hour, minute;
    (void)widget;

    if (parkingId <= 0) {
        show_message(state, GTK_MESSAGE_ERROR, "No parking selected",
                     "Select a parking from the table first.");
        return;
    }
    for (i = 0; i < static_cast<int>(state->repo.getParkingsPOD().size()); ++i) {
        if (state->repo.getParkingsPOD()[i].id == parkingId) {
            found = 1;
            full = state->repo.getParkingsPOD()[i].availableSpots <= 0;
            break;
        }
    }
    if (!found) {
        show_message(state, GTK_MESSAGE_ERROR, "Parking not found",
                     "The selected parking no longer exists.");
        return;
    }
    if (full) {
        show_message(state, GTK_MESSAGE_ERROR, "Parking is full",
                     "This parking has no available spots. Choose another.");
        return;
    }

    /* Date is stored as "parky-date" on the label widget */
    date = (const char *)g_object_get_data(G_OBJECT(state->citizenDate),
                                           "parky-date");
    if (date == NULL || date[0] == '\0') {
        show_message(state, GTK_MESSAGE_ERROR, "Date required",
                     "Pick a date using the calendar button.");
        return;
    }

    /* Time is composed from the two spinbuttons */
    hour   = gtk_spin_button_get_value_as_int(
                 GTK_SPIN_BUTTON(state->citizenHourSpin));
    minute = gtk_spin_button_get_value_as_int(
                 GTK_SPIN_BUTTON(state->citizenMinuteSpin));
    snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", hour, minute);

    /* Extra service: combo index 0 = none, 1+ = active services in order */
    serviceIdx = gtk_combo_box_get_active(
        GTK_COMBO_BOX(state->citizenService));
    if (serviceIdx > 0) {
        int activePos = 0;
        for (i = 0; i < static_cast<int>(state->repo.getServicesPOD().size()); ++i) {
            if (state->repo.getServicesPOD()[i].status == 1) {
                ++activePos;
                if (activePos == serviceIdx) {
                    serviceId = state->repo.getServicesPOD()[i].id;
                    break;
                }
            }
        }
    }

    if (state->citizen.reserveSpot(state->activeUserId, parkingId,
                             date, timeBuf, spot)) {
        /* Attach a service booking on top if one was selected */
        if (serviceId > 0)
            state->citizen.bookService(state->activeUserId,
                                 parkingId, serviceId);
        show_message(state, GTK_MESSAGE_INFO, "Booking confirmed",
                     "Your parking reservation was submitted.");
        clear_entry_to_placeholder(state->citizenSpot);
        gtk_combo_box_set_active(GTK_COMBO_BOX(state->citizenService), 0);
        update_tariff(state);
    } else {
        show_message(state, GTK_MESSAGE_ERROR, "Booking failed",
                     "PARKY could not submit the reservation. Try again.");
    }
    refresh_citizen_tables(state);
    refresh_agent_tables(state);
    refresh_admin_tables(state);
}


static void book_service_clicked(GtkWidget *widget, gpointer user_data)
    __attribute__((unused));

static void book_service_clicked(GtkWidget *widget, gpointer user_data)
{
    /* Unified into reserve_clicked; kept to avoid unused-symbol warnings
       if any old signal connection references it. */
    (void)widget;
    (void)user_data;
}


static void review_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    int parkingId = 0;
    int active;
    int rating = gtk_spin_button_get_value_as_int(
        GTK_SPIN_BUTTON(state->reviewRating));
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(
        GTK_TEXT_VIEW(state->reviewComment));
    GtkTextIter start, end;
    char *comment;
    (void)widget;

    /* Derive parkingId from the parking dropdown */
    if (state->reviewParkingCombo != NULL) {
        active = gtk_combo_box_get_active(
            GTK_COMBO_BOX(state->reviewParkingCombo));
        if (active > 0 && active - 1 < static_cast<int>(state->repo.getParkingsPOD().size()))
            parkingId = state->repo.getParkingsPOD()[active - 1].id;
    }

    gtk_text_buffer_get_bounds(buffer, &start, &end);
    comment = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);
    if (parkingId <= 0) {
        show_message(state, GTK_MESSAGE_ERROR, "No parking selected",
                     "Choose a parking from the dropdown before submitting.");
        g_free(comment);
        return;
    }
    if (comment == NULL || comment[0] == '\0') {
        show_message(state, GTK_MESSAGE_ERROR, "Empty review",
                     "Write a short review before submitting it.");
        g_free(comment);
        return;
    }
    if (state->citizen.submitReview(state->activeUserId,
                              parkingId, rating, comment)) {
        gtk_text_buffer_set_text(buffer, "", 0);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(state->reviewRating), 5);
        show_message(state, GTK_MESSAGE_INFO, "Review submitted",
                     "Thank you. Your review was saved.");
    } else {
        show_message(state, GTK_MESSAGE_ERROR, "Review failed",
                     "PARKY could not save the review.");
    }
    refresh_citizen_tables(state);
    g_free(comment);
}


static void complaint_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    const char *subject =
        gtk_entry_get_text(GTK_ENTRY(state->complaintSubject));
    GtkTextBuffer *buffer = gtk_text_view_get_buffer(
        GTK_TEXT_VIEW(state->complaintText));
    GtkTextIter start, end;
    char *text;
    (void)widget;
    gtk_text_buffer_get_bounds(buffer, &start, &end);
    text = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);
    if (subject == NULL || subject[0] == '\0') {
        show_message(state, GTK_MESSAGE_ERROR, "Missing subject",
                     "Enter a short subject describing the complaint.");
        g_free(text);
        return;
    }
    if (text == NULL || text[0] == '\0') {
        show_message(state, GTK_MESSAGE_ERROR, "Missing description",
                     "Describe the issue before submitting.");
        g_free(text);
        return;
    }
    if (state->citizen.submitComplaint(state->activeUserId,
                                 subject, text)) {
        clear_entry_to_placeholder(state->complaintSubject);
        gtk_text_buffer_set_text(buffer, "", 0);
        show_message(state, GTK_MESSAGE_INFO, "Complaint submitted",
                     "Your complaint was saved.");
    } else {
        show_message(state, GTK_MESSAGE_ERROR, "Complaint failed",
                     "PARKY could not save the complaint.");
    }
    refresh_admin_tables(state);
    g_free(text);
}

/* Returns 0 (Weak), 1 (Medium), or 2 (Strong) for a signup password.
   Mirrors the backend strong_password() rules in citoyen.c. */

static void write_html_escaped(FILE *fp, const char *text)
{
    for (; *text != '\0'; ++text) {
        switch (*text) {
        case '&':  fputs("&amp;", fp);  break;
        case '<':  fputs("&lt;", fp);   break;
        case '>':  fputs("&gt;", fp);   break;
        case '"':  fputs("&quot;", fp); break;
        default:   fputc(*text, fp);    break;
        }
    }
}


static void export_receipt_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    int reservationId = tree_selected_first_id(state,
                                               state->citizenReservations);
    const Reservation *reservation = NULL;
    const char *citizenName = "Unknown";
    const char *parkingName = "Unknown";
    const char *statusText = "Pending";
    const char *statusClass = "pending";
    char spotText[32];
    char dateText[PARKY_NAME_LENGTH];
    char timeText[PARKY_NAME_LENGTH];
    char extraServiceText[PARKY_NAME_LENGTH];
    char totalText[32];
    double total = 0.0;
    GtkWidget *dialog;
    gchar *filename = NULL;
    FILE *fp;
    int i;
    (void)widget;

    if (reservationId <= 0) {
        show_message(state, GTK_MESSAGE_WARNING, "No reservation selected",
                     "Select a reservation from the list first.");
        return;
    }
    for (i = 0; i < static_cast<int>(state->repo.getReservationsPOD().size()); ++i) {
        if (state->repo.getReservationsPOD()[i].id == reservationId &&
            state->repo.getReservationsPOD()[i].citizenId == state->activeUserId) {
            reservation = &state->repo.getReservationsPOD()[i];
            break;
        }
    }
    if (reservation == NULL) {
        show_message(state, GTK_MESSAGE_ERROR, "Reservation not found",
                     "The selected reservation is no longer available.");
        return;
    }
    for (i = 0; i < static_cast<int>(state->repo.getUsersPOD().size()); ++i) {
        if (state->repo.getUsersPOD()[i].id == reservation->citizenId) {
            citizenName = state->repo.getUsersPOD()[i].name;
            break;
        }
    }
    for (i = 0; i < static_cast<int>(state->repo.getParkingsPOD().size()); ++i) {
        if (state->repo.getParkingsPOD()[i].id == reservation->parkingId) {
            parkingName = state->repo.getParkingsPOD()[i].name;
            break;
        }
    }
    if (reservation->spotNumber > 0)
        snprintf(spotText, sizeof(spotText), "Spot #%d",
                 reservation->spotNumber);
    else
        snprintf(spotText, sizeof(spotText), "Standard Spot");

    /* Service bookings carry the service id inside the time field */
    if (strncmp(reservation->time, "service-", 8) == 0) {
        int serviceId = atoi(reservation->time + 8);
        snprintf(dateText, sizeof(dateText), "%s",
                 strcmp(reservation->date, "service") == 0 ?
                 "On-Demand" : reservation->date);
        snprintf(timeText, sizeof(timeText), "-");
        snprintf(extraServiceText, sizeof(extraServiceText),
                 "Service #%d", serviceId);
        for (i = 0; i < static_cast<int>(state->repo.getServicesPOD().size()); ++i) {
            if (state->repo.getServicesPOD()[i].id == serviceId) {
                format_display_text(extraServiceText,
                                    sizeof(extraServiceText),
                                    state->repo.getServicesPOD()[i].name);
                total = (double)state->repo.getServicesPOD()[i].price;
                break;
            }
        }
    } else {
        snprintf(dateText, sizeof(dateText), "%s", reservation->date);
        snprintf(timeText, sizeof(timeText), "%s", reservation->time);
        snprintf(extraServiceText, sizeof(extraServiceText), "None");
        total = state->citizen.computeBilling(reservation->parkingId, 0, 1);
    }
    snprintf(totalText, sizeof(totalText), "%.2f TND", total);
    if (reservation->status == RESERVATION_APPROVED) {
        statusText = "Approved";
        statusClass = "approved";
    } else if (reservation->status == RESERVATION_REJECTED) {
        statusText = "Rejected";
        statusClass = "rejected";
    } else if (reservation->status == 3) {
        statusText = "Completed";
        statusClass = "completed";
    }

    dialog = gtk_file_chooser_dialog_new(
        "Export Receipt (HTML)",
        GTK_WINDOW(ui_main_window),
        GTK_FILE_CHOOSER_ACTION_SAVE,
        "Cancel", GTK_RESPONSE_CANCEL,
        "Save", GTK_RESPONSE_ACCEPT,
        NULL);
    gtk_window_set_modal(GTK_WINDOW(dialog), TRUE);
    gtk_file_chooser_set_do_overwrite_confirmation(
        GTK_FILE_CHOOSER(dialog), TRUE);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dialog),
                                      "parky_receipt.html");
    if (gtk_dialog_run(GTK_DIALOG(dialog)) == GTK_RESPONSE_ACCEPT)
        filename = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dialog));
    gtk_widget_destroy(dialog);
    if (filename == NULL)
        return;

    fp = fopen(filename, "w");
    if (fp == NULL) {
        show_dialog(NULL, GTK_MESSAGE_ERROR, "Export failed",
                    "PARKY could not write the receipt file.");
        g_free(filename);
        return;
    }
    fprintf(fp,
        "<!DOCTYPE html>\n"
        "<html lang=\"en\">\n"
        "<head>\n"
        "<meta charset=\"utf-8\">\n"
        "<title>PARKY Receipt - Reservation #%d</title>\n"
        "<style>\n"
        "body { font-family: 'Segoe UI', Arial, sans-serif; margin: 0;\n"
        "       background: #F4F7FB; color: #1B2A4A; }\n"
        ".sheet { max-width: 640px; margin: 24px auto; background: #FFFFFF;\n"
        "         border-radius: 8px; overflow: hidden;\n"
        "         box-shadow: 0 2px 8px rgba(27,42,74,0.15); }\n"
        ".banner { background: #1B2A4A; color: #FFFFFF; padding: 24px 32px; }\n"
        ".banner h1 { margin: 0; font-size: 28px; letter-spacing: 2px; }\n"
        ".banner p { margin: 4px 0 0; color: #E5EAF3; font-size: 13px; }\n"
        ".body { padding: 24px 32px; }\n"
        ".body h2 { font-size: 16px; border-bottom: 2px solid #C5D3E6;\n"
        "           padding-bottom: 8px; }\n"
        "table { width: 100%%; border-collapse: collapse; }\n"
        "td { padding: 8px 0; border-bottom: 1px solid #E2E8F0;\n"
        "     font-size: 14px; }\n"
        "td.label { color: #475569; width: 40%%; }\n"
        ".total td { font-size: 16px; font-weight: bold;\n"
        "            border-top: 2px solid #1B2A4A; border-bottom: none;\n"
        "            padding-top: 12px; }\n"
        ".status { display: inline-block; padding: 2px 12px;\n"
        "          border-radius: 12px; color: #FFFFFF; font-size: 12px;\n"
        "          font-weight: bold; }\n"
        ".status.approved { background: #10B981; }\n"
        ".status.completed { background: #1F5FBF; }\n"
        ".status.pending { background: #D97706; }\n"
        ".status.rejected { background: #EF4444; }\n"
        ".footer { text-align: center; color: #8A94A6; font-size: 12px;\n"
        "          padding: 16px; border-top: 1px solid #E2E8F0; }\n"
        "@media print { body { background: #FFFFFF; }\n"
        "                .sheet { box-shadow: none; margin: 0; } }\n"
        "</style>\n"
        "</head>\n"
        "<body>\n"
        "<div class=\"sheet\">\n"
        "<div class=\"banner\">\n"
        "  <h1>PARKY</h1>\n"
        "  <p>Smart Parking and Urban Mobility Management</p>\n"
        "</div>\n"
        "<div class=\"body\">\n"
        "  <h2>Reservation Receipt #%d</h2>\n"
        "  <table>\n"
        "    <tr><td class=\"label\">Citizen</td><td>", reservation->id,
        reservation->id);
    write_html_escaped(fp, citizenName);
    fprintf(fp, "</td></tr>\n"
                "    <tr><td class=\"label\">Parking</td><td>");
    write_html_escaped(fp, parkingName);
    fprintf(fp, "</td></tr>\n"
                "    <tr><td class=\"label\">Spot</td><td>");
    write_html_escaped(fp, spotText);
    fprintf(fp, "</td></tr>\n"
                "    <tr><td class=\"label\">Date</td><td>");
    write_html_escaped(fp, dateText);
    fprintf(fp, "</td></tr>\n"
                "    <tr><td class=\"label\">Time</td><td>");
    write_html_escaped(fp, timeText);
    fprintf(fp, "</td></tr>\n"
                "    <tr><td class=\"label\">Extra Service</td><td>");
    write_html_escaped(fp, extraServiceText);
    fprintf(fp, "</td></tr>\n"
                "    <tr><td class=\"label\">Status</td><td>"
                "<span class=\"status %s\">", statusClass);
    write_html_escaped(fp, statusText);
    fprintf(fp, "</span></td></tr>\n"
                "    <tr class=\"total\"><td class=\"label\">Total</td>"
                "<td>");
    write_html_escaped(fp, totalText);
    {
        char nowText[64];
        time_t now = time(NULL);
        struct tm tm_buf{};
        localtime_r(&now, &tm_buf);
        strftime(nowText, sizeof(nowText), "%Y-%m-%d %H:%M", &tm_buf);
        fprintf(fp, "</td></tr>\n"
                    "  </table>\n"
                    "</div>\n"
                    "<div class=\"footer\">Generated by PARKY on ");
        write_html_escaped(fp, nowText);
        fprintf(fp,
                " &mdash; Thank you for choosing PARKY.</div>\n"
                "</div>\n"
                "</body>\n"
                "</html>\n");
    }
    fclose(fp);
    show_dialog(NULL, GTK_MESSAGE_INFO, "Receipt exported",
                "The receipt was saved as a printable HTML file.");
    g_free(filename);
}


static gboolean on_citizen_realtime_tick(gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    int i;
    int isCitizen = 0;

    if (state == NULL || state->activeUserId <= 0 ||
        state->notebook == NULL) {
        if (state != NULL)
            state->citizenRefreshTimerId = 0;
        return FALSE;
    }
    for (i = 0; i < static_cast<int>(state->repo.getUsersPOD().size()); ++i) {
        if (state->repo.getUsersPOD()[i].id == state->activeUserId) {
            isCitizen = (state->repo.getUsersPOD()[i].role == USER_CITIZEN);
            break;
        }
    }
    if (!isCitizen) {
        state->citizenRefreshTimerId = 0;
        return FALSE;
    }
    /* Only reload while the Citizen dashboard is active */
    if (gtk_notebook_get_current_page(
            GTK_NOTEBOOK(state->notebook)) == 3 &&
        state->repo.load())
        refresh_citizen_tables(state);
    return TRUE;
}


void start_citizen_realtime_timer(AppContext *state)
{
    stop_citizen_realtime_timer(state);
    if (state != NULL)
        state->citizenRefreshTimerId =
            g_timeout_add(2000, on_citizen_realtime_tick, state);
}


void stop_citizen_realtime_timer(AppContext *state)
{
    if (state != NULL && state->citizenRefreshTimerId != 0) {
        g_source_remove(state->citizenRefreshTimerId);
        state->citizenRefreshTimerId = 0;
    }
}

/* Opens a modal calendar dialog and writes the chosen date as YYYY-MM-DD
   into the date display label (stored under "parky-date" GObject data). */

static void pick_date_clicked(GtkWidget *widget, gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    GtkWidget *dialog;
    GtkWidget *cal;
    GtkWidget *content;
    guint year = 0, month = 0, day = 0;
    char dateBuf[16];
    gint response;
    (void)widget;

    dialog = gtk_dialog_new_with_buttons(
        "Pick a Date",
        GTK_WINDOW(ui_main_window),
        static_cast<GtkDialogFlags>(GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT),
        "OK", GTK_RESPONSE_OK,
        "Cancel", GTK_RESPONSE_CANCEL,
        NULL);
    gtk_window_set_position(GTK_WINDOW(dialog),
                            GTK_WIN_POS_CENTER_ON_PARENT);
    gtk_window_set_resizable(GTK_WINDOW(dialog), FALSE);

    cal = gtk_calendar_new();
    gtk_calendar_set_display_options(GTK_CALENDAR(cal),
        static_cast<GtkCalendarDisplayOptions>(
            GTK_CALENDAR_SHOW_HEADING |
            GTK_CALENDAR_SHOW_DAY_NAMES));

    content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_container_set_border_width(GTK_CONTAINER(content), 12);
    gtk_box_pack_start(GTK_BOX(content), cal, TRUE, TRUE, 0);
    gtk_widget_show_all(dialog);

    response = gtk_dialog_run(GTK_DIALOG(dialog));
    if (response == GTK_RESPONSE_OK) {
        gtk_calendar_get_date(GTK_CALENDAR(cal), &year, &month, &day);
        snprintf(dateBuf, sizeof(dateBuf),
                 "%04u-%02u-%02u", year, month + 1, day);

        /* Store the string on the label widget for reserve_clicked to read */
        g_object_set_data_full(G_OBJECT(state->citizenDate),
                               "parky-date",
                               g_strdup(dateBuf), g_free);

        /* Update the visible label text */
        {
            char markup[64];
            snprintf(markup, sizeof(markup),
                     "<span foreground='#1B2A4A' weight='bold'>%s</span>",
                     dateBuf);
            gtk_label_set_markup(GTK_LABEL(state->citizenDate), markup);
        }
    }
    gtk_widget_destroy(dialog);
}

/* Called when the user clicks a row in the Available Parkings table.
   Sets citizenParking (hidden entry) and updates the booking card label. */

static void citizen_parking_row_selected(GtkTreeSelection *selection,
                                         gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *idText  = NULL;
    gchar *nameText = NULL;
    int parkingId;
    int i;
    char labelMarkup[256];

    if (!gtk_tree_selection_get_selected(selection, &model, &iter))
        return;
    gtk_tree_model_get(model, &iter, 0, &idText, 1, &nameText, -1);
    parkingId = idText != NULL ? atoi(idText) : 0;
    g_free(idText);

    /* Store the ID in the hidden entry so reserve_clicked can read it */
    if (state->citizenParking != NULL) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d", parkingId);
        gtk_entry_set_text(GTK_ENTRY(state->citizenParking), buf);
    }

    /* Update the "Selected:" label in the booking card */
    if (state->citizenSelectedLabel != NULL) {
        if (nameText != NULL && nameText[0] != '\0') {
            gchar *escaped = g_markup_escape_text(nameText, -1);
            snprintf(labelMarkup, sizeof(labelMarkup),
                     "<span foreground='#1B2A4A' weight='bold'>%s</span>",
                     escaped);
            g_free(escaped);
        } else {
            snprintf(labelMarkup, sizeof(labelMarkup),
                     "<span foreground='#8A94A6'>No parking selected</span>");
        }
        gtk_label_set_markup(GTK_LABEL(state->citizenSelectedLabel),
                             labelMarkup);
    }
    g_free(nameText);

    /* Refresh the Extra Service combo for the newly selected parking */
    if (state->citizenService != NULL) {
        int active = gtk_combo_box_get_active(
            GTK_COMBO_BOX(state->citizenService));
        gtk_list_store_clear(GTK_LIST_STORE(
            gtk_combo_box_get_model(
                GTK_COMBO_BOX(state->citizenService))));
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(state->citizenService),
                                  "No extra service");
        for (i = 0; i < static_cast<int>(state->repo.getServicesPOD().size()); ++i) {
            if (state->repo.getServicesPOD()[i].status == 1) {
                char svcLabel[PARKY_NAME_LENGTH + 20];
                char displayName[PARKY_NAME_LENGTH];
                /* Translate storage underscores to spaces */
                int k;
                for (k = 0; state->repo.getServicesPOD()[i].name[k] != '\0' &&
                            k < PARKY_NAME_LENGTH - 1; ++k) {
                    displayName[k] =
                        state->repo.getServicesPOD()[i].name[k] == '_' ?
                        ' ' : state->repo.getServicesPOD()[i].name[k];
                }
                displayName[k] = '\0';
                snprintf(svcLabel, sizeof(svcLabel), "%s (%.2f TND)",
                         displayName,
                         (double)state->repo.getServicesPOD()[i].price);
                gtk_combo_box_text_append_text(
                    GTK_COMBO_BOX_TEXT(state->citizenService), svcLabel);
            }
        }
        gtk_combo_box_set_active(GTK_COMBO_BOX(state->citizenService),
                                 active > 0 ? active : 0);
    }
    update_tariff(state);
}

/* Cancel Reservation button handler */

static void cancel_reservation_clicked(GtkWidget *widget,
                                        gpointer user_data)
{
    AppContext *state = (AppContext *)user_data;
    GtkWidget *resTree;
    GtkTreeSelection *sel;
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *txt = NULL;
    int resId = 0;
    int i, index = -1;
    (void)widget;

    resTree = gtk_bin_get_child(GTK_BIN(
        gtk_bin_get_child(GTK_BIN(state->citizenReservations))));
    sel   = gtk_tree_view_get_selection(GTK_TREE_VIEW(resTree));
    model = gtk_tree_view_get_model(GTK_TREE_VIEW(resTree));
    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) {
        show_message(state, GTK_MESSAGE_WARNING, "No reservation selected",
                     "Select a reservation from the list first.");
        return;
    }
    gtk_tree_model_get(model, &iter, 0, &txt, -1);
    resId = txt != NULL ? atoi(txt) : 0;
    g_free(txt);
    if (resId <= 0)
        return;

    /* Only allow cancellation of Pending reservations */
    for (i = 0; i < static_cast<int>(state->repo.getReservationsPOD().size()); ++i) {
        if (state->repo.getReservationsPOD()[i].id == resId) {
            if (state->repo.getReservationsPOD()[i].status != RESERVATION_PENDING) {
                show_message(state, GTK_MESSAGE_INFO,
                             "Cannot cancel",
                             "Only pending reservations can be cancelled.");
                return;
            }
            index = i;
            break;
        }
    }
    if (index < 0)
        return;

    if (show_dialog(NULL, GTK_MESSAGE_WARNING,
                    "Confirm cancel",
                    "Cancel this reservation? This action cannot be undone.")
            != GTK_RESPONSE_YES)
        return;

    if (state->citizen.cancelReservation(state->activeUserId, resId)) {
        show_message(state, GTK_MESSAGE_INFO, "Reservation cancelled",
                     "Your reservation was cancelled.");
        refresh_citizen_tables(state);
        refresh_admin_tables(state);
        refresh_agent_tables(state);
    }
}


GtkWidget *citizen_view(AppContext *state)
{
    /* ---- outer shell ---- */
    GtkWidget *box   = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *inner = gtk_notebook_new();
    GtkWidget *tabLabel;

    /* ---- Tab 1: Find & Book ---- */
    GtkWidget *findTab    = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    GtkWidget *filterBar  = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *splitPane  = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    GtkWidget *leftSide   = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
    GtkWidget *bookCard;        /* 290px right panel */
    GtkWidget *bookCardBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);

    /* Booking card widgets */
    GtkWidget *bookTitle     = gtk_label_new(NULL);
    GtkWidget *selectedLabel = gtk_label_new(NULL);
    GtkWidget *confirmBtn;

    /* ---- Tab 2: My Reservations ---- */
    GtkWidget *resTab  = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    GtkWidget *resActBar;
    GtkWidget *cancelBtn;

    /* ---- Tab 3: Reviews & Complaints ---- */
    GtkWidget *feedTab      = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 14);
    gtk_box_set_homogeneous(GTK_BOX(feedTab), TRUE);
    GtkWidget *reviewCard;
    GtkWidget *reviewCardBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *reviewTitle   = gtk_label_new(NULL);
    GtkWidget *reviewBtn;
    GtkWidget *complaintCard;
    GtkWidget *complaintCardBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    GtkWidget *complaintTitle   = gtk_label_new(NULL);
    GtkWidget *complaintBtn;
    GtkWidget *communityReviews;

    GtkListStore *store;
    GtkWidget    *tree;
    GtkTreeSelection *selection;
    GtkAdjustment *ratingAdj;
    GtkWidget *scroller;

    /* Column title arrays */
    const char *parkingTitles[] = {
        "ID", "Name", "Address / Zone", "Available", "Hourly Rate"
    };
    const char *resTitles[] = {
        "ID", "Parking", "Spot", "Date", "Time", "Total (TND)", "Status"
    };
    const char *reviewTitles[] = {"Rating", "Comment"};

    gtk_container_set_border_width(GTK_CONTAINER(box), 0);

    /* ================================================================
       HEADER
       ================================================================ */
    gtk_box_pack_start(GTK_BOX(box),
                       make_dashboard_header(state, "CITIZEN"),
                       FALSE, FALSE, 0);

    /* ================================================================
       TAB 1 — FIND & BOOK
       ================================================================ */
    gtk_container_set_border_width(GTK_CONTAINER(findTab), 8);

    /* Filter bar: leading icon + placeholder, consistent with the app. */
    gtk_box_pack_start(GTK_BOX(filterBar),
                       admin_panel_entry_row("system-search-symbolic",
                                             "Search parking name...",
                                             &state->citizenName),
                       TRUE, TRUE, 2);
    gtk_box_pack_start(GTK_BOX(filterBar),
                       admin_panel_entry_row("folder-symbolic",
                                             "Search address or zone...",
                                             &state->citizenAddress),
                       TRUE, TRUE, 2);
    state->citizenAvailable =
        gtk_check_button_new_with_label("Only available");
    gtk_box_pack_start(GTK_BOX(filterBar), state->citizenAvailable,
                       FALSE, FALSE, 2);
    {
        GtkWidget *clearBtn = make_icon_button("edit-clear-symbolic",
                                               "Clear filters");
        style_action_button(clearBtn, "#E2E8F0", "#CBD5E1", "#1B2A4A");
        g_signal_connect(clearBtn, "clicked",
                         G_CALLBACK(clear_filters_clicked), state);
        gtk_box_pack_start(GTK_BOX(filterBar), clearBtn,
                           FALSE, FALSE, 2);
    }
    gtk_box_pack_start(GTK_BOX(findTab), filterBar, FALSE, FALSE, 2);

    /* Live filter: re-run search on every keystroke or toggle */
    g_signal_connect(state->citizenName,    "changed",
                     G_CALLBACK(search_clicked), state);
    g_signal_connect(state->citizenAddress, "changed",
                     G_CALLBACK(search_clicked), state);
    g_signal_connect(state->citizenAvailable, "toggled",
                     G_CALLBACK(search_clicked), state);

    /* Left: header row (title left, matched-badge right) + parkings table */
    {
        GtkWidget *tableHeader = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        GtkWidget *tableTitle  = gtk_label_new(NULL);
        GtkWidget *badgeLbl    = gtk_label_new(NULL);
        GtkWidget *spacer      = gtk_label_new("");

        gtk_label_set_markup(GTK_LABEL(tableTitle),
            "<span foreground='#1B2A4A' weight='bold'>Available Parkings</span>");
        gtk_label_set_xalign(GTK_LABEL(tableTitle), 0.0);
        gtk_label_set_yalign(GTK_LABEL(tableTitle), 0.5);

        gtk_label_set_markup(GTK_LABEL(badgeLbl),
            "<span background='#E2E8F0' foreground='#475569'"
            " size='small'> — </span>");
        gtk_label_set_xalign(GTK_LABEL(badgeLbl), 1.0);
        gtk_label_set_yalign(GTK_LABEL(badgeLbl), 0.5);
        state->citizenSearchStatus = badgeLbl;

        gtk_box_pack_start(GTK_BOX(tableHeader), tableTitle,
                           FALSE, FALSE, 2);
        gtk_box_pack_start(GTK_BOX(tableHeader), spacer,
                           TRUE, TRUE, 0);
        gtk_box_pack_start(GTK_BOX(tableHeader), badgeLbl,
                           FALSE, FALSE, 2);
        gtk_box_pack_start(GTK_BOX(leftSide), tableHeader,
                           FALSE, FALSE, 2);
    }

    /* Available Parkings table (ID hidden col 0) */
    state->citizenParkings =
        make_tree_view("Available Parkings", &store, parkingTitles, 5);
    gtk_widget_set_size_request(state->citizenParkings, -1, 300);
    gtk_box_pack_start(GTK_BOX(leftSide), state->citizenParkings,
                       TRUE, TRUE, 0);

    /* Right: booking card — 290 px */
    gtk_container_set_border_width(GTK_CONTAINER(bookCardBox), 12);

    gtk_label_set_markup(GTK_LABEL(bookTitle),
        "<span foreground='#1B2A4A' size='large' weight='bold'>"
        "Book a Spot</span>");
    gtk_label_set_xalign(GTK_LABEL(bookTitle), 0.0);
    gtk_label_set_yalign(GTK_LABEL(bookTitle), 0.5);
    gtk_box_pack_start(GTK_BOX(bookCardBox), bookTitle, FALSE, FALSE, 2);

    /* Selected parking display */
    gtk_label_set_markup(GTK_LABEL(selectedLabel),
        "<span foreground='#8A94A6'>No parking selected</span>");
    gtk_label_set_xalign(GTK_LABEL(selectedLabel), 0.0);
    gtk_label_set_yalign(GTK_LABEL(selectedLabel), 0.5);
    gtk_label_set_line_wrap(GTK_LABEL(selectedLabel), TRUE);
    gtk_widget_set_size_request(selectedLabel, 250, -1);
    gtk_box_pack_start(GTK_BOX(bookCardBox), selectedLabel,
                       FALSE, FALSE, 2);
    state->citizenSelectedLabel = selectedLabel;

    /* Hidden GtkEntry for parking ID — never shown, just carries the value */
    state->citizenParking = gtk_entry_new();
    gtk_widget_set_no_show_all(state->citizenParking, TRUE);

    /* Hidden GtkEntry for hours — always "1", drives tariff calc */
    state->citizenHours = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(state->citizenHours), "1");
    gtk_widget_set_no_show_all(state->citizenHours, TRUE);

    /* Spot Number */
    gtk_box_pack_start(GTK_BOX(bookCardBox),
                       admin_panel_entry_row("view-list-symbolic",
                                             "Spot Number (optional)",
                                             &state->citizenSpot),
                       FALSE, FALSE, 2);

    /* Date — display label + calendar picker button */
    {
        GtkWidget *dateRow  = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
        GtkWidget *dateIcon = gtk_image_new_from_icon_name(
            "x-office-calendar-symbolic", GTK_ICON_SIZE_BUTTON);
        GtkWidget *dateLabel = gtk_label_new(NULL);
        GtkWidget *calBtn;
        char todayBuf[16];
        char todayMarkup[64];
        time_t now = time(NULL);
        struct tm tm_buf{};
        localtime_r(&now, &tm_buf);

        snprintf(todayBuf, sizeof(todayBuf), "%04d-%02d-%02d",
                 tm_buf.tm_year + 1900, tm_buf.tm_mon + 1, tm_buf.tm_mday);
        snprintf(todayMarkup, sizeof(todayMarkup),
                 "<span foreground='#1B2A4A' weight='bold'>%s</span>",
                 todayBuf);
        gtk_label_set_markup(GTK_LABEL(dateLabel), todayMarkup);
        gtk_label_set_xalign(GTK_LABEL(dateLabel), 0.0);
        gtk_label_set_yalign(GTK_LABEL(dateLabel), 0.5);

        /* Store today as the initial "parky-date" value */
        g_object_set_data_full(G_OBJECT(dateLabel), "parky-date",
                               g_strdup(todayBuf), g_free);
        state->citizenDate = dateLabel;

        calBtn = gtk_button_new();
        gtk_container_add(GTK_CONTAINER(calBtn),
            gtk_image_new_from_icon_name(
                "x-office-calendar-symbolic",
                GTK_ICON_SIZE_BUTTON));
        gtk_widget_set_size_request(calBtn, 32, 32);
        gtk_widget_set_tooltip_text(calBtn, "Pick Date");
        g_signal_connect(calBtn, "clicked",
                         G_CALLBACK(pick_date_clicked), state);

        gtk_box_pack_start(GTK_BOX(dateRow), dateIcon,
                           FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(dateRow), dateLabel,
                           TRUE, TRUE, 0);
        gtk_box_pack_start(GTK_BOX(dateRow), calBtn,
                           FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(bookCardBox), dateRow,
                           FALSE, FALSE, 2);
    }

    /* Time — clock icon + hour spin + ":" + minute spin */
    {
        GtkWidget *timeRow   = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
        GtkWidget *timeIcon  = gtk_image_new_from_icon_name(
            "preferences-system-time-symbolic",
            GTK_ICON_SIZE_BUTTON);
        GtkAdjustment *hourAdj = GTK_ADJUSTMENT(
            gtk_adjustment_new(8.0, 0.0, 23.0, 1.0, 1.0, 0.0));
        GtkAdjustment *minAdj  = GTK_ADJUSTMENT(
            gtk_adjustment_new(0.0, 0.0, 55.0, 5.0, 5.0, 0.0));
        GtkWidget *hourSpin  = gtk_spin_button_new(hourAdj, 1.0, 0);
        GtkWidget *colonLbl  = gtk_label_new(":");
        GtkWidget *minSpin   = gtk_spin_button_new(minAdj, 1.0, 0);

        gtk_spin_button_set_wrap(GTK_SPIN_BUTTON(hourSpin), TRUE);
        gtk_spin_button_set_wrap(GTK_SPIN_BUTTON(minSpin),  TRUE);
        gtk_entry_set_width_chars(GTK_ENTRY(hourSpin), 3);
        gtk_entry_set_width_chars(GTK_ENTRY(minSpin),  3);
        gtk_widget_set_size_request(hourSpin, 52, 32);
        gtk_widget_set_size_request(minSpin,  52, 32);

        state->citizenHourSpin   = hourSpin;
        state->citizenMinuteSpin = minSpin;
        /* citizenTime not used for reading; set NULL for safety */
        state->citizenTime = NULL;

        gtk_box_pack_start(GTK_BOX(timeRow), timeIcon,
                           FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(timeRow), hourSpin,
                           FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(timeRow), colonLbl,
                           FALSE, FALSE, 2);
        gtk_box_pack_start(GTK_BOX(timeRow), minSpin,
                           FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(bookCardBox), timeRow,
                           FALSE, FALSE, 2);
    }

    /* Extra service combo — populated dynamically on row-select */
    {
        GtkWidget *svcLbl = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(svcLbl),
            "<span foreground='#475569' size='small'"
            " weight='bold'>Extra Service</span>");
        gtk_label_set_xalign(GTK_LABEL(svcLbl), 0.0);
        gtk_label_set_yalign(GTK_LABEL(svcLbl), 0.5);
        gtk_box_pack_start(GTK_BOX(bookCardBox), svcLbl, FALSE, FALSE, 2);
    }
    state->citizenService = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(state->citizenService),
                              "No extra service");
    gtk_combo_box_set_active(GTK_COMBO_BOX(state->citizenService), 0);
    gtk_widget_set_size_request(state->citizenService, -1, 32);
    gtk_box_pack_start(GTK_BOX(bookCardBox), state->citizenService,
                       FALSE, FALSE, 2);

    /* Live tariff label */
    state->tariff = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(state->tariff),
        "<span foreground='#287A4D' weight='bold'>"
        "Estimated Tariff: 2.00 TND</span>");
    gtk_label_set_xalign(GTK_LABEL(state->tariff), 0.0);
    gtk_label_set_yalign(GTK_LABEL(state->tariff), 0.5);
    gtk_box_pack_start(GTK_BOX(bookCardBox), state->tariff,
                       FALSE, FALSE, 4);

    /* Confirm Booking button */
    confirmBtn = make_admin_action_button(
        "Confirm Booking", "emblem-ok-symbolic",
        "#287A4D", "#1A5C38", "#FFFFFF");
    gtk_widget_set_size_request(confirmBtn, -1, 40);
    gtk_box_pack_start(GTK_BOX(bookCardBox), confirmBtn,
                       FALSE, FALSE, 6);

    bookCard = make_admin_panel_card(bookCardBox, 290);
    gtk_paned_pack1(GTK_PANED(splitPane), leftSide,  TRUE,  FALSE);
    gtk_paned_pack2(GTK_PANED(splitPane), bookCard,  FALSE, FALSE);
    gtk_paned_set_position(GTK_PANED(splitPane), 840);
    gtk_box_pack_start(GTK_BOX(findTab), splitPane, TRUE, TRUE, 4);

    /* Connect Available Parkings row-selection */
    tree = gtk_bin_get_child(GTK_BIN(
        gtk_bin_get_child(GTK_BIN(state->citizenParkings))));
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(tree));
    g_signal_connect(selection, "changed",
                     G_CALLBACK(citizen_parking_row_selected), state);

    /* ================================================================
       TAB 2 — MY RESERVATIONS
       ================================================================ */
    gtk_container_set_border_width(GTK_CONTAINER(resTab), 8);

    state->citizenReservations =
        make_tree_view_markup("My Reservations", &store,
                              resTitles, 7, 6);
    gtk_widget_set_size_request(state->citizenReservations, -1, 340);
    gtk_box_pack_start(GTK_BOX(resTab), state->citizenReservations,
                       TRUE, TRUE, 0);

    /* Cancel action bar */
    resActBar  = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    cancelBtn  = make_admin_action_button(
        "Cancel Reservation", "process-stop-symbolic",
        "#B33A3A", "#8B2929", "#FFFFFF");
    gtk_widget_set_size_request(cancelBtn, 200, 36);
    state->citizenCancelBtn = cancelBtn;
    {
        GtkWidget *receiptBtn = make_admin_action_button(
            "Export Receipt (HTML)", "document-print-symbolic",
            "#E2E8F0", "#CBD5E1", "#1B2A4A");
        gtk_widget_set_size_request(receiptBtn, 200, 36);
        g_signal_connect(receiptBtn, "clicked",
                         G_CALLBACK(export_receipt_clicked), state);
        gtk_widget_set_halign(cancelBtn, GTK_ALIGN_START);
        gtk_box_pack_start(GTK_BOX(resActBar), cancelBtn,
                           FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(resActBar), receiptBtn,
                           FALSE, FALSE, 0);
        {
            GtkWidget *hint = gtk_label_new(NULL);
            gtk_label_set_markup(GTK_LABEL(hint),
                "<span foreground='#475569' size='small'>"
                "Only pending reservations can be cancelled."
                "</span>");
            gtk_box_pack_start(GTK_BOX(resActBar), hint,
                               FALSE, FALSE, 8);
        }
    }
    gtk_box_pack_start(GTK_BOX(resTab), resActBar, FALSE, FALSE, 4);

    /* ================================================================
       TAB 3 — REVIEWS & COMPLAINTS
       ================================================================ */
    gtk_container_set_border_width(GTK_CONTAINER(feedTab), 8);

    /* -- Submit Review card -- */
    gtk_container_set_border_width(GTK_CONTAINER(reviewCardBox), 12);
    gtk_label_set_markup(GTK_LABEL(reviewTitle),
        "<span foreground='#1B2A4A' size='large' weight='bold'>"
        "Submit a Review</span>");
    gtk_label_set_xalign(GTK_LABEL(reviewTitle), 0.0);
    gtk_label_set_yalign(GTK_LABEL(reviewTitle), 0.5);
    gtk_box_pack_start(GTK_BOX(reviewCardBox), reviewTitle,
                       FALSE, FALSE, 2);

    /* Parking dropdown replacing raw ID */
    {
        GtkWidget *pickLbl = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(pickLbl),
            "<span foreground='#475569' size='small'"
            " weight='bold'>Select Parking</span>");
        gtk_label_set_xalign(GTK_LABEL(pickLbl), 0.0);
        gtk_label_set_yalign(GTK_LABEL(pickLbl), 0.5);
        gtk_box_pack_start(GTK_BOX(reviewCardBox), pickLbl,
                           FALSE, FALSE, 2);
    }
    state->reviewParkingCombo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(state->reviewParkingCombo),
                              "Select a parking...");
    {
        int pi;
        char displayName[PARKY_NAME_LENGTH];
        for (pi = 0; pi < static_cast<int>(state->repo.getParkingsPOD().size()); ++pi) {
            format_display_text(displayName, sizeof(displayName),
                                state->repo.getParkingsPOD()[pi].name);
            gtk_combo_box_text_append_text(
                GTK_COMBO_BOX_TEXT(state->reviewParkingCombo),
                displayName);
        }
    }
    gtk_combo_box_set_active(GTK_COMBO_BOX(state->reviewParkingCombo), 0);
    gtk_widget_set_size_request(state->reviewParkingCombo, -1, 32);
    gtk_box_pack_start(GTK_BOX(reviewCardBox), state->reviewParkingCombo,
                       FALSE, FALSE, 2);

    /* Rating spin */
    {
        GtkWidget *ratLbl = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(ratLbl),
            "<span foreground='#475569' size='small'"
            " weight='bold'>Rating (1–5)</span>");
        gtk_label_set_xalign(GTK_LABEL(ratLbl), 0.0);
        gtk_label_set_yalign(GTK_LABEL(ratLbl), 0.5);
        gtk_box_pack_start(GTK_BOX(reviewCardBox), ratLbl,
                           FALSE, FALSE, 2);
    }
    ratingAdj = GTK_ADJUSTMENT(gtk_adjustment_new(5, 1, 5, 1, 1, 0));
    state->reviewRating = gtk_spin_button_new(ratingAdj, 1, 0);
    gtk_widget_set_size_request(state->reviewRating, -1, 32);
    gtk_box_pack_start(GTK_BOX(reviewCardBox), state->reviewRating,
                       FALSE, FALSE, 2);

    /* Comment text area */
    {
        GtkWidget *comLbl = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(comLbl),
            "<span foreground='#475569' size='small'"
            " weight='bold'>Comment</span>");
        gtk_label_set_xalign(GTK_LABEL(comLbl), 0.0);
        gtk_label_set_yalign(GTK_LABEL(comLbl), 0.5);
        gtk_box_pack_start(GTK_BOX(reviewCardBox), comLbl,
                           FALSE, FALSE, 2);
    }
    state->reviewComment = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(state->reviewComment),
                                GTK_WRAP_WORD);
    gtk_style_context_add_class(
        gtk_widget_get_style_context(state->reviewComment),
        "form-textview");
    scroller = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroller),
                                   GTK_POLICY_AUTOMATIC,
                                   GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(scroller, -1, 120);
    gtk_container_add(GTK_CONTAINER(scroller), state->reviewComment);
    gtk_frame_set_shadow_type(GTK_FRAME(
        gtk_frame_new(NULL)), GTK_SHADOW_IN);
    gtk_box_pack_start(GTK_BOX(reviewCardBox), scroller,
                       TRUE, TRUE, 2);

    reviewBtn = make_admin_action_button(
        "Submit Review", "document-edit-symbolic",
        "#1F5FBF", "#174AA0", "#FFFFFF");
    gtk_widget_set_size_request(reviewBtn, -1, 36);
    {
        gtk_widget_set_halign(reviewBtn, GTK_ALIGN_CENTER);
        gtk_box_pack_start(GTK_BOX(reviewCardBox), reviewBtn,
                           FALSE, FALSE, 6);
    }
    reviewCard = make_admin_panel_card(reviewCardBox, -1);
    gtk_box_pack_start(GTK_BOX(feedTab), reviewCard, TRUE, TRUE, 0);

    /* -- Submit Complaint card -- */
    gtk_container_set_border_width(GTK_CONTAINER(complaintCardBox), 12);
    gtk_label_set_markup(GTK_LABEL(complaintTitle),
        "<span foreground='#1B2A4A' size='large' weight='bold'>"
        "Report a Complaint</span>");
    gtk_label_set_xalign(GTK_LABEL(complaintTitle), 0.0);
    gtk_label_set_yalign(GTK_LABEL(complaintTitle), 0.5);
    gtk_box_pack_start(GTK_BOX(complaintCardBox), complaintTitle,
                       FALSE, FALSE, 2);

    gtk_box_pack_start(GTK_BOX(complaintCardBox),
                       admin_panel_entry_row("dialog-warning-symbolic",
                                             "Subject",
                                             &state->complaintSubject),
                       FALSE, FALSE, 2);

    {
        GtkWidget *descLbl = gtk_label_new(NULL);
        gtk_label_set_markup(GTK_LABEL(descLbl),
            "<span foreground='#475569' size='small'"
            " weight='bold'>Description</span>");
        gtk_label_set_xalign(GTK_LABEL(descLbl), 0.0);
        gtk_label_set_yalign(GTK_LABEL(descLbl), 0.5);
        gtk_box_pack_start(GTK_BOX(complaintCardBox), descLbl,
                           FALSE, FALSE, 2);
    }
    state->complaintText = gtk_text_view_new();
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(state->complaintText),
                                GTK_WRAP_WORD);
    gtk_style_context_add_class(
        gtk_widget_get_style_context(state->complaintText),
        "form-textview");
    {
        GtkWidget *cmpScroller = gtk_scrolled_window_new(NULL, NULL);
        gtk_scrolled_window_set_policy(
            GTK_SCROLLED_WINDOW(cmpScroller),
            GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
        gtk_widget_set_size_request(cmpScroller, -1, 120);
        gtk_container_add(GTK_CONTAINER(cmpScroller),
                          state->complaintText);
        gtk_box_pack_start(GTK_BOX(complaintCardBox), cmpScroller,
                           TRUE, TRUE, 2);
    }

    complaintBtn = make_admin_action_button(
        "Submit Complaint", "dialog-warning-symbolic",
        "#B33A3A", "#8B2929", "#FFFFFF");
    gtk_widget_set_size_request(complaintBtn, -1, 36);
    {
        gtk_widget_set_halign(complaintBtn, GTK_ALIGN_CENTER);
        gtk_box_pack_start(GTK_BOX(complaintCardBox), complaintBtn,
                           FALSE, FALSE, 6);
    }
    complaintCard = make_admin_panel_card(complaintCardBox, -1);
    gtk_box_pack_start(GTK_BOX(feedTab), complaintCard, TRUE, TRUE, 0);

    /* -- Community Reviews table -- */
    communityReviews =
        make_tree_view("Community Reviews", &store, reviewTitles, 2);
    state->citizenReviews = communityReviews;
    gtk_box_pack_start(GTK_BOX(feedTab), communityReviews,
                       TRUE, TRUE, 0);

    /* ================================================================
       Assemble notebook — 3 tabs, all with gtk_widget_show_all labels
       ================================================================ */
    tabLabel = make_stock_tab("Find & Book", "system-search-symbolic");
    gtk_widget_show_all(tabLabel);
    gtk_notebook_append_page(GTK_NOTEBOOK(inner), findTab, tabLabel);

    tabLabel = make_stock_tab("My Reservations", "emblem-ok-symbolic");
    gtk_widget_show_all(tabLabel);
    gtk_notebook_append_page(GTK_NOTEBOOK(inner), resTab, tabLabel);

    tabLabel = make_stock_tab("Reviews & Complaints", "document-edit-symbolic");
    gtk_widget_show_all(tabLabel);
    gtk_notebook_append_page(GTK_NOTEBOOK(inner), feedTab, tabLabel);

    gtk_notebook_set_scrollable(GTK_NOTEBOOK(inner), TRUE);
    gtk_container_set_border_width(GTK_CONTAINER(inner), 4);
    gtk_box_pack_start(GTK_BOX(box), inner, TRUE, TRUE, 0);

    /* ================================================================
       Signal connections
       ================================================================ */
    g_signal_connect(confirmBtn,  "clicked",
                     G_CALLBACK(reserve_clicked),    state);
    g_signal_connect(cancelBtn,   "clicked",
                     G_CALLBACK(cancel_reservation_clicked), state);
    g_signal_connect(reviewBtn,   "clicked",
                     G_CALLBACK(review_clicked),     state);
    g_signal_connect(complaintBtn,"clicked",
                     G_CALLBACK(complaint_clicked),  state);
    g_signal_connect(state->citizenService, "changed",
                     G_CALLBACK(tariff_changed),     state);

    /* ================================================================
       Initial populate
       ================================================================ */
    update_tariff(state);
    refresh_citizen_tables(state);
    return box;
}

