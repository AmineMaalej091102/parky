#include "citizen_service.hpp"
#include "storage.hpp"
#include "models.hpp"
#include <algorithm>
#include <sstream>
#include <iomanip>
#include <ctime>

namespace parky {

bool CitizenService::registerUser(const User& user) {
    if (!validAuthField(user.getName()) ||
        !validAuthField(user.getPassword()) ||
        !strongPassword(user.getPassword()) ||
        !validEmail(user.getEmail())) {
        return false;
    }

    auto& users = storage_.getUsersPOD();
    if (users.size() >= 1000) return false;

    // Check for duplicates
    for (const auto& u : users) {
        if (std::strcmp(u.email, user.getEmail().c_str()) == 0 ||
            std::strcmp(u.name, user.getName().c_str()) == 0) {
            return false;
        }
    }

    User newUser = user;
    newUser.setRole(UserRole::Citizen);
    UserPOD pod = newUser.toPOD();
    if (pod.id == 0) {
        pod.id = nextReservationId(); // Reuse for user ID
    }
    users.push_back(pod);
    return storage_.save();
}

std::optional<int> CitizenService::login(const std::string& email, const std::string& password) {
    if (!validEmail(email) || !validAuthField(password)) {
        return std::nullopt;
    }

    const auto& users = storage_.getUsersPOD();
    for (const auto& u : users) {
        if (u.role == static_cast<int>(UserRole::Citizen) &&
            std::strcmp(u.email, email.c_str()) == 0 &&
            std::strcmp(u.password, password.c_str()) == 0) {
            return u.id;
        }
    }
    return std::nullopt;
}

std::vector<Parking> CitizenService::searchParkings(const std::string& name,
                                                    const std::string& address,
                                                    bool onlyAvailable) const {
    std::vector<Parking> result;
    const auto& parkings = storage_.getParkingsPOD();

    for (const auto& p : parkings) {
        if (!name.empty() && std::strstr(p.name, name.c_str()) == nullptr) continue;
        if (!address.empty() && std::strstr(p.address, address.c_str()) == nullptr) continue;
        if (onlyAvailable && p.availableSpots <= 0) continue;

        result.push_back(Parking::fromPOD(p));
    }
    return result;
}

bool CitizenService::reserveSpot(int citizenId, int parkingId,
                                 const std::string& date, const std::string& time,
                                 int spotNumber) {
    auto& parkings = storage_.getParkingsPOD();
    auto& reservations = storage_.getReservationsPOD();

    // Find parking with available spots
    for (auto& p : parkings) {
        if (p.id == parkingId && p.availableSpots > 0) {
            if (reservations.size() >= 1000) return false;

            ReservationPOD r{};
            r.id = nextReservationId();
            r.citizenId = citizenId;
            r.parkingId = parkingId;
            std::strncpy(r.date, date.c_str(), 63);
            std::strncpy(r.time, time.c_str(), 63);
            r.spotNumber = spotNumber;
            r.status = 0; // Pending

            reservations.push_back(r);
            --p.availableSpots;
            return storage_.save();
        }
    }
    return false;
}

double CitizenService::computeBilling(int parkingId, int serviceId, int hours) const {
    double total = 0.0;

    if (hours > 0) {
        total = static_cast<double>(hours) * getParkingHourlyRate(parkingId);
    }

    if (serviceId > 0) {
        const auto& services = storage_.getServicesPOD();
        for (const auto& s : services) {
            if (s.id == serviceId && s.status == 1) {
                total += s.price;
                break;
            }
        }
    }
    return total;
}

bool CitizenService::bookService(int citizenId, int parkingId, int serviceId) {
    const auto& services = storage_.getServicesPOD();
    auto& reservations = storage_.getReservationsPOD();

    for (const auto& s : services) {
        if (s.id == serviceId && s.status == 1) {
            if (reservations.size() >= 1000) return false;

            ReservationPOD r{};
            r.id = nextReservationId();
            r.citizenId = citizenId;
            r.parkingId = parkingId;
            std::strcpy(r.date, "service");
            std::snprintf(r.time, sizeof(r.time), "service-%d", serviceId);
            r.spotNumber = 0;
            r.status = 0; // Pending

            reservations.push_back(r);
            return storage_.save();
        }
    }
    return false;
}

bool CitizenService::submitReview(int citizenId, int parkingId, int rating, const std::string& comment) {
    auto& reviews = storage_.getReviewsPOD();
    if (reviews.size() >= 1000 || rating < 1 || rating > 5) {
        return false;
    }

    ReviewPOD r{};
    r.id = nextReviewId();
    r.citizenId = citizenId;
    r.parkingId = parkingId;
    r.rating = rating;
    std::strncpy(r.comment, comment.c_str(), 127);

    reviews.push_back(r);
    return storage_.save();
}

bool CitizenService::submitComplaint(int citizenId, const std::string& subject, const std::string& description) {
    auto& complaints = storage_.getComplaintsPOD();
    if (complaints.size() >= 1000) return false;

    ComplaintPOD c{};
    c.id = nextComplaintId();
    c.citizenId = citizenId;
    std::strncpy(c.subject, subject.c_str(), 63);
    std::strncpy(c.description, description.c_str(), 127);
    c.status = 0; // Pending

    complaints.push_back(c);
    return storage_.save();
}

bool CitizenService::cancelReservation(int citizenId, int reservationId) {
    auto& reservations = storage_.getReservationsPOD();

    for (auto& r : reservations) {
        if (r.id == reservationId && r.citizenId == citizenId) {
            if (r.status != 0) return false; // Only pending can be cancelled

            // If it's a spot reservation (not service), free the spot
            if (std::strncmp(r.date, "service", 7) != 0) {
                auto& parkings = storage_.getParkingsPOD();
                for (auto& p : parkings) {
                    if (p.id == r.parkingId) {
                        ++p.availableSpots;
                        break;
                    }
                }
            }

            r.status = 3; // Rejected (cancelled)
            return storage_.save();
        }
    }
    return false;
}

std::string CitizenService::generateHtmlReceipt(int citizenId, int reservationId) const {
    const auto& reservations = storage_.getReservationsPOD();
    const auto& parkings = storage_.getParkingsPOD();
    const auto& services = storage_.getServicesPOD();

    const ReservationPOD* res = nullptr;
    for (const auto& r : reservations) {
        if (r.id == reservationId && r.citizenId == citizenId) {
            res = &r;
            break;
        }
    }
    if (!res) return "";

    const ParkingPOD* parking = nullptr;
    for (const auto& p : parkings) {
        if (p.id == res->parkingId) {
            parking = &p;
            break;
        }
    }

    const char* statusStr = "Pending";
    switch (res->status) {
        case 1: statusStr = "Approved"; break;
        case 2: statusStr = "Completed"; break;
        case 3: statusStr = "Rejected"; break;
    }

    std::ostringstream html;
    html << "<!DOCTYPE html>\n<html>\n<head>\n";
    html << "<meta charset=\"UTF-8\">\n";
    html << "<title>Parky Receipt</title>\n";
    html << "<style>\n";
    html << "body { font-family: Arial, sans-serif; margin: 40px; color: #333; }\n";
    html << ".receipt { border: 2px solid #1B2A4A; padding: 30px; max-width: 600px; margin: 0 auto; }\n";
    html << ".header { text-align: center; border-bottom: 2px solid #1B2A4A; padding-bottom: 20px; margin-bottom: 20px; }\n";
    html << ".logo { color: #1B2A4A; font-size: 28px; font-weight: bold; margin-bottom: 10px; }\n";
    html << ".details { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; margin-bottom: 20px; }\n";
    html << ".label { font-weight: bold; color: #555; }\n";
    html << ".value { color: #333; }\n";
    html << ".total { text-align: right; font-size: 18px; font-weight: bold; color: #1B2A4A; margin-top: 20px; }\n";
    html << ".footer { text-align: center; margin-top: 30px; color: #888; font-size: 12px; }\n";
    html << "</style>\n</head>\n<body>\n";
    html << "<div class=\"receipt\">\n";
    html << "<div class=\"header\">\n";
    html << "<div class=\"logo\">PARKY</div>\n";
    html << "<div>Parking & Services Receipt</div>\n";
    html << "</div>\n";
    html << "<div class=\"details\">\n";
    html << "<div class=\"label\">Receipt ID:</div><div class=\"value\">" << res->id << "</div>\n";
    html << "<div class=\"label\">Date:</div><div class=\"value\">" << res->date << "</div>\n";
    html << "<div class=\"label\">Time:</div><div class=\"value\">" << res->time << "</div>\n";
    if (parking) {
        html << "<div class=\"label\">Parking:</div><div class=\"value\">" << parking->name << "</div>\n";
        if (res->spotNumber > 0) {
            html << "<div class=\"label\">Spot:</div><div class=\"value\">" << res->spotNumber << "</div>\n";
        }
    }
    html << "<div class=\"label\">Status:</div><div class=\"value\">" << statusStr << "</div>\n";

    // Calculate total
    double total = 0.0;
    if (std::strncmp(res->date, "service", 7) == 0) {
        int serviceId = std::atoi(res->time + 8);
        for (const auto& s : services) {
            if (s.id == serviceId && s.status == 1) {
                total = s.price;
                html << "<div class=\"label\">Service:</div><div class=\"value\">" << s.name << " - " << s.price << " TND</div>\n";
                break;
            }
        }
    } else {
        total = getParkingHourlyRate(res->parkingId);
        if (total > 0) {
            html << "<div class=\"label\">Parking Fee:</div><div class=\"value\">" << total << " TND</div>\n";
        }
    }

    html << "</div>\n";
    html << "<div class=\"total\">Total: " << std::fixed << std::setprecision(2) << total << " TND</div>\n";
    html << "<div class=\"footer\">Thank you for using Parky!</div>\n";
    html << "</div>\n</body>\n</html>";

    return html.str();
}

std::vector<Reservation> CitizenService::getReservationsForCitizen(int citizenId) const {
    std::vector<Reservation> result;
    const auto& reservations = storage_.getReservationsPOD();
    for (const auto& r : reservations) {
        if (r.citizenId == citizenId) {
            result.push_back(Reservation::fromPOD(r));
        }
    }
    return result;
}

bool CitizenService::containsWhitespace(const std::string& text) {
    for (char c : text) {
        if (std::isspace(static_cast<unsigned char>(c)) || c == '|' ||
            c == '\n' || c == '\r' || c == '\t') {
            return true;
        }
    }
    return false;
}

bool CitizenService::validAuthField(const std::string& text) {
    if (text.length() < 3) return false;
    if (containsWhitespace(text)) return false;
    for (char c : text) {
        if (!std::isspace(static_cast<unsigned char>(c))) return true;
    }
    return false;
}

bool CitizenService::validEmail(const std::string& email) {
    return validAuthField(email) &&
           email.find('@') != std::string::npos &&
           email.find('.') != std::string::npos;
}

bool CitizenService::strongPassword(const std::string& password) {
    if (password.length() < 8) return false;
    bool hasUpper = false, hasLower = false, hasDigit = false;
    for (char c : password) {
        if (std::isupper(static_cast<unsigned char>(c))) hasUpper = true;
        else if (std::islower(static_cast<unsigned char>(c))) hasLower = true;
        else if (std::isdigit(static_cast<unsigned char>(c))) hasDigit = true;
    }
    return hasUpper && hasLower && hasDigit;
}

int CitizenService::nextReservationId() const {
    const auto& reservations = storage_.getReservationsPOD();
    int maxId = 0;
    for (const auto& r : reservations) {
        if (r.id > maxId) maxId = r.id;
    }
    return maxId + 1;
}

int CitizenService::nextReviewId() const {
    const auto& reviews = storage_.getReviewsPOD();
    int maxId = 0;
    for (const auto& r : reviews) {
        if (r.id > maxId) maxId = r.id;
    }
    return maxId + 1;
}

int CitizenService::nextComplaintId() const {
    const auto& complaints = storage_.getComplaintsPOD();
    int maxId = 0;
    for (const auto& c : complaints) {
        if (c.id > maxId) maxId = c.id;
    }
    return maxId + 1;
}

std::string CitizenService::findUserName(int userId) const {
    const auto& users = storage_.getUsersPOD();
    for (const auto& u : users) {
        if (u.id == userId) return u.name;
    }
    return "Unknown";
}

std::string CitizenService::findParkingName(int parkingId) const {
    const auto& parkings = storage_.getParkingsPOD();
    for (const auto& p : parkings) {
        if (p.id == parkingId) return p.name;
    }
    return "Unknown";
}

double CitizenService::getParkingHourlyRate(int parkingId) const {
    // Fixed hourly rate for all parkings
    (void)parkingId;
    return 2.0;
}

} // namespace parky

