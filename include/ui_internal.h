/* ui_internal.h - Shared internals for the PARKY UI modules.
 *
 * Split of the former monolithic src/ui.c into role-based modules:
 *   src/ui_theme.c    - GTK+ 3 stylesheet + shared widget builders
 *   src/ui_auth.c     - Sign-In / Sign-Up views + password strength meter
 *   src/ui_admin.c    - Admin dashboard (5 tabs, Cairo chart, CSV export)
 *   src/ui_agent.c    - Agent dashboard (3 tabs, live spot counters)
 *   src/ui_citoyen.c  - Citizen dashboard (3 tabs, booking, HTML receipt)
 *   src/ui.c          - lean shell: main window, session header, view switch
 *
 * This header is internal to the UI layer; the public API stays in ui.h.
 */
#ifndef UI_INTERNAL_H
#define UI_INTERNAL_H

#include "ui.h"

#include <gtk/gtk.h>

/* Backend modules the UI drives directly. */
#include "admin.h"
#include "agent.h"
#include "citoyen.h"
#include "storage.h"

/* Full session state shared by every UI module. */
typedef struct {
    ParkyData *data;
    int activeUserId;
    GtkWidget *notebook;
    GtkWidget *adminIdentity;
    GtkWidget *agentIdentity;
    GtkWidget *citizenIdentity;
    GtkWidget *adminUsers;
    GtkWidget *adminAgents;
    GtkWidget *adminParkings;
    GtkWidget *adminComplaints;
    GtkWidget *adminOccupancy;
    GtkWidget *adminChart;           /* Cairo bar chart (Overview tab) */
    GtkWidget *adminTotalUsers;
    GtkWidget *adminTotalParkings;
    GtkWidget *adminParkingAgents;
    GtkWidget *adminPendingComplaints;
    GtkWidget *adminGlobalOccupancy;
    GtkWidget *adminCitizenName;
    GtkWidget *adminCitizenEmail;
    GtkWidget *adminCitizenPassword;
    GtkWidget *adminAgentName;
    GtkWidget *adminAgentEmail;
    GtkWidget *adminAgentPassword;
    GtkWidget *adminAgentParking;
    GtkWidget *adminParkingName;
    GtkWidget *adminParkingAddress;
    GtkWidget *adminParkingTotal;
    GtkWidget *adminParkingAvailable;
    GtkWidget *adminParkingAgent;
    GtkWidget *adminComplaintDetail;
    GtkWidget *agentReservations;
    GtkWidget *agentServices;
    GtkWidget *citizenParkings;
    GtkWidget *citizenReservations;
    GtkWidget *citizenReviews;
    GtkWidget *loginEmail;
    GtkWidget *loginPassword;
    GtkWidget *signupUsername;
    GtkWidget *signupEmail;
    GtkWidget *signupPassword;
    GtkWidget *signupStrengthBar;   /* GtkProgressBar beneath password entry */
    GtkWidget *signupStrengthLabel; /* Pango label: Weak / Medium / Strong */
    GtkWidget *citizenName;
    GtkWidget *citizenAddress;
    GtkWidget *citizenAvailable;
    GtkWidget *citizenSearchStatus; /* "N parking(s) matched" label in filter bar */
    GtkWidget *citizenParking;       /* hidden GtkEntry carrying selected parking ID */
    GtkWidget *citizenSelectedLabel; /* "Selected: <name>" label in booking card */
    GtkWidget *citizenSpot;
    GtkWidget *citizenDate;          /* GtkLabel showing selected date YYYY-MM-DD */
    GtkWidget *citizenTime;          /* unused; time read from spin buttons below */
    GtkWidget *citizenHourSpin;      /* GtkSpinButton 0-23 */
    GtkWidget *citizenMinuteSpin;    /* GtkSpinButton 0-55 step 5 */
    GtkWidget *citizenService;
    GtkWidget *citizenHours;         /* hidden GtkEntry, always "1", drives tariff */
    GtkWidget *tariff;
    GtkWidget *reviewRating;
    GtkWidget *reviewComment;
    GtkWidget *reviewParkingCombo;   /* parking dropdown in review form */
    GtkWidget *complaintSubject;
    GtkWidget *complaintText;
    GtkWidget *citizenCancelBtn;     /* Cancel Reservation button in Tab 2 */
    guint      citizenRefreshTimerId;
    GtkWidget *agentServiceName;
    GtkWidget *agentServiceDescription;
    GtkWidget *agentServicePrice;
    GtkWidget *agentParkingHeroTitle;
    GtkWidget *agentParkingRate;
    GtkWidget *agentSpotsAvailable;
    GtkWidget *agentSpotsOccupied;
    GtkWidget *agentSpotsTotal;
    GtkWidget *agentSpotPlusBtn;
    GtkWidget *agentSpotMinusBtn;
    GtkWidget *agentComplaintSubject;
    GtkWidget *agentComplaintText;
    guint agentRefreshTimerId;
    guint adminRefreshTimerId;
    GtkWidget *root;
    GtkWidget *profileImage;
} UiState;

