/* ui.cpp - PARKY GTK 4 shell: 1180x740 main window, top session header with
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
    gtk_editable_set_text(GTK_EDITABLE(state->loginEmail), "");
    gtk_editable_set_text(GTK_EDITABLE(state->loginPassword), "");
    set_page(state, 0);
}


static void sign_out_clicked(GtkButton *button, gpointer user_data)
{
    (void)button;
    sign_out(static_cast<AppContext *>(user_data));
}


GtkWidget *make_dashboard_header(AppContext *state, const char *role)
{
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
    gtk_widget_set_name(header, "parky-header");
    gtk_widget_set_margin_start(header, 8);
    gtk_widget_set_margin_end(header, 8);
    gtk_widget_set_margin_top(header, 8);
    gtk_widget_set_margin_bottom(header, 8);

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
    std::snprintf(identityText, sizeof(identityText),
                  "Signed in: %s", name);
    std::snprintf(identityMarkup, sizeof(identityMarkup),
                  "<span foreground='white' weight='bold'>%s</span>",
                  identityText);
    gtk_label_set_markup(GTK_LABEL(identity), identityMarkup);
    badgeColor = std::strcmp(role, "ADMIN") == 0 ? "#1F5FBF" :
                 std::strcmp(role, "AGENT") == 0 ? "#287A4D" : "#8A5A00";
    std::snprintf(badgeMarkup, sizeof(badgeMarkup),
                  "<span background='%s' foreground='white' weight='bold'>  %s  </span>",
                  badgeColor, role);
    gtk_label_set_markup(GTK_LABEL(badge), badgeMarkup);
    if (std::strcmp(role, "ADMIN") == 0) state->adminIdentity = identity;
    else if (std::strcmp(role, "AGENT") == 0) state->agentIdentity = NULL;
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
        gtk_box_append(GTK_BOX(brandText), brandTitle);
        gtk_box_append(GTK_BOX(brand), brandLogo);
        gtk_box_append(GTK_BOX(brand), brandText);
        g_object_unref(brandLogoPixbuf);
    }
    gtk_box_append(GTK_BOX(header), brand);
    gtk_widget_set_hexpand(spacer, TRUE);
    gtk_box_append(GTK_BOX(header), spacer);
    gtk_box_append(GTK_BOX(profile), badge);
    gtk_box_append(GTK_BOX(profile), signOut);
    gtk_box_append(GTK_BOX(header), profile);
    style_button(signOut, "#F4F7FB", "#1B2A4A");
    g_object_unref(logoPixbuf);
    g_signal_connect(signOut, "clicked",
                     G_CALLBACK(sign_out_clicked), state);
    return header;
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
    std::snprintf(identityText, sizeof(identityText), "Signed in: %s", name);
    std::snprintf(identityMarkup, sizeof(identityMarkup),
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


static gboolean on_window_close_request(GtkWindow *window, gpointer user_data)
{
    (void)window;
    AppContext *state = static_cast<AppContext *>(user_data);
    stop_agent_realtime_timer(state);
    stop_admin_realtime_timer(state);
    stop_citizen_realtime_timer(state);
    return FALSE;
}


void ui_on_activate(GtkApplication *app, AppContext *state)
{
    GtkWidget *window = gtk_application_window_new(app);

    ui_main_window = window;
    gtk_window_set_title(GTK_WINDOW(window), "Parky");
    gtk_window_set_default_size(GTK_WINDOW(window), 1180, 740);
    g_signal_connect(window, "close-request",
                     G_CALLBACK(on_window_close_request), state);

    state->notebook = gtk_notebook_new();
    gtk_notebook_set_show_tabs(GTK_NOTEBOOK(state->notebook), FALSE);
    gtk_notebook_set_scrollable(GTK_NOTEBOOK(state->notebook), TRUE);
    gtk_notebook_append_page(GTK_NOTEBOOK(state->notebook),
                             login_view(state),
                             make_stock_tab("Login",
                                            "dialog-password-symbolic"));
    gtk_notebook_append_page(GTK_NOTEBOOK(state->notebook),
                             admin_view(state),
                             make_stock_tab("Admin",
                                            "dialog-password-symbolic"));
    gtk_notebook_append_page(GTK_NOTEBOOK(state->notebook),
                             agent_view(state),
                             make_stock_tab("Agent", "document-edit-symbolic"));
    gtk_notebook_append_page(GTK_NOTEBOOK(state->notebook),
                             citizen_view(state),
                             make_stock_tab("Citizen",
                                            "dialog-password-symbolic"));
    gtk_notebook_append_page(GTK_NOTEBOOK(state->notebook),
                             signup_view(state),
                             make_stock_tab("Sign Up",
                                            "list-add-symbolic"));

    {
        GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
        gtk_widget_set_hexpand(state->notebook, TRUE);
        gtk_widget_set_vexpand(state->notebook, TRUE);
        gtk_box_append(GTK_BOX(root), state->notebook);
        gtk_window_set_child(GTK_WINDOW(window), root);
        state->root = root;
    }

    gtk_widget_set_name(window, "parky-window");
    load_parky_css();
    gtk_window_present(GTK_WINDOW(window));
}