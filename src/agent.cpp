#include "agent_service.hpp"
#include "storage.hpp"
#include "models.hpp"
#include <algorithm>

namespace parky {

std::optional<Parking> AgentService::getAssignedParking(int agentId) const {
    const auto& users = storage_.getUsersPOD();
    for (const auto& u : users) {
        if (u.id == agentId && u.role == static_cast<int>(UserRole::Agent)) {
            if (u.assignedParkingId > 0) {
                const auto& parkings = storage_.getParkingsPOD();
                for (const auto& p : parkings) {
                    if (p.id == u.assignedParkingId) {
                        return Parking::fromPOD(p);
                    }
                }
            }
            break;
        }
    }
    return std::nullopt;
}

bool AgentService::freeSpot(int parkingId) {
    auto& parkings = storage_.getParkingsPOD();
    for (auto& p : parkings) {
        if (p.id == parkingId) {
            p.availableSpots = p.totalSpots;
            p.status = 1; // Active/Available
            return storage_.save();
        }
    }
    return false;
}

bool AgentService::occupySpot(int parkingId) {
    auto& parkings = storage_.getParkingsPOD();
    for (auto& p : parkings) {
        if (p.id == parkingId) {
            p.availableSpots = 0;
            p.status = 1; // Active/Occupied
            return storage_.save();
        }
    }
    return false;
}

bool AgentService::addService(const ParkingService& service) {
    auto& services = storage_.getServicesPOD();
    if (services.size() >= 1000) return false;

    ServicePOD pod = service.toPOD();
    if (pod.id == 0) {
        pod.id = nextServiceId();
    }
    services.push_back(pod);
    return storage_.save();
}

bool AgentService::updateService(const ParkingService& service) {
    auto& services = storage_.getServicesPOD();
    for (auto& s : services) {
        if (s.id == service.getId()) {
            s = service.toPOD();
            return storage_.save();
        }
    }
    return false;
}

bool AgentService::deleteService(int serviceId) {
    auto& services = storage_.getServicesPOD();
    auto it = std::find_if(services.begin(), services.end(),
                          [serviceId](const ServicePOD& s) { return s.id == serviceId; });
    if (it == services.end()) return false;
    services.erase(it);
    return storage_.save();
}

std::vector<ParkingService> AgentService::getServices() const {
    std::vector<ParkingService> result;
    const auto& services = storage_.getServicesPOD();
    result.reserve(services.size());
    for (const auto& s : services) {
        result.push_back(ParkingService::fromPOD(s));
    }
    return result;
}

bool AgentService::approveReservation(int reservationId) {
    auto& reservations = storage_.getReservationsPOD();
    for (auto& r : reservations) {
        if (r.id == reservationId) {
            r.status = 1; // Approved
            return storage_.save();
        }
    }
    return false;
}

bool AgentService::rejectReservation(int reservationId) {
    auto& reservations = storage_.getReservationsPOD();
    for (auto& r : reservations) {
        if (r.id == reservationId) {
            r.status = 3; // Rejected
            return storage_.save();
        }
    }
    return false;
}

std::vector<Reservation> AgentService::getReservationsForParking(int parkingId) const {
    std::vector<Reservation> result;
    const auto& reservations = storage_.getReservationsPOD();
    for (const auto& r : reservations) {
        if (r.parkingId == parkingId) {
            result.push_back(Reservation::fromPOD(r));
        }
    }
    return result;
}

bool AgentService::submitIssue(int agentId, const std::string& subject, const std::string& description) {
    auto& complaints = storage_.getComplaintsPOD();
    if (complaints.size() >= 1000) return false;

    ComplaintPOD complaint{};
    complaint.id = nextComplaintId();
    complaint.citizenId = agentId; // Reusing citizenId field for reporter ID
    std::strncpy(complaint.subject, subject.c_str(), 63);
    std::strncpy(complaint.description, description.c_str(), 127);
    complaint.status = 0; // Pending

    complaints.push_back(complaint);
    return storage_.save();
}

int AgentService::findParkingIndex(int parkingId) const {
    const auto& parkings = storage_.getParkingsPOD();
    for (size_t i = 0; i < parkings.size(); ++i) {
        if (parkings[i].id == parkingId) return static_cast<int>(i);
    }
    return -1;
}

int AgentService::findServiceIndex(int serviceId) const {
    const auto& services = storage_.getServicesPOD();
    for (size_t i = 0; i < services.size(); ++i) {
        if (services[i].id == serviceId) return static_cast<int>(i);
    }
    return -1;
}

int AgentService::findReservationIndex(int reservationId) const {
    const auto& reservations = storage_.getReservationsPOD();
    for (size_t i = 0; i < reservations.size(); ++i) {
        if (reservations[i].id == reservationId) return static_cast<int>(i);
    }
    return -1;
}

int AgentService::nextServiceId() const {
    const auto& services = storage_.getServicesPOD();
    int maxId = 0;
    for (const auto& s : services) {
        if (s.id > maxId) maxId = s.id;
    }
    return maxId + 1;
}

int AgentService::nextComplaintId() const {
    const auto& complaints = storage_.getComplaintsPOD();
    int maxId = 0;
    for (const auto& c : complaints) {
        if (c.id > maxId) maxId = c.id;
    }
    return maxId + 1;
}

} // namespace parky

