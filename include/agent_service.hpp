#ifndef AGENT_SERVICE_HPP
#define AGENT_SERVICE_HPP

#include "storage.hpp"
#include "models.hpp"
#include <string>
#include <vector>
#include <optional>

namespace parky {

class AgentService {
public:
    explicit AgentService(StorageRepository& storage) : storage_(storage) {}

    // Assigned parking lookup
    std::optional<Parking> getAssignedParking(int agentId) const;

    // Spot management
    bool freeSpot(int parkingId);
    bool occupySpot(int parkingId);

    // Service management
    bool addService(const ParkingService& service);
    bool updateService(const ParkingService& service);
    bool deleteService(int serviceId);
    std::vector<ParkingService> getServices() const;

    // Reservation management
    bool approveReservation(int reservationId);
    bool rejectReservation(int reservationId);
    std::vector<Reservation> getReservationsForParking(int parkingId) const;

    // Issue reporting
    bool submitIssue(int agentId, const std::string& subject, const std::string& description);

private:
    StorageRepository& storage_;

    int findParkingIndex(int parkingId) const;
    int findServiceIndex(int serviceId) const;
    int findReservationIndex(int reservationId) const;
    int nextServiceId() const;
    int nextComplaintId() const;
};

} // namespace parky

#endif // AGENT_SERVICE_HPP