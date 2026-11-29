#include "admin_service.hpp"
#include "storage.hpp"
#include "models.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>

namespace parky {

bool AdminService::addUser(const User& user) {
    auto& users = storage_.getUsersPOD();
    if (users.size() >= 1000) return false;

    UserPOD pod = user.toPOD();
    if (pod.id == 0) {
        pod.id = nextUserId();
    }
    users.push_back(pod);
    return storage_.save();
}

bool AdminService::updateUser(const User& user) {
    auto& users = storage_.getUsersPOD();
    for (auto& u : users) {
        if (u.id == user.getId()) {
            u = user.toPOD();
            return storage_.save();
        }
    }
    return false;
}

bool AdminService::deleteUser(int userId) {
    auto& users = storage_.getUsersPOD();
    auto it = std::find_if(users.begin(), users.end(),
                          [userId](const UserPOD& u) { return u.id == userId; });
    if (it == users.end()) return false;
    users.erase(it);
    return storage_.save();
}

std::optional<User> AdminService::getUser(int userId) const {
    const auto& users = storage_.getUsersPOD();
    for (const auto& u : users) {
        if (u.id == userId) {
            return User::fromPOD(u);
        }
    }
    return std::nullopt;
}

std::vector<User> AdminService::getAllUsers() const {
    std::vector<User> result;
    const auto& users = storage_.getUsersPOD();
    result.reserve(users.size());
    for (const auto& u : users) {
        result.push_back(User::fromPOD(u));
    }
    return result;
}

bool AdminService::addParking(const Parking& parking) {
    auto& parkings = storage_.getParkingsPOD();
    if (parkings.size() >= 1000) return false;

    ParkingPOD pod = parking.toPOD();
    if (pod.id == 0) {
        pod.id = nextParkingId();
    }
    parkings.push_back(pod);
    return storage_.save();
}

bool AdminService::updateParking(const Parking& parking) {
    auto& parkings = storage_.getParkingsPOD();
    for (auto& p : parkings) {
        if (p.id == parking.getId()) {
            p = parking.toPOD();
            return storage_.save();
        }
    }
    return false;
}

bool AdminService::deleteParking(int parkingId) {
    auto& parkings = storage_.getParkingsPOD();
    auto it = std::find_if(parkings.begin(), parkings.end(),
                          [parkingId](const ParkingPOD& p) { return p.id == parkingId; });
    if (it == parkings.end()) return false;
    parkings.erase(it);
    return storage_.save();
}

bool AdminService::addAgent(const User& agent) {
    User agentCopy = agent;
    agentCopy.setRole(UserRole::Agent);
    return addUser(agentCopy);
}

bool AdminService::updateAgent(const User& agent) {
    auto optUser = getUser(agent.getId());
    if (!optUser || optUser->getRole() != UserRole::Agent) return false;

    User agentCopy = agent;
    agentCopy.setRole(UserRole::Agent);
    return updateUser(agentCopy);
}

bool AdminService::deleteAgent(int agentId) {
    auto optUser = getUser(agentId);
    if (!optUser || optUser->getRole() != UserRole::Agent) return false;
    return deleteUser(agentId);
}

bool AdminService::assignAgent(int agentId, int parkingId) {
    auto optUser = getUser(agentId);
    if (!optUser || optUser->getRole() != UserRole::Agent) return false;

    const auto& parkings = storage_.getParkingsPOD();
    if (std::none_of(parkings.begin(), parkings.end(),
                    [parkingId](const ParkingPOD& p) { return p.id == parkingId; })) {
        return false;
    }

    User user = *optUser;
    user.setAssignedParkingId(parkingId);
    return updateUser(user);
}

std::vector<Complaint> AdminService::listComplaints(int maxCount) const {
    std::vector<Complaint> result;
    const auto& complaints = storage_.getComplaintsPOD();
    int count = std::min(maxCount, static_cast<int>(complaints.size()));
    result.reserve(count);
    for (int i = 0; i < count; ++i) {
        result.push_back(Complaint::fromPOD(complaints[i]));
    }
    return result;
}

bool AdminService::resolveComplaint(int complaintId) {
    auto& complaints = storage_.getComplaintsPOD();
    for (auto& c : complaints) {
        if (c.id == complaintId) {
            c.status = 2; // Resolved
            return storage_.save();
        }
    }
    return false;
}

bool AdminService::deleteComplaint(int complaintId) {
    auto& complaints = storage_.getComplaintsPOD();
    auto it = std::find_if(complaints.begin(), complaints.end(),
                           [complaintId](const ComplaintPOD& c) { return c.id == complaintId; });
    if (it == complaints.end()) return false;
    complaints.erase(it);
    return storage_.save();
}

double AdminService::parkingOccupancyRate(int parkingId) const {
    const auto& parkings = storage_.getParkingsPOD();
    for (const auto& p : parkings) {
        if (p.id == parkingId) {
            if (p.totalSpots <= 0) return 0.0;
            return static_cast<double>(p.totalSpots - p.availableSpots) /
                   static_cast<double>(p.totalSpots) * 100.0;
        }
    }
    return -1.0;
}

double AdminService::globalOccupancyRate() const {
    const auto& parkings = storage_.getParkingsPOD();
    int totalSpots = 0;
    int occupiedSpots = 0;
    for (const auto& p : parkings) {
        if (p.status == 1) { // Active
            totalSpots += p.totalSpots;
            occupiedSpots += (p.totalSpots - p.availableSpots);
        }
    }
    if (totalSpots <= 0) return 0.0;
    return static_cast<double>(occupiedSpots) / totalSpots * 100.0;
}

double AdminService::parkingRevenue(int parkingId) const {
    const auto& reservations = storage_.getReservationsPOD();
    double revenue = 0.0;

    for (const auto& r : reservations) {
        if (r.parkingId == parkingId && r.status == 1) { // Approved
            revenue += 2.0; // Base hourly rate
        }
    }
    // Services are global, not per-parking in this model
    return revenue;
}

double AdminService::globalRevenue() const {
    const auto& reservations = storage_.getReservationsPOD();
    const auto& services = storage_.getServicesPOD();
    double revenue = 0.0;

    for (const auto& r : reservations) {
        if (r.status == 1) { // Approved
            revenue += 2.0; // Base hourly rate
        }
    }
    // Add service revenue from service-type reservations
    for (const auto& r : reservations) {
        if (r.status == 1 && std::strncmp(r.date, "service", 7) == 0) {
            // Extract service ID from time field "service-N"
            int serviceId = std::atoi(r.time + 8);
            for (const auto& s : services) {
                if (s.id == serviceId && s.status == 1) {
                    revenue += s.price;
                    break;
                }
            }
        }
    }
    return revenue;
}

bool AdminService::exportCsvReport(const std::string& filePath) const {
    std::ofstream file(filePath);
    if (!file.is_open()) return false;

    file << "Parking ID,Name,Address,Total Spots,Available Spots,Occupancy %,Revenue TND,Assigned Agent\n";

    const auto& parkings = storage_.getParkingsPOD();
    const auto& users = storage_.getUsersPOD();

    for (const auto& p : parkings) {
        double occRate = 0.0;
        if (p.totalSpots > 0) {
            occRate = static_cast<double>(p.totalSpots - p.availableSpots) / p.totalSpots * 100.0;
        }
        double rev = parkingRevenue(p.id);

        // Find assigned agent
        std::string agentName = "Unassigned";
        for (const auto& u : users) {
            if (u.role == static_cast<int>(UserRole::Agent) && u.assignedParkingId == p.id) {
                agentName = u.name;
                break;
            }
        }

        file << p.id << ','
             << p.name << ','
             << p.address << ','
             << p.totalSpots << ','
             << p.availableSpots << ','
             << occRate << ','
             << rev << ','
             << agentName << '\n';
    }

    return file.good();
}

int AdminService::findUserIndex(int userId) const {
    const auto& users = storage_.getUsersPOD();
    for (size_t i = 0; i < users.size(); ++i) {
        if (users[i].id == userId) return static_cast<int>(i);
    }
    return -1;
}

int AdminService::findParkingIndex(int parkingId) const {
    const auto& parkings = storage_.getParkingsPOD();
    for (size_t i = 0; i < parkings.size(); ++i) {
        if (parkings[i].id == parkingId) return static_cast<int>(i);
    }
    return -1;
}

int AdminService::findComplaintIndex(int complaintId) const {
    const auto& complaints = storage_.getComplaintsPOD();
    for (size_t i = 0; i < complaints.size(); ++i) {
        if (complaints[i].id == complaintId) return static_cast<int>(i);
    }
    return -1;
}

int AdminService::nextUserId() const {
    const auto& users = storage_.getUsersPOD();
    int maxId = 0;
    for (const auto& u : users) {
        if (u.id > maxId) maxId = u.id;
    }
    return maxId + 1;
}

int AdminService::nextParkingId() const {
    const auto& parkings = storage_.getParkingsPOD();
    int maxId = 0;
    for (const auto& p : parkings) {
        if (p.id > maxId) maxId = p.id;
    }
    return maxId + 1;
}

} // namespace parky