/* Top-level application window; dialogs parent to it. Defined in ui_theme.c. */
extern GtkWidget *ui_main_window;

/* Counter generating unique widget names for per-widget CSS providers.
   Defined in ui_theme.c. */
extern int ui_css_widget_counter;

/* ---- ui_theme.c: theme + shared widget builders + dialog helpers ---- */
void load_parky_css(void);
void style_button_colors(GtkWidget *widget, const char *bgHex,
                         const char *hoverHex, const char *fgHex);
void style_button(GtkWidget *button, const char *background,
                  const char *foreground);
void style_action_button(GtkWidget *button, const char *bgHex,
                         const char *prelightHex, const char *fgHex);
gint show_dialog(GtkWindow *parent, GtkMessageType type,
                 const char *title, const char *msg);
void show_message(UiState *state, GtkMessageType type,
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
GtkListStore *tree_store(UiState *state, GtkWidget *treeWidget);
int tree_selected_first_id(UiState *state, GtkWidget *treeWidget);
void tree_select_id(GtkWidget *treeWidget, int id);
void format_display_text(char *dst, size_t size, const char *src);
int sanitize_storage_text(char *dst, size_t size, const char *src);
void clear_entry_to_placeholder(GtkWidget *entry);
GtkWidget *make_white_card(int width, GtkWidget *child);
GtkWidget *make_spot_counter_tile(const char *caption,
                                  GtkWidget **valueLabel);
GdkPixbuf *make_parky_logo(void);
GdkPixbuf *make_default_avatar(const char *initials);
GdkPixbuf *load_parky_logo(void);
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
int confirm_destructive_action(UiState *state, const char *action,
                               const char *details);

/* ---- ui.c: session shell ---- */
void set_page(UiState *state, int page);
void refresh_dashboard_identity(UiState *state);
GtkWidget *make_dashboard_header(UiState *state, const char *role);

/* ---- ui_auth.c: authentication + account validation ---- */
int valid_auth_field(const char *text);
int valid_email(const char *email);
GtkWidget *login_view(UiState *state);
GtkWidget *signup_view(UiState *state);

/* ---- ui_admin.c: admin dashboard ---- */
void refresh_admin_tables(UiState *state);
void start_admin_realtime_timer(UiState *state);
void stop_admin_realtime_timer(UiState *state);
GtkWidget *admin_view(UiState *state);

/* ---- ui_agent.c: agent dashboard ---- */
void refresh_agent_tables(UiState *state);
void start_agent_realtime_timer(UiState *state);
void stop_agent_realtime_timer(UiState *state);
GtkWidget *agent_view(UiState *state);

/* ---- ui_citoyen.c: citizen dashboard ---- */
void refresh_citizen_tables(UiState *state);
void start_citizen_realtime_timer(UiState *state);
void stop_citizen_realtime_timer(UiState *state);
GtkWidget *citizen_view(UiState *state);

#endif /* UI_INTERNAL_H */
