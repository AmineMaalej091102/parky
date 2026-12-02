/* ui_auth.cpp - PARKY sign-in and sign-up views with the live password
 * strength meter (GTK 4). */
#include "ui_internal.hpp"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>

static int password_strength(const char *pw);

static int contains_auth_delimiter(const char *text)
{
    for (; *text != '\0'; ++text) {
        if (std::isspace(static_cast<unsigned char>(*text)) || *text == '|' ||
            *text == '\n' || *text == '\r' || *text == '\t') {
            return 1;
        }
    }
    return 0;
}


int valid_auth_field(const char *text)
{
    const char *cursor;
    int length = 0;
    int hasContent = 0;

    if (text == NULL) {
        return 0;
    }
    for (cursor = text; *cursor != '\0'; ++cursor) {
        if (!std::isspace(static_cast<unsigned char>(*cursor))) {
            ++hasContent;
        }
        ++length;
    }
    return length >= 3 && hasContent > 0 &&
           !contains_auth_delimiter(text);
}


int valid_email(const char *email)
{
    return valid_auth_field(email) &&
           std::strchr(email, '@') != NULL &&
           std::strchr(email, '.') != NULL;
}


static GtkWidget *account_entry_row(const char *iconName,
                                    GtkWidget **entry)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *icon = gtk_image_new_from_icon_name(iconName);
    GtkWidget *text = gtk_entry_new();
    gtk_widget_set_size_request(icon, 20, 20);
    gtk_widget_set_size_request(text, 300, 38);
    gtk_entry_set_alignment(GTK_ENTRY(text), 0.5);
    gtk_entry_set_visibility(GTK_ENTRY(text), TRUE);
    gtk_widget_set_halign(box, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(box), icon);
    gtk_box_append(GTK_BOX(box), text);
    *entry = text;
    return box;
}


static GtkWidget *make_auth_row(const char *iconName,
                                const char *placeholder,
                                GtkWidget **entry,
                                GtkSizeGroup *sizeGroup)
{
    GtkWidget *row = account_entry_row(iconName, entry);
    GtkWidget *text = *entry;
    gtk_widget_set_size_request(text, 300, 38);
    if (sizeGroup != NULL)
        gtk_size_group_add_widget(sizeGroup, text);
    gtk_entry_set_placeholder_text(GTK_ENTRY(text), placeholder);
    return row;
}


static GtkWidget *rounded_card(int width)
{
    GtkWidget *card = gtk_frame_new(NULL);
    GtkWidget *inner = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    gtk_widget_set_name(card, "auth-card");
    gtk_widget_set_size_request(card, width, -1);
    gtk_widget_set_margin_top(inner, 28);
    gtk_widget_set_margin_bottom(inner, 28);
    gtk_widget_set_margin_start(inner, 28);
    gtk_widget_set_margin_end(inner, 28);
    gtk_frame_set_child(GTK_FRAME(card), inner);
    return card;
}

static GtkWidget *rounded_card_inner(GtkWidget *card)
{
    return gtk_frame_get_child(GTK_FRAME(card));
}


static GtkWidget *compact_auth_button(const char *label,
                                      const char *iconName,
                                      const char *accentHex)
{
    GtkWidget *button = make_stock_button(label, iconName);
    style_button_colors(button, accentHex, accentHex, "#FFFFFF");
    gtk_widget_set_size_request(button, 180, 38);
    return button;
}


