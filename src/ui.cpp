/* ui.cpp - PARKY UI shell: 1180x740 main window, top session header with
 * sign-out, and the role-based view switcher. */
#include "ui_internal.hpp"

#include <cstdio>
#include <cstring>

/* Human-readable display formatting: turns storage underscores into
   spaces for parking names, zones, and review comments. Storage values
   in the binary .dat files are never altered. */
void format_display_text(char *dst, size_t size, const char *src)
{
    size_t i = 0;
    if (size == 0)
        return;
    if (src == NULL) {
        dst[0] = '\0';
        return;
    }
    while (src[i] != '\0' && i + 1 < size) {
        dst[i] = (src[i] == '_') ? ' ' : src[i];
        ++i;
    }
    dst[i] = '\0';
}


static void sign_out(AppContext *state)
{
    stop_agent_realtime_timer(state);
    stop_admin_realtime_timer(state);
    stop_citizen_realtime_timer(state);
    state->activeUserId = 0;
    refresh_dashboard_identity(state);
    gtk_entry_set_text(GTK_ENTRY(state->loginEmail), "");
    gtk_entry_set_text(GTK_ENTRY(state->loginPassword), "");
    set_page(state, 0);
}


static void sign_out_clicked(GtkWidget *widget, gpointer user_data)
{
    (void)widget;
    sign_out(static_cast<AppContext *>(user_data));
}


GtkWidget *make_dashboard_header(AppContext *state, const char *role)
{
    GtkWidget *event = gtk_event_box_new();
    GtkWidget *header = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *brand = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *spacer = gtk_label_new("");
    GtkWidget *profile = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GdkPixbuf *logoPixbuf = load_parky_logo();
    GtkWidget *brandTitle = gtk_label_new(NULL);
    GtkWidget *brandText = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *avatar;
    GtkWidget *identity = gtk_label_new("User");
    GtkWidget *badge = gtk_label_new(role);
    GtkWidget *signOut = make_icon_button("system-log-out-symbolic", "Sign Out");
    const char *name = "Guest";
    char identityText[128];
    char badgeMarkup[192];
    char identityMarkup[192];
    const char *badgeColor;
    int i;
    int loadedAvatar = 0;
    if (logoPixbuf == NULL)
        logoPixbuf = make_parky_logo();
    avatar = gtk_image_new_from_pixbuf(logoPixbuf);
    gtk_widget_set_size_request(avatar, 36, 36);
    gtk_widget_set_name(event, "parky-header");
    gtk_container_set_border_width(GTK_CONTAINER(header), 8);
    gtk_widget_set_size_request(avatar, 36, 36);

    const auto &users = state->repo.getUsersPOD();
    for (i = 0; i < static_cast<int>(users.size()); ++i) {
        if (users[i].id == state->activeUserId) {
            name = users[i].name;
            if (users[i].avatarPath[0] != '\0') {
                GdkPixbuf *sessionPixbuf =
                    gdk_pixbuf_new_from_file_at_scale(
                        users[i].avatarPath,
                        36, 36, TRUE, NULL);
                if (sessionPixbuf != NULL) {
                    gtk_image_set_from_pixbuf(GTK_IMAGE(avatar),
                                              sessionPixbuf);
                    loadedAvatar = 1;
                    g_object_unref(sessionPixbuf);
                }
            }
            break;
        }
    }
    if (!loadedAvatar) {
        GdkPixbuf *defaultAvatar = make_default_avatar(name);
        gtk_image_set_from_pixbuf(GTK_IMAGE(avatar), defaultAvatar);
        g_object_unref(defaultAvatar);
    }
    snprintf(identityText, sizeof(identityText),
             "Signed in: %s", name);
    snprintf(identityMarkup, sizeof(identityMarkup),
             "<span foreground='white' weight='bold'>%s</span>",
             identityText);
    gtk_label_set_markup(GTK_LABEL(identity), identityMarkup);
    badgeColor = strcmp(role, "ADMIN") == 0 ? "#1F5FBF" :
                 strcmp(role, "AGENT") == 0 ? "#287A4D" : "#8A5A00";
    snprintf(badgeMarkup, sizeof(badgeMarkup),
             "<span background='%s' foreground='white' weight='bold'>  %s  </span>",
             badgeColor, role);
    gtk_label_set_markup(GTK_LABEL(badge), badgeMarkup);
    if (strcmp(role, "ADMIN") == 0) state->adminIdentity = identity;
    else if (strcmp(role, "AGENT") == 0) state->agentIdentity = NULL;
    else state->citizenIdentity = identity;
    {
        GdkPixbuf *brandLogoPixbuf = gdk_pixbuf_scale_simple(
            logoPixbuf, 44, 44, GDK_INTERP_BILINEAR);
        GtkWidget *brandLogo =
            gtk_image_new_from_pixbuf(brandLogoPixbuf);
        gtk_label_set_markup(GTK_LABEL(brandTitle),
            "<span foreground='white' size='large' weight='bold'>PARKY</span>\n"
            "<span foreground='#E5EAF3' size='small'>"
            "Smart Parking and Urban Mobility Management</span>");
        gtk_box_pack_start(GTK_BOX(brandText), brandTitle,
                           FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(brand), brandLogo,
                           FALSE, FALSE, 0);
        gtk_box_pack_start(GTK_BOX(brand), brandText,
                           FALSE, FALSE, 4);
        g_object_unref(brandLogoPixbuf);
    }
    gtk_box_pack_start(GTK_BOX(header), brand, FALSE, FALSE, 8);
    gtk_box_pack_start(GTK_BOX(header), spacer, TRUE, TRUE, 0);
    /* For CITIZEN: show only badge + sign-out (no avatar or name text) */
    gtk_box_pack_start(GTK_BOX(profile), badge, FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(profile), signOut, FALSE, FALSE, 4);
    gtk_box_pack_start(GTK_BOX(header), profile, FALSE, FALSE, 8);
    style_button(signOut, "#F4F7FB", "#1B2A4A");
    gtk_container_add(GTK_CONTAINER(event), header);
    g_object_unref(logoPixbuf);
    g_signal_connect(signOut, "clicked",
                     G_CALLBACK(sign_out_clicked), state);
    return event;
}


