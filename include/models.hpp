#ifndef MODELS_HPP
#define MODELS_HPP

#include <string>
#include <vector>
#include <cstdint>
#include <cstddef>
#include <cstring>

namespace parky {

constexpr size_t NAME_LENGTH = 64;
constexpr size_t TEXT_LENGTH = 128;

// Copy src into dst, truncating to dstSize-1 bytes and always NUL-terminating.
// Replaces raw bounded string copying so the CERT STR32-C rule is satisfied.
inline void safeCopy(char* dst, std::size_t dstSize, const std::string& src) {
    if (!dst || dstSize == 0) return;
    std::size_t n = src.size();
    if (n > dstSize - 1) n = dstSize - 1;
    std::memcpy(dst, src.data(), n);
    dst[n] = '\0';
}

enum class UserRole : int {
    Admin = 1,
    Agent = 2,
    Citizen = 3
};

enum class ReservationStatus : int {
    Pending = 0,
    Approved = 1,
    Completed = 2,
    Rejected = 3
};

enum class EntityStatus : int {
    Inactive = 0,
    Active = 1,
    Resolved = 2
};

struct UserPOD {
    int id;
    char name[NAME_LENGTH];
    char password[NAME_LENGTH];
    char email[NAME_LENGTH];
    char avatarPath[TEXT_LENGTH];
    int role;
    int assignedParkingId;

    UserPOD() : id(0), role(0), assignedParkingId(0) {
        std::memset(name, 0, NAME_LENGTH);
        std::memset(password, 0, NAME_LENGTH);
        std::memset(email, 0, NAME_LENGTH);
        std::memset(avatarPath, 0, TEXT_LENGTH);
    }
};

struct ParkingPOD {
    int id;
    char name[NAME_LENGTH];
    char address[TEXT_LENGTH];
    int totalSpots;
    int availableSpots;
    int status;

    ParkingPOD() : id(0), totalSpots(0), availableSpots(0), status(0) {
        std::memset(name, 0, NAME_LENGTH);
        std::memset(address, 0, TEXT_LENGTH);
    }
};

struct ReservationPOD {
    int id;
    int citizenId;
    int parkingId;
    char date[NAME_LENGTH];
    char time[NAME_LENGTH];
    int spotNumber;
    int status;

    ReservationPOD() : id(0), citizenId(0), parkingId(0), spotNumber(0), status(0) {
        std::memset(date, 0, NAME_LENGTH);
        std::memset(time, 0, NAME_LENGTH);
    }
};

struct ServicePOD {
    int id;
    char name[NAME_LENGTH];
    char description[TEXT_LENGTH];
    float price;
    int status;

    ServicePOD() : id(0), price(0.0f), status(0) {
        std::memset(name, 0, NAME_LENGTH);
        std::memset(description, 0, TEXT_LENGTH);
    }
};

struct ReviewPOD {
    int id;
    int citizenId;
    int parkingId;
    int rating;
    char comment[TEXT_LENGTH];

    ReviewPOD() : id(0), citizenId(0), parkingId(0), rating(0) {
        std::memset(comment, 0, TEXT_LENGTH);
    }
};

struct ComplaintPOD {
    int id;
    int citizenId;
    char subject[NAME_LENGTH];
    char description[TEXT_LENGTH];
    int status;

    ComplaintPOD() : id(0), citizenId(0), status(0) {
        std::memset(subject, 0, NAME_LENGTH);
        std::memset(description, 0, TEXT_LENGTH);
    }
};

class User {
public:
    User() = default;

    User(int id_, const std::string& name_, const std::string& password_,
         const std::string& email_, UserRole role_, int assignedParkingId_ = 0,
         const std::string& avatarPath_ = "")
        : id(id_), name(name_), password(password_), email(email_),
          role(role_), assignedParkingId(assignedParkingId_), avatarPath(avatarPath_) {}

    int getId() const { return id; }
    const std::string& getName() const { return name; }
    const std::string& getPassword() const { return password; }
    const std::string& getEmail() const { return email; }
    UserRole getRole() const { return role; }
    int getAssignedParkingId() const { return assignedParkingId; }
    const std::string& getAvatarPath() const { return avatarPath; }

    void setId(int id_) { id = id_; }
    void setName(const std::string& name_) { name = name_; }
    void setPassword(const std::string& password_) { password = password_; }
    void setEmail(const std::string& email_) { email = email_; }
    void setRole(UserRole role_) { role = role_; }
    void setAssignedParkingId(int id) { assignedParkingId = id; }
    void setAvatarPath(const std::string& path) { avatarPath = path; }