static GtkWidget *make_auth_hero(void)
{
    GtkWidget *hero = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    GdkPixbuf *logo = load_parky_logo();
    GtkWidget *logoImage;
    GtkWidget *line1 = gtk_label_new(
        "Find, reserve, and manage urban parking spaces in seconds.");
    GtkWidget *line2 = gtk_label_new(
        "Real-time spot availability and on-demand car services.");
    if (logo == NULL)
        logo = make_parky_logo();
    {
        GdkPixbuf *scaled = gdk_pixbuf_scale_simple(logo, 64, 64,
                                                    GDK_INTERP_BILINEAR);
        g_object_unref(logo);
        logo = scaled;
    }
    logoImage = gtk_image_new_from_pixbuf(logo);
    gtk_label_set_xalign(GTK_LABEL(line1), 0.5);
    gtk_label_set_yalign(GTK_LABEL(line1), 0.5);
    gtk_label_set_xalign(GTK_LABEL(line2), 0.5);
    gtk_label_set_yalign(GTK_LABEL(line2), 0.5);
    gtk_label_set_wrap(GTK_LABEL(line1), TRUE);
    gtk_label_set_wrap(GTK_LABEL(line2), TRUE);
    gtk_label_set_justify(GTK_LABEL(line1), GTK_JUSTIFY_CENTER);
    gtk_label_set_justify(GTK_LABEL(line2), GTK_JUSTIFY_CENTER);
    gtk_widget_set_size_request(line1, 480, -1);
    gtk_widget_set_size_request(line2, 480, -1);
    gtk_box_append(GTK_BOX(hero), logoImage);
    gtk_box_append(GTK_BOX(hero), line1);
    gtk_box_append(GTK_BOX(hero), line2);
    gtk_widget_set_halign(hero, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(hero, GTK_ALIGN_CENTER);
    g_object_unref(logo);
    return hero;
}


static void load_profile_image(AppContext *state)
{
    int i;
    const char *path = NULL;
    GdkPixbuf *pixbuf;

    if (state->profileImage == NULL)
        return;
    const auto &users = state->repo.getUsersPOD();
    for (i = 0; i < static_cast<int>(users.size()); ++i) {
        if (users[i].id == state->activeUserId) {
            path = users[i].avatarPath;
            break;
        }
    }
    if (path != NULL && path[0] != '\0') {
        pixbuf = gdk_pixbuf_new_from_file_at_scale(
            path, 96, 96, TRUE, NULL);
        if (pixbuf != NULL) {
            gtk_image_set_from_pixbuf(GTK_IMAGE(state->profileImage),
                                      pixbuf);
            g_object_unref(pixbuf);
            return;
        }
    }
    {
        GdkPixbuf *defaultAvatar = make_default_avatar("U");
        gtk_image_set_from_pixbuf(GTK_IMAGE(state->profileImage),
                                  defaultAvatar);
        g_object_unref(defaultAvatar);
    }
}


static void choose_profile_photo_response(GtkNativeDialog *native,
                                          int response,
                                          gpointer user_data)
{
    AppContext *state = static_cast<AppContext *>(user_data);
    if (response == GTK_RESPONSE_ACCEPT) {
        GFile *file = gtk_file_chooser_get_file(GTK_FILE_CHOOSER(native));
        char *selected = g_file_get_path(file);
        g_object_unref(file);
        if (selected != NULL) {
            FILE *source;
            FILE *destination;
            char target[128];
            char buffer[4096];
            size_t count;
            int i;

            mkdir("data/avatars", S_IRWXU);
            std::snprintf(target, sizeof(target),
                          "data/avatars/user-%d.jpg", state->activeUserId);
            source = std::fopen(selected, "rb");
            destination = source != NULL ? std::fopen(target, "wb") : NULL;
            if (source != NULL && destination != NULL) {
                while ((count = std::fread(buffer, 1, sizeof(buffer), source)) > 0)
                    std::fwrite(buffer, 1, count, destination);
                std::fclose(source);
                std::fclose(destination);
                auto &users = state->repo.getUsersPOD();
                for (i = 0; i < static_cast<int>(users.size()); ++i) {
                    if (users[i].id == state->activeUserId) {
                        std::snprintf(users[i].avatarPath,
                                      sizeof(users[i].avatarPath),
                                      "%s", target);
                        break;
                    }
                }
                if (state->repo.save())
                    show_message(state, GTK_MESSAGE_INFO,
                                 "Profile photo saved",
                                 "The profile photo is saved and will remain across sessions.");
                load_profile_image(state);
            } else {
                show_message(state, GTK_MESSAGE_ERROR,
                             "Profile photo error",
                             "PARKY could not copy the selected image.");
                if (source != NULL) std::fclose(source);
            }
            g_free(selected);
        }
    }
    g_object_unref(native);
}

[[maybe_unused]] static void choose_profile_photo_clicked(GtkButton *widget, gpointer user_data)
{
    (void)widget;
    AppContext *state = static_cast<AppContext *>(user_data);
    GtkFileChooserNative *native = gtk_file_chooser_native_new(
        "Choose Profile Photo",
        GTK_WINDOW(ui_main_window),
        GTK_FILE_CHOOSER_ACTION_OPEN,
        "Open",
        "Cancel");
    GtkFileFilter *filter = gtk_file_filter_new();
    gtk_file_filter_set_name(filter, "PNG and JPEG images");
    gtk_file_filter_add_pattern(filter, "*.png");
    gtk_file_filter_add_pattern(filter, "*.jpg");
    gtk_file_filter_add_pattern(filter, "*.jpeg");
    gtk_file_chooser_add_filter(GTK_FILE_CHOOSER(native), filter);
    g_signal_connect(native, "response",
                     G_CALLBACK(choose_profile_photo_response), state);
    gtk_native_dialog_show(GTK_NATIVE_DIALOG(native));
}


static void open_signup_clicked(GtkButton *widget, gpointer user_data)
{
    (void)widget;
    set_page(static_cast<AppContext *>(user_data), 4);
}


static void back_to_login_clicked(GtkButton *widget, gpointer user_data)
{
    (void)widget;
    set_page(static_cast<AppContext *>(user_data), 0);
}


static void create_account_clicked(GtkButton *widget, gpointer user_data)
{
    AppContext *state = static_cast<AppContext *>(user_data);
    const char *username =
        gtk_editable_get_text(GTK_EDITABLE(state->signupUsername));
    const char *email =
        gtk_editable_get_text(GTK_EDITABLE(state->signupEmail));
    const char *password =
        gtk_editable_get_text(GTK_EDITABLE(state->signupPassword));
    User user;
    int i;
    (void)widget;

    if (username[0] == '\0' || email[0] == '\0' || password[0] == '\0') {
        show_message(state, GTK_MESSAGE_ERROR, "Missing sign-up fields",
                     "Please enter a username, email and password.");
        return;
    }
    if (!valid_auth_field(username) || !valid_email(email) ||
        !valid_auth_field(password)) {
        show_message(state, GTK_MESSAGE_ERROR, "Invalid sign-up details",
                     "Use at least 3 characters and no spaces or '|' separators.");
        return;
    }
    if (password_strength(password) == 0) {
        show_dialog(NULL, GTK_MESSAGE_ERROR, "Weak password",
                    "Your password is too weak.\n\n"
                    "Requirements:\n"
                    "  - At least 8 characters\n"
                    "  - At least one uppercase letter (A-Z)\n"
                    "  - At least one lowercase letter (a-z)\n"
                    "  - At least one digit (0-9)");
        return;
    }
    const auto &users = state->repo.getUsersPOD();
    for (i = 0; i < static_cast<int>(users.size()); ++i) {
        if (std::strcmp(users[i].name, username) == 0 ||
            std::strcmp(users[i].email, email) == 0) {
            show_message(state, GTK_MESSAGE_ERROR, "Duplicate account",
                         "This username or email is already registered.");
            return;
        }
    }
    user = User{};
    user.id = static_cast<int>(state->repo.getUsersPOD().size()) + 1;
    std::snprintf(user.name, sizeof(user.name), "%s", username);
    std::snprintf(user.email, sizeof(user.email), "%s", email);
    std::snprintf(user.password, sizeof(user.password), "%s", password);
    user.role = USER_CITIZEN;
    if (state->citizen.registerUser(parky::User::fromPOD(user))) {
        show_message(state, GTK_MESSAGE_INFO, "Account created",
                     "Your PARKY citizen account was created. You can sign in now.");
        set_page(state, 0);
    } else {
        show_message(state, GTK_MESSAGE_ERROR, "Account creation failed",
                     "PARKY could not create the account. Please try again.");
    }
}


static void login_clicked(GtkButton *widget, gpointer user_data)
{
    AppContext *state = static_cast<AppContext *>(user_data);
    const char *email = gtk_editable_get_text(GTK_EDITABLE(state->loginEmail));
    const char *password = gtk_editable_get_text(GTK_EDITABLE(state->loginPassword));
    int i;
    int emailFound = 0;
    (void)widget;

    if (!valid_email(email) || !valid_auth_field(password)) {
        show_message(state, GTK_MESSAGE_ERROR, "Missing or invalid credentials",
                     email[0] == '\0' || password[0] == '\0'
                     ? "Enter both your email and password before signing in."
                     : "Credentials must be at least 3 characters and cannot contain spaces or '|' separators.");
        return;
    }

    const auto &users = state->repo.getUsersPOD();
    for (i = 0; i < static_cast<int>(users.size()); ++i) {
        const User *user = &users[i];
        if (std::strcmp(user->email, email) == 0) {
            emailFound = 1;
            if (std::strcmp(user->password, password) != 0)
                continue;
            state->activeUserId = user->id;
            refresh_dashboard_identity(state);
            load_profile_image(state);
            if (user->role == USER_ADMIN) {
                refresh_admin_tables(state);
                set_page(state, 1);
                start_admin_realtime_timer(state);
            } else if (user->role == USER_AGENT) {
                refresh_agent_tables(state);
                set_page(state, 2);
                start_agent_realtime_timer(state);
            } else {
                refresh_citizen_tables(state);
                set_page(state, 3);
                start_citizen_realtime_timer(state);
            }
            return;
        }
    }
    gtk_editable_set_text(GTK_EDITABLE(state->loginPassword), "");
    if (!emailFound) {
        show_message(state, GTK_MESSAGE_ERROR, "Unknown account",
                     "No PARKY account uses this email. Check the address or register as a citizen.");
    } else {
        show_message(state, GTK_MESSAGE_ERROR, "Incorrect password",
                     "The email is valid, but the password is not. Please try again.");
    }
}


static int password_strength(const char *pw)
{
    int len = 0;
    int hasUpper = 0, hasLower = 0, hasDigit = 0, hasSpecial = 0;
    const char *p;

    if (pw == NULL)
        return 0;
    for (p = pw; *p != '\0'; ++p) {
        ++len;
        if (std::isupper(static_cast<unsigned char>(*p))) hasUpper = 1;
        if (std::islower(static_cast<unsigned char>(*p))) hasLower = 1;
        if (std::isdigit(static_cast<unsigned char>(*p))) hasDigit = 1;
        if (!std::isalnum(static_cast<unsigned char>(*p)) &&
            !std::isspace(static_cast<unsigned char>(*p)) &&
            *p != '|')
            hasSpecial = 1;
    }
    if (len < 8 || !hasUpper || !hasLower || !hasDigit)
        return 0; /* Weak */
    if (len >= 10 && hasSpecial)
        return 2; /* Strong */
    return 1;     /* Medium */
}


static void signup_password_changed(GtkEditable *editable, gpointer user_data)
{
    AppContext *state = static_cast<AppContext *>(user_data);
    const char *pw  = gtk_editable_get_text(editable);
    int strength    = password_strength(pw);
    GtkStyleContext *barContext;
    gdouble  fraction;
    const char *cls;
    const char *markup;

    if (state->signupStrengthBar == NULL ||
        state->signupStrengthLabel == NULL)
        return;

    switch (strength) {
    case 2:
        cls      = "strong";
        fraction = 1.0;
        markup   = "<span foreground='#10B981' size='small' weight='bold'>"
                   "Strong password</span>";
        break;
    case 1:
        cls      = "medium";
        fraction = 0.68;
        markup   = "<span foreground='#F59E0B' size='small' weight='bold'>"
                   "Medium - add a special symbol for extra strength</span>";
        break;
    default:
        cls      = "weak";
        fraction = (pw[0] == '\0') ? 0.0 : 0.30;
        markup   = "<span foreground='#EF4444' size='small' weight='bold'>"
                   "Weak - min 8 chars, upper, lower and digit</span>";
        break;
    }

    gtk_progress_bar_set_fraction(
        GTK_PROGRESS_BAR(state->signupStrengthBar), fraction);
    barContext = gtk_widget_get_style_context(state->signupStrengthBar);
    gtk_style_context_remove_class(barContext, "weak");
    gtk_style_context_remove_class(barContext, "medium");
    gtk_style_context_remove_class(barContext, "strong");
    gtk_style_context_add_class(barContext, cls);
    gtk_label_set_markup(GTK_LABEL(state->signupStrengthLabel), markup);
}


GtkWidget *signup_view(AppContext *state)
{
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *card = rounded_card(520);
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    GtkWidget *title = gtk_label_new(NULL);
    GtkWidget *createButton = compact_auth_button(
        "Create Account", "emblem-ok-symbolic", "#287A4D");
    GtkWidget *backLink = gtk_button_new_with_label(
        "Already have an account? Sign In");
    GtkSizeGroup *authFields = gtk_size_group_new(
        GTK_SIZE_GROUP_HORIZONTAL);

    gtk_widget_set_size_request(card, 520, -1);
    gtk_widget_set_size_request(createButton, 180, 40);
    gtk_widget_add_css_class(backLink, "flat");
    gtk_label_set_markup(GTK_LABEL(title),
        "<span size='x-large' weight='bold'>Create your PARKY account</span>");
    gtk_box_append(GTK_BOX(box), make_auth_hero());
    gtk_box_append(GTK_BOX(box), title);
    gtk_box_append(GTK_BOX(box),
                   make_auth_row("avatar-default-symbolic",
                                 "Username",
                                 &state->signupUsername,
                                 authFields));
    gtk_box_append(GTK_BOX(box),
                   make_auth_row("mail-unread-symbolic",
                                 "Email",
                                 &state->signupEmail,
                                 authFields));
    gtk_box_append(GTK_BOX(box),
                   make_auth_row("dialog-password-symbolic",
                                 "Password",
                                 &state->signupPassword,
                                 authFields));
    gtk_widget_set_size_request(state->signupUsername, 300, 38);
    gtk_widget_set_size_request(state->signupEmail, 300, 38);
    gtk_widget_set_size_request(state->signupPassword, 300, 38);
    gtk_entry_set_visibility(GTK_ENTRY(state->signupPassword), FALSE);
    /* Strength meter (bar + label). */
    {
        GtkWidget *meterBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
        GtkWidget *bar      = gtk_progress_bar_new();
        GtkWidget *lbl      = gtk_label_new(NULL);

        gtk_widget_set_size_request(bar, 320, 8);
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(bar), 0.0);
        gtk_widget_set_name(bar, "strength-bar");
        gtk_style_context_add_class(
            gtk_widget_get_style_context(bar), "weak");

        gtk_label_set_markup(GTK_LABEL(lbl),
            "<span foreground='#8A94A6' size='small'>"
            "Enter a password to see its strength</span>");
        gtk_label_set_xalign(GTK_LABEL(lbl), 0.0);

        gtk_box_append(GTK_BOX(meterBox), bar);
        gtk_box_append(GTK_BOX(meterBox), lbl);
        gtk_widget_set_halign(meterBox, GTK_ALIGN_CENTER);
        gtk_box_append(GTK_BOX(box), meterBox);

        state->signupStrengthBar   = bar;
        state->signupStrengthLabel = lbl;
    }
    gtk_widget_set_halign(createButton, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(box), createButton);
    gtk_widget_set_halign(backLink, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(box), backLink);

    gtk_box_append(GTK_BOX(rounded_card_inner(card)), box);
    gtk_widget_set_halign(card, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(card, GTK_ALIGN_CENTER);
    gtk_widget_set_hexpand(root, TRUE);
    gtk_widget_set_vexpand(root, TRUE);
    gtk_box_append(GTK_BOX(root), card);

    g_signal_connect(createButton, "clicked",
                     G_CALLBACK(create_account_clicked), state);
    g_signal_connect(backLink, "clicked",
                     G_CALLBACK(back_to_login_clicked), state);
    g_signal_connect(state->signupUsername, "activate",
                     G_CALLBACK(create_account_clicked), state);
    g_signal_connect(state->signupEmail, "activate",
                     G_CALLBACK(create_account_clicked), state);
    g_signal_connect(state->signupPassword, "activate",
                     G_CALLBACK(create_account_clicked), state);
    g_signal_connect(state->signupPassword, "changed",
                     G_CALLBACK(signup_password_changed), state);
    gtk_widget_grab_focus(createButton);
    return root;
}


GtkWidget *login_view(AppContext *state)
{
    GtkWidget *root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    GtkWidget *card = rounded_card(520);
    GtkWidget *cardBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 14);
    GtkWidget *title = gtk_label_new(NULL);
    GtkWidget *loginBtn = gtk_button_new_with_label("Sign In");
    GtkWidget *signupLink = gtk_button_new_with_label(
        "Don't have an account? Sign Up");
    GtkSizeGroup *authFields = gtk_size_group_new(
        GTK_SIZE_GROUP_HORIZONTAL);

    gtk_widget_add_css_class(signupLink, "flat");
    gtk_box_append(GTK_BOX(cardBox), make_auth_hero());
    gtk_label_set_markup(GTK_LABEL(title),
        "<span size='x-large' weight='bold'>Welcome to PARKY</span>");
    gtk_label_set_xalign(GTK_LABEL(title), 0.5);
    gtk_box_append(GTK_BOX(cardBox), title);
    gtk_box_append(GTK_BOX(cardBox),
                   make_auth_row("mail-unread-symbolic",
                                 "Email",
                                 &state->loginEmail,
                                 authFields));
    gtk_box_append(GTK_BOX(cardBox),
                   make_auth_row("dialog-password-symbolic",
                                 "Password",
                                 &state->loginPassword,
                                 authFields));
    gtk_widget_set_size_request(card, 520, -1);
    gtk_widget_set_size_request(state->loginEmail, 300, 38);
    gtk_widget_set_size_request(state->loginPassword, 300, 38);
    gtk_entry_set_visibility(GTK_ENTRY(state->loginPassword), FALSE);
    gtk_widget_set_size_request(loginBtn, 180, 40);
    style_button_colors(loginBtn, "#1B2A4A", "#2B4478", "#FFFFFF");
    gtk_widget_set_halign(loginBtn, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(cardBox), loginBtn);
    gtk_widget_set_halign(signupLink, GTK_ALIGN_CENTER);
    gtk_box_append(GTK_BOX(cardBox), signupLink);

    gtk_box_append(GTK_BOX(rounded_card_inner(card)), cardBox);
    gtk_widget_set_halign(card, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(card, GTK_ALIGN_CENTER);
    gtk_widget_set_hexpand(root, TRUE);
    gtk_widget_set_vexpand(root, TRUE);
    gtk_box_append(GTK_BOX(root), card);

    g_signal_connect(loginBtn, "clicked", G_CALLBACK(login_clicked), state);
    g_signal_connect(signupLink, "clicked",
                     G_CALLBACK(open_signup_clicked), state);
    g_signal_connect(state->loginEmail, "activate",
                     G_CALLBACK(login_clicked), state);
    g_signal_connect(state->loginPassword, "activate",
                     G_CALLBACK(login_clicked), state);
    gtk_widget_grab_focus(loginBtn);
    return root;
}