void refresh_dashboard_identity(AppContext *state)
{
    char identityText[128];
    char identityMarkup[192];
    const char *name = "Guest";
    const auto &users = state->repo.getUsersPOD();
    for (size_t i = 0; i < users.size(); ++i) {
        if (users[i].id == state->activeUserId) {
            name = users[i].name;
            break;
        }
    }
    snprintf(identityText, sizeof(identityText), "Signed in: %s", name);
    snprintf(identityMarkup, sizeof(identityMarkup),
             "<span foreground='white' weight='bold'>%s</span>",
             identityText);
    if (state->adminIdentity != NULL)
        gtk_label_set_markup(GTK_LABEL(state->adminIdentity), identityMarkup);
    if (state->agentIdentity != NULL)
        gtk_label_set_markup(GTK_LABEL(state->agentIdentity), identityMarkup);
    if (state->citizenIdentity != NULL)
        gtk_label_set_markup(GTK_LABEL(state->citizenIdentity), identityMarkup);
}


void set_page(AppContext *state, int page)
{
    int role = 0;
    const auto &users = state->repo.getUsersPOD();

    for (size_t i = 0; i < users.size(); ++i) {
        if (users[i].id == state->activeUserId) {
            role = users[i].role;
            break;
        }
    }
    if (page == 0) {
        gtk_notebook_set_current_page(GTK_NOTEBOOK(state->notebook), 0);
    } else if (page == 4) {
        gtk_notebook_set_current_page(GTK_NOTEBOOK(state->notebook), 4);
    } else if (page == 1 && role == USER_ADMIN) {
        gtk_notebook_set_current_page(GTK_NOTEBOOK(state->notebook), 1);
    } else if (page == 2 && role == USER_AGENT) {
        gtk_notebook_set_current_page(GTK_NOTEBOOK(state->notebook), 2);
    } else if (page == 3 && role == USER_CITIZEN) {
        gtk_notebook_set_current_page(GTK_NOTEBOOK(state->notebook), 3);
    }
}


static void on_window_destroy(GtkWidget *widget, gpointer user_data)
{
    (void)widget;
    AppContext *state = static_cast<AppContext *>(user_data);
    stop_agent_realtime_timer(state);
    stop_admin_realtime_timer(state);
    stop_citizen_realtime_timer(state);
    gtk_main_quit();
}


int ui_run(AppContext &state, int argc, char **argv)
{
    GtkWidget *window;

    gtk_init(&argc, &argv);
    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    ui_main_window = window;
    gtk_window_set_title(GTK_WINDOW(window), "Parky");
    gtk_window_set_default_size(GTK_WINDOW(window), 1180, 740);
    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);
    gtk_container_set_border_width(GTK_CONTAINER(window), 8);
    g_signal_connect(window, "destroy", G_CALLBACK(on_window_destroy), &state);

    state.notebook = gtk_notebook_new();
    gtk_notebook_set_show_tabs(GTK_NOTEBOOK(state.notebook), FALSE);
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(state.notebook), TRUE);
    gtk_notebook_append_page(GTK_NOTEBOOK(state.notebook),
                             login_view(&state),
                             make_stock_tab("Login",
                                            "dialog-password-symbolic"));
    gtk_notebook_append_page(GTK_NOTEBOOK(state.notebook),
                             admin_view(&state),
                             make_stock_tab("Admin",
                                            "dialog-password-symbolic"));
    gtk_notebook_append_page(GTK_NOTEBOOK(state.notebook),
                             agent_view(&state),
                             make_stock_tab("Agent", "document-edit-symbolic"));
    gtk_notebook_append_page(GTK_NOTEBOOK(state.notebook),
                             citizen_view(&state),
                             make_stock_tab("Citizen",
                                            "dialog-password-symbolic"));
    gtk_notebook_append_page(GTK_NOTEBOOK(state.notebook),
                             signup_view(&state),
                             make_stock_tab("Sign Up",
                                            "list-add-symbolic"));

    {
        GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
        gtk_box_pack_start(GTK_BOX(root), state.notebook, TRUE, TRUE, 0);
        gtk_container_add(GTK_CONTAINER(window), root);
        state.root = root;
    }

    gtk_widget_set_name(window, "parky-window");
    load_parky_css();
    gtk_widget_show_all(window);
    gtk_main();
    return 0;
}