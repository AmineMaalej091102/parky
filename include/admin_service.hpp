#ifndef ADMIN_SERVICE_HPP
#define ADMIN_SERVICE_HPP

#include "storage.hpp"
#include "models.hpp"
#include <string>
#include <vector>
#include <optional>

namespace parky {

class AdminService {
public:
    explicit AdminService(StorageRepository& storage) : storage_(storage) {}

    // User management
    bool addUser(const User& user);
    bool updateUser(const User& user);
    bool deleteUser(int userId);
    std::optional<User> getUser(int userId) const;
    std::vector<User> getAllUsers() const;

    // Parking management
    bool addParking(const Parking& parking);
    bool updateParking(const Parking& parking);
    bool deleteParking(int parkingId);

    // Agent management
    bool addAgent(const User& agent);
    bool updateAgent(const User& agent);
    bool deleteAgent(int agentId);
    bool assignAgent(int agentId, int parkingId);

    // Complaint management
    std::vector<Complaint> listComplaints(int maxCount = 1000) const;
    bool resolveComplaint(int complaintId);
    bool deleteComplaint(int complaintId);

    // Analytics
    double parkingOccupancyRate(int parkingId) const;
    double globalOccupancyRate() const;
    double parkingRevenue(int parkingId) const;
    double globalRevenue() const;

    // CSV export
    bool exportCsvReport(const std::string& filePath) const;

private:
    StorageRepository& storage_;

    int findUserIndex(int userId) const;
    int findParkingIndex(int parkingId) const;
    int findComplaintIndex(int complaintId) const;
    int nextUserId() const;
    int nextParkingId() const;
};

} // namespace parky

#endif // ADMIN_SERVICE_HPP