#include "storage_global.hpp"

extern "C" {
#include "agent.h"
#include "models.h"

// Refresh the legacy ParkyData mirror from the repository after a mutation so
// C callers observe freshly written records (mirrors storage_compat syncing).
static void sync_mirror(ParkyData* data) {
    if (!data || !parky::g_repo) return;
    auto& users = parky::g_repo->getUsersPOD();
    auto& parkings = parky::g_repo->getParkingsPOD();
    auto& reservations = parky::g_repo->getReservationsPOD();
    auto& services = parky::g_repo->getServicesPOD();
    auto& reviews = parky::g_repo->getReviewsPOD();
    auto& complaints = parky::g_repo->getComplaintsPOD();
    data->users = reinterpret_cast<User*>(users.data());
    data->userCount = static_cast<int>(users.size());
    data->userCapacity = static_cast<int>(users.capacity());
    data->parkings = reinterpret_cast<Parking*>(parkings.data());
    data->parkingCount = static_cast<int>(parkings.size());
    data->parkingCapacity = static_cast<int>(parkings.capacity());
    data->reservations = reinterpret_cast<Reservation*>(reservations.data());
    data->reservationCount = static_cast<int>(reservations.size());
    data->reservationCapacity = static_cast<int>(reservations.capacity());
    data->services = reinterpret_cast<Service*>(services.data());
    data->serviceCount = static_cast<int>(services.size());
    data->serviceCapacity = static_cast<int>(services.capacity());
    data->reviews = reinterpret_cast<Review*>(reviews.data());
    data->reviewCount = static_cast<int>(reviews.size());
    data->reviewCapacity = static_cast<int>(reviews.capacity());
    data->complaints = reinterpret_cast<Complaint*>(complaints.data());
    data->complaintCount = static_cast<int>(complaints.size());
    data->complaintCapacity = static_cast<int>(complaints.capacity());
}

static parky::AgentService* get_agent_service(ParkyData* data) {
    (void)data;
    static parky::AgentService* service = nullptr;
    if (!service && parky::g_repo) {
        service = new parky::AgentService(*parky::g_repo);
    }
    return service;
}

int agent_get_assigned_parking(ParkyData* data, int agentId, Parking* parking) {
    auto* service = get_agent_service(data);
    if (!service || !parking) return 0;
    auto opt = service->getAssignedParking(agentId);
    if (!opt) return 0;
    const auto& p = *opt;
    parking->id = p.getId();
    std::strcpy(parking->name, p.getName().c_str());
    std::strcpy(parking->address, p.getAddress().c_str());
    parking->totalSpots = p.getTotalSpots();
    parking->availableSpots = p.getAvailableSpots();
    parking->status = p.getStatus();
    return 1;
}

int agent_free_spot(ParkyData* data, int parkingId) {
    auto* service = get_agent_service(data);
    if (!service) return 0;
    bool ok = service->freeSpot(parkingId);
    sync_mirror(data);
    return ok ? 1 : 0;
}

int agent_occupy_spot(ParkyData* data, int parkingId) {
    auto* service = get_agent_service(data);
    if (!service) return 0;
    bool ok = service->occupySpot(parkingId);
    sync_mirror(data);
    return ok ? 1 : 0;
}

int agent_add_service(ParkyData* data, const Service* service) {
    auto* serviceObj = get_agent_service(data);
    if (!serviceObj || !service) return 0;
    parky::ParkingService s(service->id, service->name, service->description,
                            service->price, service->status);
    bool ok = serviceObj->addService(s);
    sync_mirror(data);
    return ok ? 1 : 0;
}

int agent_update_service(ParkyData* data, const Service* service) {
    auto* serviceObj = get_agent_service(data);
    if (!serviceObj || !service) return 0;
    parky::ParkingService s(service->id, service->name, service->description,
                            service->price, service->status);
    bool ok = serviceObj->updateService(s);
    sync_mirror(data);
    return ok ? 1 : 0;
}

int agent_delete_service(ParkyData* data, int serviceId) {
    auto* serviceObj = get_agent_service(data);
    if (!serviceObj) return 0;
    bool ok = serviceObj->deleteService(serviceId);
    sync_mirror(data);
    return ok ? 1 : 0;
}

int agent_list_services(const ParkyData* data, Service* output, int maxCount) {
    auto* serviceObj = get_agent_service(const_cast<ParkyData*>(data));
    if (!serviceObj || !output || maxCount <= 0) return 0;
    auto services = serviceObj->getServices();
    int count = 0;
    for (const auto& s : services) {
        if (count >= maxCount) break;
        output[count].id = s.getId();
        std::strcpy(output[count].name, s.getName().c_str());
        std::strcpy(output[count].description, s.getDescription().c_str());
        output[count].price = s.getPrice();
        output[count].status = s.getStatus();
        ++count;
    }
    return count;
}

int agent_approve_reservation(ParkyData* data, int reservationId) {
    auto* serviceObj = get_agent_service(data);
    if (!serviceObj) return 0;
    bool ok = serviceObj->approveReservation(reservationId);
    sync_mirror(data);
    return ok ? 1 : 0;
}

int agent_reject_reservation(ParkyData* data, int reservationId) {
    auto* serviceObj = get_agent_service(data);
    if (!serviceObj) return 0;
    bool ok = serviceObj->rejectReservation(reservationId);
    sync_mirror(data);
    return ok ? 1 : 0;
}

int agent_list_reservations(const ParkyData* data, int parkingId, Reservation* output, int maxCount) {
    auto* serviceObj = get_agent_service(const_cast<ParkyData*>(data));
    if (!serviceObj || !output || maxCount <= 0) return 0;
    auto reservations = serviceObj->getReservationsForParking(parkingId);
    int count = 0;
    for (const auto& r : reservations) {
        if (count >= maxCount) break;
        output[count].id = r.getId();
        output[count].citizenId = r.getCitizenId();
        output[count].parkingId = r.getParkingId();
        std::strcpy(output[count].date, r.getDate().c_str());
        std::strcpy(output[count].time, r.getTime().c_str());
        output[count].spotNumber = r.getSpotNumber();
        output[count].status = r.getStatus();
        ++count;
    }
    return count;
}

int agent_submit_issue(ParkyData* data, int agentId,
                       const char* subject, const char* description) {
    auto* serviceObj = get_agent_service(data);
    if (!serviceObj || !subject || !description) return 0;
    bool ok = serviceObj->submitIssue(agentId, subject, description);
    sync_mirror(data);
    return ok ? 1 : 0;
}

int agent_submit_complaint(ParkyData* data, int agentId,
                           const char* subject, const char* description) {
    return agent_submit_issue(data, agentId, subject, description);
}

// Backward compatibility functions for tests
int agent_set_spot_status(ParkyData* data, int parkingId, int status) {
    auto* serviceObj = get_agent_service(data);
    if (!serviceObj) return 0;
    int result = 0;
    if (status == 0) { // PARKING_AVAILABLE
        result = serviceObj->freeSpot(parkingId) ? 1 : 0;
    } else if (status == 1) { // PARKING_OCCUPIED
        result = serviceObj->occupySpot(parkingId) ? 1 : 0;
    }
    sync_mirror(data);
    return result;
}

int agent_resolve_reservation(ParkyData* data, int reservationId, int approved) {
    auto* serviceObj = get_agent_service(data);
    if (!serviceObj) return 0;
    int result;
    if (approved) {
        result = serviceObj->approveReservation(reservationId) ? 1 : 0;
    } else {
        result = serviceObj->rejectReservation(reservationId) ? 1 : 0;
    }
    sync_mirror(data);
    return result;
}

}