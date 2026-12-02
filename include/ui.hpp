#ifndef UI_HPP
#define UI_HPP

// PARKY public UI entry point (C++17).
//
// The UI layer is wired directly to the object-oriented backend: an
// AppContext owns the StorageRepository plus the AdminService, AgentService
// and CitizenService instances, and every GTK callback drives those services
// with no C bridge in between.

#include <gtk/gtk.h>

#include "storage.hpp"
#include "admin_service.hpp"
#include "agent_service.hpp"
#include "citizen_service.hpp"
#include "models.hpp"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

// The dashboards manipulate the fixed-layout POD records directly (character
// arrays, snprintf, memset). Aliasing the legacy type names to the POD types
// keeps that code intact while every read comes straight from the repository.
using User = parky::UserPOD;
using Parking = parky::ParkingPOD;
using Reservation = parky::ReservationPOD;
using Service = parky::ServicePOD;
using Review = parky::ReviewPOD;
using Complaint = parky::ComplaintPOD;

// Legacy role and status constants, now expressed as plain integers so the
// POD `int role` / `int status` fields compare directly.
using UserRole = int;
constexpr int USER_ADMIN = static_cast<int>(parky::UserRole::Admin);
constexpr int USER_AGENT = static_cast<int>(parky::UserRole::Agent);
constexpr int USER_CITIZEN = static_cast<int>(parky::UserRole::Citizen);

constexpr int PARKING_AVAILABLE = 0;
constexpr int PARKING_OCCUPIED = 1;
constexpr int PARKING_RESERVED = 2;

constexpr int RESERVATION_PENDING = 0;
constexpr int RESERVATION_APPROVED = 1;
constexpr int RESERVATION_REJECTED = 2;

constexpr int PARKY_NAME_LENGTH = static_cast<int>(parky::NAME_LENGTH);
constexpr int PARKY_TEXT_LENGTH = static_cast<int>(parky::TEXT_LENGTH);
constexpr int PARKY_MAX_PARKINGS = 50;

// Full session state shared by every UI module. The services are constructed
// from the repository and therefore must outlive it; the repository is the
// first member so it is initialised before the services that reference it.
struct AppContext {
    parky::StorageRepository repo;
    parky::AdminService admin;
    parky::AgentService agent;
    parky::CitizenService citizen;

    AppContext() : admin(repo), agent(repo), citizen(repo) {}

    int activeUserId = 0;
    GtkWidget *notebook = nullptr;
    GtkWidget *adminIdentity = nullptr;
    GtkWidget *agentIdentity = nullptr;
    GtkWidget *citizenIdentity = nullptr;
    GtkWidget *adminUsers = nullptr;
    GtkWidget *adminAgents = nullptr;
    GtkWidget *adminParkings = nullptr;
    GtkWidget *adminComplaints = nullptr;
    GtkWidget *adminOccupancy = nullptr;
    GtkWidget *adminChart = nullptr;
    GtkWidget *adminTotalUsers = nullptr;
    GtkWidget *adminTotalParkings = nullptr;
    GtkWidget *adminParkingAgents = nullptr;
    GtkWidget *adminPendingComplaints = nullptr;
    GtkWidget *adminGlobalOccupancy = nullptr;
    GtkWidget *adminCitizenName = nullptr;
    GtkWidget *adminCitizenEmail = nullptr;
    GtkWidget *adminCitizenPassword = nullptr;
    GtkWidget *adminAgentName = nullptr;
    GtkWidget *adminAgentEmail = nullptr;
    GtkWidget *adminAgentPassword = nullptr;
    GtkWidget *adminAgentParking = nullptr;
    GtkWidget *adminParkingName = nullptr;
    GtkWidget *adminParkingAddress = nullptr;
    GtkWidget *adminParkingTotal = nullptr;
    GtkWidget *adminParkingAvailable = nullptr;
    GtkWidget *adminParkingAgent = nullptr;
    GtkWidget *adminComplaintDetail = nullptr;
    GtkWidget *agentReservations = nullptr;
    GtkWidget *agentServices = nullptr;
    GtkWidget *citizenParkings = nullptr;
    GtkWidget *citizenReservations = nullptr;
    GtkWidget *citizenReviews = nullptr;
    GtkWidget *loginEmail = nullptr;
    GtkWidget *loginPassword = nullptr;
    GtkWidget *signupUsername = nullptr;
    GtkWidget *signupEmail = nullptr;
    GtkWidget *signupPassword = nullptr;
    GtkWidget *signupStrengthBar = nullptr;
    GtkWidget *signupStrengthLabel = nullptr;
    GtkWidget *citizenName = nullptr;
    GtkWidget *citizenAddress = nullptr;
    GtkWidget *citizenAvailable = nullptr;
    GtkWidget *citizenSearchStatus = nullptr;
    GtkWidget *citizenParking = nullptr;
    GtkWidget *citizenSelectedLabel = nullptr;
    GtkWidget *citizenSpot = nullptr;
    GtkWidget *citizenDate = nullptr;
    GtkWidget *citizenTime = nullptr;
    GtkWidget *citizenHourSpin = nullptr;
    GtkWidget *citizenMinuteSpin = nullptr;
    GtkWidget *citizenService = nullptr;
    GtkWidget *citizenHours = nullptr;
    GtkWidget *tariff = nullptr;
    GtkWidget *reviewRating = nullptr;
    GtkWidget *reviewComment = nullptr;
    GtkWidget *reviewParkingCombo = nullptr;
    GtkWidget *complaintSubject = nullptr;
    GtkWidget *complaintText = nullptr;
    GtkWidget *citizenCancelBtn = nullptr;
    guint citizenRefreshTimerId = 0;
    GtkWidget *agentServiceName = nullptr;
    GtkWidget *agentServiceDescription = nullptr;
    GtkWidget *agentServicePrice = nullptr;
    GtkWidget *agentParkingHeroTitle = nullptr;
    GtkWidget *agentParkingRate = nullptr;
    GtkWidget *agentSpotsAvailable = nullptr;
    GtkWidget *agentSpotsOccupied = nullptr;
    GtkWidget *agentSpotsTotal = nullptr;
    GtkWidget *agentSpotPlusBtn = nullptr;
    GtkWidget *agentSpotMinusBtn = nullptr;
    GtkWidget *agentComplaintSubject = nullptr;
    GtkWidget *agentComplaintText = nullptr;
    guint agentRefreshTimerId = 0;
    guint adminRefreshTimerId = 0;
    GtkWidget *root = nullptr;
    GtkWidget *profileImage = nullptr;
};

// Public entry point: builds the main window for the active GtkApplication.
void ui_on_activate(GtkApplication *app, AppContext *state);

#endif // UI_HPP