// ui_internal.hpp - Shared internals for the PARKY UI modules (C++17).
//
// Split of the former monolithic src/ui.c into role-based modules:
//   src/ui_theme.cpp    - GTK+ 3 stylesheet + shared widget builders
//   src/ui_auth.cpp     - Sign-In / Sign-Up views + password strength meter
//   src/ui_admin.cpp    - Admin dashboard (5 tabs, Cairo chart, CSV export)
//   src/ui_agent.cpp    - Agent dashboard (3 tabs, live spot counters)
//   src/ui_citoyen.cpp  - Citizen dashboard (3 tabs, booking, HTML receipt)
//   src/ui.cpp          - lean shell: main window, session header, view switch
//
// This header is internal to the UI layer; the public API stays in ui.hpp.
#ifndef UI_INTERNAL_HPP
#define UI_INTERNAL_HPP

#include "ui.hpp"

// ---- ui_theme.cpp: theme + shared widget builders + dialog helpers ----
void load_parky_css();
void style_button_colors(GtkWidget *widget, const char *bgHex,
                         const char *hoverHex, const char *fgHex);
void style_button(GtkWidget *button, const char *background,
                  const char *foreground);
void style_action_button(GtkWidget *button, const char *bgHex,
                         const char *prelightHex, const char *fgHex);
void show_dialog(GtkWindow *parent, GtkMessageType type,
                 const char *title, const char *msg);
void show_message(AppContext *state, GtkMessageType type,
                  const char *title, const char *message);
GtkWidget *make_stock_button(const char *label, const char *icon);
GtkWidget *make_icon_button(const char *icon, const char *tooltip);
GtkWidget *make_stock_tab(const char *label, const char *icon);
GtkWidget *make_tree_view_markup(const char *frameTitle,
                                 GtkListStore **store,
                                 const char **titles, int columnCount,
                                 int markupColumn);
GtkWidget *make_tree_view(const char *frameTitle, GtkListStore **store,
                          const char **titles, int columnCount);
GtkListStore *tree_store(AppContext *state, GtkWidget *treeWidget);
int tree_selected_first_id(AppContext *state, GtkWidget *treeWidget);
void tree_select_id(GtkWidget *treeWidget, int id);
void format_display_text(char *dst, size_t size, const char *src);
int sanitize_storage_text(char *dst, size_t size, const char *src);
void clear_entry_to_placeholder(GtkWidget *entry);
GtkWidget *make_white_card(int width, GtkWidget *child);
GtkWidget *make_spot_counter_tile(const char *caption,
                                  GtkWidget **valueLabel);
GdkPixbuf *make_parky_logo();
GdkPixbuf *make_default_avatar(const char *initials);
GdkPixbuf *load_parky_logo();
GtkWidget *make_admin_panel_card(GtkWidget *child, int width);
GtkWidget *admin_panel_entry_row(const char *icon,
                                 const char *placeholder,
                                 GtkWidget **entry);
GtkWidget *make_admin_action_button(const char *labelText,
                                    const char *icon,
                                    const char *bgHex,
                                    const char *prelightHex,
                                    const char *fgHex);
GtkWidget *make_icon_action_button(const char *icon,
                                   const char *tooltip,
                                   const char *bgHex,
                                   const char *prelightHex,
                                   const char *fgHex);
int confirm_destructive_action(AppContext *state, const char *action,
                               const char *details);

// ---- ui.cpp: session shell ----
void ui_on_activate(GtkApplication *app, AppContext *state);
void set_page(AppContext *state, int page);
void refresh_dashboard_identity(AppContext *state);
GtkWidget *make_dashboard_header(AppContext *state, const char *role);

// ---- ui_auth.cpp: authentication + account validation ----
int valid_auth_field(const char *text);
int valid_email(const char *email);
GtkWidget *login_view(AppContext *state);
GtkWidget *signup_view(AppContext *state);

// ---- ui_admin.cpp: admin dashboard ----
void refresh_admin_tables(AppContext *state);
void start_admin_realtime_timer(AppContext *state);
void stop_admin_realtime_timer(AppContext *state);
GtkWidget *admin_view(AppContext *state);

// ---- ui_agent.cpp: agent dashboard ----
void refresh_agent_tables(AppContext *state);
void start_agent_realtime_timer(AppContext *state);
void stop_agent_realtime_timer(AppContext *state);
GtkWidget *agent_view(AppContext *state);

// ---- ui_citoyen.cpp: citizen dashboard ----
void refresh_citizen_tables(AppContext *state);
void start_citizen_realtime_timer(AppContext *state);
void stop_citizen_realtime_timer(AppContext *state);
GtkWidget *citizen_view(AppContext *state);

// Top-level application window; dialogs parent to it. Defined in ui_theme.cpp.
extern GtkWidget *ui_main_window;

// Counter generating unique widget names for per-widget CSS providers.
// Defined in ui_theme.cpp.
extern int ui_css_widget_counter;

#endif // UI_INTERNAL_HPP