    bool isStrongPassword() const {
        if (password.length() < 8) return false;
        bool hasUpper = false, hasLower = false, hasDigit = false;
        for (char c : password) {
            if (c >= 'A' && c <= 'Z') hasUpper = true;
            else if (c >= 'a' && c <= 'z') hasLower = true;
            else if (c >= '0' && c <= '9') hasDigit = true;
        }
        return hasUpper && hasLower && hasDigit;
    }

    UserPOD toPOD() const {
        UserPOD pod;
        pod.id = id;
        safeCopy(pod.name, NAME_LENGTH, name);
        safeCopy(pod.password, NAME_LENGTH, password);
        safeCopy(pod.email, NAME_LENGTH, email);
        safeCopy(pod.avatarPath, TEXT_LENGTH, avatarPath);
        pod.role = static_cast<int>(role);
        pod.assignedParkingId = assignedParkingId;
        return pod;
    }

    static User fromPOD(const UserPOD& pod) {
        return User(pod.id, pod.name, pod.password, pod.email,
                    static_cast<UserRole>(pod.role), pod.assignedParkingId, pod.avatarPath);
    }

    int id = 0;
    std::string name;
    std::string password;
    std::string email;
    UserRole role = UserRole::Citizen;
    int assignedParkingId = 0;
    std::string avatarPath;
};

class Parking {
public:
    Parking() = default;

    Parking(int id_, const std::string& name_, const std::string& address_,
            int totalSpots_, int availableSpots_, int status_ = 1)
        : id(id_), name(name_), address(address_),
          totalSpots(totalSpots_), availableSpots(availableSpots_), status(status_) {}

    int getId() const { return id; }
    const std::string& getName() const { return name; }
    const std::string& getAddress() const { return address; }
    int getTotalSpots() const { return totalSpots; }
    int getAvailableSpots() const { return availableSpots; }
    int getStatus() const { return status; }

    void setId(int id_) { id = id_; }
    void setName(const std::string& name_) { name = name_; }
    void setAddress(const std::string& address_) { address = address_; }
    void setTotalSpots(int spots) { totalSpots = spots; }
    void setAvailableSpots(int spots) { availableSpots = spots; }
    void setStatus(int status_) { status = status_; }

    float occupancyRate() const {
        if (totalSpots <= 0) return 0.0f;
        return static_cast<float>(totalSpots - availableSpots) / totalSpots * 100.0f;
    }

    int occupiedSpots() const { return totalSpots - availableSpots; }

    ParkingPOD toPOD() const {
        ParkingPOD pod;
        pod.id = id;
        safeCopy(pod.name, NAME_LENGTH, name);
        safeCopy(pod.address, TEXT_LENGTH, address);
        pod.totalSpots = totalSpots;
        pod.availableSpots = availableSpots;
        pod.status = status;
        return pod;
    }

    static Parking fromPOD(const ParkingPOD& pod) {
        return Parking(pod.id, pod.name, pod.address, pod.totalSpots, pod.availableSpots, pod.status);
    }

    int id = 0;
    std::string name;
    std::string address;
    int totalSpots = 0;
    int availableSpots = 0;
    int status = 0;
};

class Reservation {
public:
    Reservation() = default;

    Reservation(int id_, int citizenId_, int parkingId_,
                const std::string& date_, const std::string& time_,
                int spotNumber_, int status_ = 0)
        : id(id_), citizenId(citizenId_), parkingId(parkingId_),
          date(date_), time(time_), spotNumber(spotNumber_), status(status_) {}

    int getId() const { return id; }
    int getCitizenId() const { return citizenId; }
    int getParkingId() const { return parkingId; }
    const std::string& getDate() const { return date; }
    const std::string& getTime() const { return time; }
    int getSpotNumber() const { return spotNumber; }
    int getStatus() const { return status; }

    void setId(int id_) { id = id_; }
    void setCitizenId(int id) { citizenId = id; }
    void setParkingId(int id) { parkingId = id; }
    void setDate(const std::string& date_) { date = date_; }
    void setTime(const std::string& time_) { time = time_; }
    void setSpotNumber(int num) { spotNumber = num; }
    void setStatus(int status_) { status = status_; }

    float calculateTotal(float hourlyRate, int hours = 1) const {
        return hourlyRate * hours;
    }

