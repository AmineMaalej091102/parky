#include "storage.hpp"

#include <cstdio>
#include <cstring>
#include <sys/stat.h>
#include <errno.h>
#include <cstdint>
#include <cstdlib>

namespace parky {

bool StorageRepository::ensureDataDir() {
    struct stat info;

    if (mkdir(DATA_DIR, S_IRWXU) != 0 && errno != EEXIST) {
        return false;
    }
    if (stat(DATA_DIR, &info) != 0 || !S_ISDIR(info.st_mode)) {
        return false;
    }

    std::string avatarsDir = std::string(DATA_DIR) + "/avatars";
    if (mkdir(avatarsDir.c_str(), S_IRWXU) != 0 && errno != EEXIST) {
        return false;
    }
    if (stat(avatarsDir.c_str(), &info) != 0 || !S_ISDIR(info.st_mode)) {
        return false;
    }

    return true;
}

bool StorageRepository::fileExists(const std::string& path) const {
    struct stat info;
    return stat(path.c_str(), &info) == 0 && S_ISREG(info.st_mode);
}

bool StorageRepository::loadLegacy() {
    if (!ensureDataDir()) return false;

    FILE* file = nullptr;
    int count = 0;
    char line[512];

    file = fopen("data/users.txt", "r");
    if (!file) return false;

    users.clear();
    while (count < 1000) {
        int parsed, roleValue, assignedParkingId;
        char avatarPath[TEXT_LENGTH];
        UserPOD user{};
        if (fgets(line, sizeof(line), file) == nullptr) break;

        parsed = sscanf(line, "%d %63s %63s %63s %d %d %127s",
                        &user.id, user.name, user.password,
                        user.email, &roleValue, &assignedParkingId, avatarPath);
        if (parsed == 7) {
            user.role = roleValue;
            user.assignedParkingId = assignedParkingId;
            safeCopy(user.avatarPath, TEXT_LENGTH, std::string(avatarPath));
            if (std::strcmp(user.avatarPath, "none") == 0)
                user.avatarPath[0] = '\0';
        } else {
            parsed = sscanf(line, "%d %63s %63s %63s %d %d",
                            &user.id, user.name, user.password,
                            user.email, &roleValue, &assignedParkingId);
            if (parsed != 6) continue;
            user.role = roleValue;
            user.assignedParkingId = assignedParkingId;
            user.avatarPath[0] = '\0';
        }
        users.push_back(user);
        ++count;
    }
    fclose(file);

    file = fopen("data/parkings.txt", "r");
    if (file) {
        parkings.clear();
        count = 0;
        ParkingPOD parking{};
        while (count < 1000 &&
               fscanf(file, "%d %63s %127s %d %d %d",
                      &parking.id, parking.name, parking.address,
                      &parking.totalSpots, &parking.availableSpots, &parking.status) == 6) {
            parkings.push_back(parking);
            ++count;
        }
        fclose(file);
    }

    file = fopen("data/reservations.txt", "r");
    if (file) {
        reservations.clear();
        count = 0;
        ReservationPOD res{};
        while (count < 1000 &&
               fscanf(file, "%d %d %d %63s %63s %d %d",
                      &res.id, &res.citizenId, &res.parkingId,
                      res.date, res.time,
                      &res.spotNumber, &res.status) == 7) {
            reservations.push_back(res);
            ++count;
        }
        fclose(file);
    }

    file = fopen("data/services.txt", "r");
    if (file) {
        services.clear();
        count = 0;
        ServicePOD svc{};
        while (count < 1000 &&
               fscanf(file, "%d %63s %127s %f %d",
                      &svc.id, svc.name, svc.description,
                      &svc.price, &svc.status) == 5) {
            services.push_back(svc);
            ++count;
        }
        fclose(file);
    }

    file = fopen("data/reviews.txt", "r");
    if (file) {
        reviews.clear();
        count = 0;
        ReviewPOD review{};
        while (count < 1000 &&
               fscanf(file, "%d %d %d %d %127s",
                      &review.id, &review.citizenId, &review.parkingId,
                      &review.rating, review.comment) == 5) {
            reviews.push_back(review);
            ++count;
        }
        fclose(file);
    }

    file = fopen("data/complaints.txt", "r");
    if (file) {
        complaints.clear();
        count = 0;
        ComplaintPOD complaint{};
        while (count < 1000 &&
               fscanf(file, "%d %d %63s %127s %d",
                      &complaint.id, &complaint.citizenId,
                      complaint.subject, complaint.description,
                      &complaint.status) == 5) {
            complaints.push_back(complaint);
            ++count;
        }
        fclose(file);
    }

    return true;
}

int StorageRepository::init() {
    if (!ensureDataDir()) return -1;

    static const char* binaryFiles[] = {
        "data/users.dat", "data/parkings.dat", "data/reservations.dat",
        "data/services.dat", "data/reviews.dat", "data/complaints.dat"
    };
    static const char* legacyFiles[] = {
        "data/users.txt", "data/parkings.txt", "data/reservations.txt",
        "data/services.txt", "data/reviews.txt", "data/complaints.txt"
    };

    bool anyBinary = false;
    bool anyLegacy = false;

    for (size_t i = 0; i < 6; ++i) {
        anyBinary |= fileExists(binaryFiles[i]);
        anyLegacy |= fileExists(legacyFiles[i]);
    }

    if (!anyBinary && anyLegacy) {
        if (loadLegacy() &&
            (users.size() + parkings.size() + reservations.size() +
             services.size() + reviews.size() + complaints.size() > 0) &&
            saveAll()) {
            return 0;
        }
    }

    if (load() && parkings.size() >= 2) {
        return 0;
    }

    seedData();
    return generateDemoData() ? 0 : -1;
}

int StorageRepository::load() {
    if (!ensureDataDir()) return 0;

    return loadRecords<UserPOD>("data/users.dat", users) &&
           loadRecords<ParkingPOD>("data/parkings.dat", parkings) &&
           loadRecords<ReservationPOD>("data/reservations.dat", reservations) &&
           loadRecords<ServicePOD>("data/services.dat", services) &&
           loadRecords<ReviewPOD>("data/reviews.dat", reviews) &&
           loadRecords<ComplaintPOD>("data/complaints.dat", complaints);
}

int StorageRepository::save() {
    return saveAll();
}

bool StorageRepository::saveAll() {
    return saveRecords<UserPOD>("data/users.dat", users) &&
           saveRecords<ParkingPOD>("data/parkings.dat", parkings) &&
           saveRecords<ReservationPOD>("data/reservations.dat", reservations) &&
           saveRecords<ServicePOD>("data/services.dat", services) &&
           saveRecords<ReviewPOD>("data/reviews.dat", reviews) &&
           saveRecords<ComplaintPOD>("data/complaints.dat", complaints);
}

void StorageRepository::seed() {
    seedData();
}

void StorageRepository::seedData() {
    users.clear();
    parkings.clear();
    reservations.clear();
    services.clear();
    reviews.clear();
    complaints.clear();

    UserPOD admin{};
    admin.id = 1;
    safeCopy(admin.name, sizeof(admin.name), "admin");
    safeCopy(admin.password, sizeof(admin.password), "admin");
    safeCopy(admin.email, sizeof(admin.email), "admin@parky.local");
    admin.role = 1; // USER_ADMIN
    admin.assignedParkingId = 0;
    users.push_back(admin);

    UserPOD agent{};
    agent.id = 2;
    safeCopy(agent.name, sizeof(agent.name), "agent");
    safeCopy(agent.password, sizeof(agent.password), "agent");
    safeCopy(agent.email, sizeof(agent.email), "agent@parky.local");
    agent.role = 2; // USER_AGENT
    agent.assignedParkingId = 1;
    users.push_back(agent);

    UserPOD citizen{};
    citizen.id = 3;
    safeCopy(citizen.name, sizeof(citizen.name), "citizen");
    safeCopy(citizen.password, sizeof(citizen.password), "citizen");
    safeCopy(citizen.email, sizeof(citizen.email), "citizen@parky.local");
    citizen.role = 3; // USER_CITIZEN
    citizen.assignedParkingId = 0;
    users.push_back(citizen);

    ParkingPOD parking{};
    parking.id = 1;
    safeCopy(parking.name, sizeof(parking.name), "Central_Parking");
    safeCopy(parking.address, sizeof(parking.address), "City_Center");
    parking.totalSpots = 50;
    parking.availableSpots = 50;
    parking.status = 1;
    parkings.push_back(parking);

    ServicePOD service{};
    service.id = 1;
    safeCopy(service.name, sizeof(service.name), "Car_Wash");
    safeCopy(service.description, sizeof(service.description), "Basic_exterior_wash");
    service.price = 10.0f;
    service.status = 1;
    services.push_back(service);
}

bool StorageRepository::generateDemoData() {
    static const char* parkingNames[] = {
        "Tunis_Centre", "Lac_1", "Ariana", "Menzah",
        "La_Marsa", "Centre_Urbain_Nord", "Ennasr", "Gammarth",
        "La_Goulette", "Le_Bardo", "Sidi_Bou_Said", "Manar_1"
    };
    static const char* parkingAddresses[] = {
        "Tunis_Centre_Ville", "Berges_du_Lac_1", "Ariana_City",
        "El_Menzah_4", "La_Marsa_Centre", "Les_Berges_du_Lac_2",
        "Ennasr_2", "Gammarth_Centre", "La_Goulette_Port",
        "Le_Bardo_City", "Sidi_Bou_Said_Village", "El_Menar"
    };
    static const char* agentNames[] = {
        "agent_sami", "agent_nadia", "agent_amine",
        "agent_leila", "agent_youssef"
    };
    static const char* agentEmails[] = {
        "sami@parky.tn", "nadia@parky.tn", "amine@parky.tn",
        "leila@parky.tn", "youssef@parky.tn"
    };
    static const char* citizenNames[] = {
        "yasmine", "karim", "ines", "mehdi", "salma",
        "rami", "amira", "nour"
    };
    static const char* citizenEmails[] = {
        "yasmine@demo.tn", "karim@demo.tn", "ines@demo.tn",
        "mehdi@demo.tn", "salma@demo.tn", "rami@demo.tn",
        "amira@demo.tn", "nour@demo.tn"
    };

    users.clear();
    {
        UserPOD u{};
        u.id = 1;
        safeCopy(u.name, sizeof(u.name), "admin");
        safeCopy(u.password, sizeof(u.password), "admin");
        safeCopy(u.email, sizeof(u.email), "admin@parky.local");
        u.role = 1; // USER_ADMIN
        users.push_back(u);
    }

    for (int i = 0; i < 5; ++i) {
        UserPOD u{};
        u.id = i + 2;
        safeCopy(u.name, sizeof(u.name), agentNames[i]);
        safeCopy(u.password, sizeof(u.password), "agent123");
        safeCopy(u.email, sizeof(u.email), agentEmails[i]);
        u.role = 2; // USER_AGENT
        u.assignedParkingId = i + 1;
        users.push_back(u);
    }
    for (int i = 0; i < 8; ++i) {
        UserPOD u{};
        u.id = 7 + i;
        safeCopy(u.name, sizeof(u.name), citizenNames[i]);
        safeCopy(u.password, sizeof(u.password), "citizen123");
        safeCopy(u.email, sizeof(u.email), citizenEmails[i]);
        u.role = 3; // USER_CITIZEN
        users.push_back(u);
    }

    parkings.clear();
    for (int i = 0; i < 12; ++i) {
        ParkingPOD p{};
        p.id = i + 1;
        safeCopy(p.name, sizeof(p.name), parkingNames[i]);
        safeCopy(p.address, sizeof(p.address), parkingAddresses[i]);
        int spots = 60 + i * 20;
        int occupied = 12 + i * 4;
        p.totalSpots = spots;
        p.availableSpots = spots - occupied;
        p.status = 1;
        parkings.push_back(p);
    }

    services.clear();
    static const char* serviceNames[] = {
        "Car_Wash", "EV_Charging", "Covered_VIP",
        "Wheel_Service", "Airport_Shuttle", "Reserved_Vehicle_Care"
    };
    static const char* serviceDescriptions[] = {
        "Exterior_and_interior_wash",
        "Fast_Electric_Vehicle_Charging",
        "Covered_reserved_parking",
        "Tire_and_wheel_check",
        "Short_shuttle_to_terminal",
        "Indoor_vehicle_cleaning"
    };
    static const float prices[] = { 12.0f, 18.0f, 25.0f, 16.0f, 20.0f, 30.0f };
    for (int i = 0; i < 6; ++i) {
        ServicePOD s{};
        s.id = i + 1;
        safeCopy(s.name, sizeof(s.name), serviceNames[i]);
        safeCopy(s.description, sizeof(s.description), serviceDescriptions[i]);
        s.price = prices[i];
        s.status = 1;
        services.push_back(s);
    }

    reservations.clear();
    for (int i = 0; i < 18; ++i) {
        ReservationPOD r{};
        r.id = i + 1;
        r.citizenId = 7 + (i % 8);
        r.parkingId = 1 + (i % 12);
        const char* date = i % 3 == 0 ? "2026-12-01" : (i % 3 == 1 ? "2026-12-02" : "2026-12-03");
        const char* time = i % 3 == 0 ? "09:00" : (i % 3 == 1 ? "14:30" : "18:00");
        safeCopy(r.date, sizeof(r.date), date);
        safeCopy(r.time, sizeof(r.time), time);
        r.spotNumber = 10 + i;
        int status = i < 6 ? 0 : (i < 13 ? 1 : (i < 16 ? 3 : 2));
        r.status = status;
        reservations.push_back(r);
    }

    reviews.clear();
    for (int i = 0; i < 10; ++i) {
        ReviewPOD r{};
        r.id = i + 1;
        r.citizenId = 7 + (i % 8);
        r.parkingId = 1 + (i % 12);
        r.rating = 3 + (i % 3);
        const char* comment = i % 2 == 0 ? "Clean_and_secure_parking" : "Easy_access_and_helpful_staff";
        safeCopy(r.comment, sizeof(r.comment), comment);
        reviews.push_back(r);
    }

    complaints.clear();
    for (int i = 0; i < 8; ++i) {
        ComplaintPOD c{};
        c.id = i + 1;
        c.citizenId = 7 + (i % 8);
        const char* subject = i % 2 == 0 ? "Spot_availability" : "Payment_issue";
        const char* desc = i % 3 == 0 ? "Reserved_spot_was_occupied" :
                           (i % 3 == 1 ? "Incorrect_tariff_displayed" : "Parking_signage_needs_update");
        safeCopy(c.subject, sizeof(c.subject), subject);
        safeCopy(c.description, sizeof(c.description), desc);
        c.status = (i == 3 || i == 7) ? 2 : 0;
        complaints.push_back(c);
    }

    return saveAll();
}

void StorageRepository::cleanup() {
    // Intentionally lightweight: persistence is explicit through save().
}

} // namespace parky