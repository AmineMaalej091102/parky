#include "storage.h"
#include "storage.hpp"
#include "models.h"
#include "storage_global.hpp"
#include <cstdlib>
#include <new>

using parky::StorageRepository;

parky::StorageRepository* parky::g_repo = nullptr;

// Mirror of the most recent ParkyData handed to the C API. The service layer
// mutates the repository, so the C struct is re-synchronised after every save
// and cleared on cleanup to keep legacy callers reading live data.
static ParkyData* g_last_data = nullptr;

static StorageRepository* get_repo(ParkyData* data) {
    (void)data;
    if (!parky::g_repo) {
        try {
            parky::g_repo = new StorageRepository();
        } catch (...) {
            return nullptr;
        }
    }
    return parky::g_repo;
}

static void sync_to_c_arrays(ParkyData* data, StorageRepository* repo) {
    if (!data || !repo) return;

    auto& users = repo->getUsersPOD();
    auto& parkings = repo->getParkingsPOD();
    auto& reservations = repo->getReservationsPOD();
    auto& services = repo->getServicesPOD();
    auto& reviews = repo->getReviewsPOD();
    auto& complaints = repo->getComplaintsPOD();

    data->userCount = static_cast<int>(users.size());
    data->userCapacity = static_cast<int>(users.capacity());
    data->users = reinterpret_cast<User*>(users.data());

    data->parkingCount = static_cast<int>(parkings.size());
    data->parkingCapacity = static_cast<int>(parkings.capacity());
    data->parkings = reinterpret_cast<Parking*>(parkings.data());

    data->reservationCount = static_cast<int>(reservations.size());
    data->reservationCapacity = static_cast<int>(reservations.capacity());
    data->reservations = reinterpret_cast<Reservation*>(reservations.data());

    data->serviceCount = static_cast<int>(services.size());
    data->serviceCapacity = static_cast<int>(services.capacity());
    data->services = reinterpret_cast<Service*>(services.data());

    data->reviewCount = static_cast<int>(reviews.size());
    data->reviewCapacity = static_cast<int>(reviews.capacity());
    data->reviews = reinterpret_cast<Review*>(reviews.data());

    data->complaintCount = static_cast<int>(complaints.size());
    data->complaintCapacity = static_cast<int>(complaints.capacity());
    data->complaints = reinterpret_cast<Complaint*>(complaints.data());
}

static void clear_c_arrays(ParkyData* data) {
    if (!data) return;
    data->users = nullptr;
    data->parkings = nullptr;
    data->reservations = nullptr;
    data->services = nullptr;
    data->reviews = nullptr;
    data->complaints = nullptr;
    data->userCount = data->parkingCount = data->reservationCount = 0;
    data->serviceCount = data->reviewCount = data->complaintCount = 0;
    data->userCapacity = data->parkingCapacity = data->reservationCapacity = 0;
    data->serviceCapacity = data->reviewCapacity = data->complaintCapacity = 0;
}

int storage_init(ParkyData* data) {
    if (!data) return -1;
    g_last_data = data;
    StorageRepository* repo = get_repo(data);
    if (!repo) return -1;
    int result = repo->init();
    if (result == 0) {
        sync_to_c_arrays(data, repo);
    }
    return result;
}

int storage_load(ParkyData* data) {
    if (!data) return 0;
    g_last_data = data;
    StorageRepository* repo = get_repo(data);
    if (!repo) return 0;
    try {
        int result = repo->load();
        if (result) {
            sync_to_c_arrays(data, repo);
        }
        return result;
    } catch (...) {
        return 0;
    }
}

int storage_save(const ParkyData* data) {
    g_last_data = const_cast<ParkyData*>(data);
    StorageRepository* repo = get_repo(g_last_data);
    if (!repo) return 0;
    try {
        bool ok = repo->save();
        if (ok && g_last_data) {
            sync_to_c_arrays(g_last_data, repo);
        }
        return ok ? 1 : 0;
    } catch (...) {
        return 0;
    }
}

void storage_cleanup(void) {
    if (g_last_data) {
        clear_c_arrays(g_last_data);
        g_last_data = nullptr;
    }
    if (parky::g_repo) {
        parky::g_repo->getUsersPOD().clear();
        parky::g_repo->getUsersPOD().shrink_to_fit();
        parky::g_repo->getParkingsPOD().clear();
        parky::g_repo->getParkingsPOD().shrink_to_fit();
        parky::g_repo->getReservationsPOD().clear();
        parky::g_repo->getReservationsPOD().shrink_to_fit();
        parky::g_repo->getServicesPOD().clear();
        parky::g_repo->getServicesPOD().shrink_to_fit();
        parky::g_repo->getReviewsPOD().clear();
        parky::g_repo->getReviewsPOD().shrink_to_fit();
        parky::g_repo->getComplaintsPOD().clear();
        parky::g_repo->getComplaintsPOD().shrink_to_fit();
        delete parky::g_repo;
        parky::g_repo = nullptr;
    }
}

void storage_seed(ParkyData* data) {
    if (!data) return;
    g_last_data = data;
    StorageRepository* repo = get_repo(data);
    if (!repo) return;
    try {
        repo->seed();
        sync_to_c_arrays(data, repo);
    } catch (...) {
    }
}

int generate_demo_data(ParkyData* data) {
    if (!data) return 0;
    g_last_data = data;
    StorageRepository* repo = get_repo(data);
    if (!repo) return 0;
    try {
        int result = repo->generateDemoData();
        if (result) {
            sync_to_c_arrays(data, repo);
        }
        return result ? 1 : 0;
    } catch (...) {
        return 0;
    }
}