    ReservationPOD toPOD() const {
        ReservationPOD pod;
        pod.id = id;
        pod.citizenId = citizenId;
        pod.parkingId = parkingId;
        safeCopy(pod.date, NAME_LENGTH, date);
        safeCopy(pod.time, NAME_LENGTH, time);
        pod.spotNumber = spotNumber;
        pod.status = status;
        return pod;
    }

    static Reservation fromPOD(const ReservationPOD& pod) {
        return Reservation(pod.id, pod.citizenId, pod.parkingId, pod.date, pod.time, pod.spotNumber, pod.status);
    }

    int id = 0;
    int citizenId = 0;
    int parkingId = 0;
    std::string date;
    std::string time;
    int spotNumber = 0;
    int status = 0;
};

class ParkingService {
public:
    ParkingService() = default;

    ParkingService(int id_, const std::string& name_, const std::string& description_,
                   float price_, int status_ = 1)
        : id(id_), name(name_), description(description_), price(price_), status(status_) {}

    int getId() const { return id; }
    const std::string& getName() const { return name; }
    const std::string& getDescription() const { return description; }
    float getPrice() const { return price; }
    int getStatus() const { return status; }

    void setId(int id_) { id = id_; }
    void setName(const std::string& name_) { name = name_; }
    void setDescription(const std::string& desc) { description = desc; }
    void setPrice(float price_) { price = price_; }
    void setStatus(int status_) { status = status_; }

    ServicePOD toPOD() const {
        ServicePOD pod;
        pod.id = id;
        safeCopy(pod.name, NAME_LENGTH, name);
        safeCopy(pod.description, TEXT_LENGTH, description);
        pod.price = price;
        pod.status = status;
        return pod;
    }

    static ParkingService fromPOD(const ServicePOD& pod) {
        return ParkingService(pod.id, pod.name, pod.description, pod.price, pod.status);
    }

    int id = 0;
    std::string name;
    std::string description;
    float price = 0.0f;
    int status = 0;
};

class Review {
public:
    Review() = default;

    Review(int id_, int citizenId_, int parkingId_, int rating_,
           const std::string& comment_)
        : id(id_), citizenId(citizenId_), parkingId(parkingId_), rating(rating_), comment(comment_) {}

    int getId() const { return id; }
    int getCitizenId() const { return citizenId; }
    int getParkingId() const { return parkingId; }
    int getRating() const { return rating; }
    const std::string& getComment() const { return comment; }

    void setId(int id_) { id = id_; }
    void setCitizenId(int id) { citizenId = id; }
    void setParkingId(int id) { parkingId = id; }
    void setRating(int rating_) { rating = rating_; }
    void setComment(const std::string& comment_) { comment = comment_; }

    ReviewPOD toPOD() const {
        ReviewPOD pod;
        pod.id = id;
        pod.citizenId = citizenId;
        pod.parkingId = parkingId;
        pod.rating = rating;
        safeCopy(pod.comment, TEXT_LENGTH, comment);
        return pod;
    }

    static Review fromPOD(const ReviewPOD& pod) {
        return Review(pod.id, pod.citizenId, pod.parkingId, pod.rating, pod.comment);
    }

    int id = 0;
    int citizenId = 0;
    int parkingId = 0;
    int rating = 0;
    std::string comment;
};

class Complaint {
public:
    Complaint() = default;

    Complaint(int id_, int citizenId_, const std::string& subject_,
              const std::string& description_, int status_ = 0)
        : id(id_), citizenId(citizenId_), subject(subject_), description(description_), status(status_) {}

    int getId() const { return id; }
    int getCitizenId() const { return citizenId; }
    const std::string& getSubject() const { return subject; }
    const std::string& getDescription() const { return description; }
    int getStatus() const { return status; }

    void setId(int id_) { id = id_; }
    void setCitizenId(int id) { citizenId = id; }
    void setSubject(const std::string& subject_) { subject = subject_; }
    void setDescription(const std::string& desc) { description = desc; }
    void setStatus(int status_) { status = status_; }

    ComplaintPOD toPOD() const {
        ComplaintPOD pod;
        pod.id = id;
        pod.citizenId = citizenId;
        safeCopy(pod.subject, NAME_LENGTH, subject);
        safeCopy(pod.description, TEXT_LENGTH, description);
        pod.status = status;
        return pod;
    }

    static Complaint fromPOD(const ComplaintPOD& pod) {
        return Complaint(pod.id, pod.citizenId, pod.subject, pod.description, pod.status);
    }

    int id = 0;
    int citizenId = 0;
    std::string subject;
    std::string description;
    int status = 0;
};

} // namespace parky

#endif // MODELS_HPP