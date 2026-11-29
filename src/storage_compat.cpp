#include "storage.h"
#include "storage.hpp"
#include "models.h"
#include <cstdlib>
#include <new>
#include <unordered_map>
#include <mutex>

using parky::StorageRepository;

static std::unordered_map<ParkyData*, StorageRepository*> g_repos;
static std::mutex g_repos_mutex;
static ParkyData* g_last_data = nullptr;

static StorageRepository* get_repo(ParkyData* data) {
    if (!data) return nullptr;
    std::lock_guard<std::mutex> lock(g_repos_mutex);
    auto it = g_repos.find(data);
    if (it == g_repos.end()) {
        try {
            StorageRepository* repo = new StorageRepository();
            g_repos[data] = repo;
            return repo;
        } catch (...) {
            return nullptr;
        }
    }
    return it->second;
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
    StorageRepository* repo = get_repo(const_cast<ParkyData*>(data));
    if (!repo) return 0;
    try {
        return repo->save();
    } catch (...) {
        return 0;
    }
}

void storage_cleanup(void) {
    if (g_last_data) {
        clear_c_arrays(g_last_data);
    }
}

void storage_seed(ParkyData* data) {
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