#ifndef CITIZEN_SERVICE_HPP
#define CITIZEN_SERVICE_HPP

#include "storage.hpp"
#include "models.hpp"
#include <string>
#include <vector>
#include <optional>

namespace parky {

class CitizenService {
public:
    explicit CitizenService(StorageRepository& storage) : storage_(storage) {}

    // Authentication
    bool registerUser(const User& user);
    std::optional<int> login(const std::string& email, const std::string& password);

    // Parking search
    std::vector<Parking> searchParkings(const std::string& name,
                                        const std::string& address,
                                        bool onlyAvailable) const;

    // Booking
    bool reserveSpot(int citizenId, int parkingId,
                     const std::string& date, const std::string& time,
                     int spotNumber);
    double computeBilling(int parkingId, int serviceId, int hours) const;
    bool bookService(int citizenId, int parkingId, int serviceId);

    // Reviews & complaints
    bool submitReview(int citizenId, int parkingId, int rating, const std::string& comment);
    bool submitComplaint(int citizenId, const std::string& subject, const std::string& description);

    // Reservation management
    bool cancelReservation(int citizenId, int reservationId);

    // HTML receipt generation
    std::string generateHtmlReceipt(int citizenId, int reservationId) const;

    // Reservation lookup
    std::vector<Reservation> getReservationsForCitizen(int citizenId) const;

private:
    StorageRepository& storage_;

    static bool containsWhitespace(const std::string& text);
    static bool validAuthField(const std::string& text);
    static bool validEmail(const std::string& email);
    static bool strongPassword(const std::string& password);
    int nextReservationId() const;
    int nextReviewId() const;
    int nextComplaintId() const;
    std::string findUserName(int userId) const;
    std::string findParkingName(int parkingId) const;
    double getParkingHourlyRate(int parkingId) const;
};

} // namespace parky

#endif // CITIZEN_SERVICE_HPP