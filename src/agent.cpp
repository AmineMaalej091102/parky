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

