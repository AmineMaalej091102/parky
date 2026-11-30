// test_suite.cpp - Direct C++17 tests for the Parky object-oriented backend
// (StorageRepository, AdminService, AgentService, CitizenService).
#define _POSIX_C_SOURCE 200809L

#include "storage.hpp"
#include "admin_service.hpp"
#include "agent_service.hpp"
#include "citizen_service.hpp"
#include "models.hpp"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cerrno>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#define TEST_DIR "tests/tmp_data"
#define RECORDS 501

namespace {

struct TestHeader {
    char magic[4];
    uint32_t version;
    uint32_t count;
};

int failures = 0;
int checks = 0;

void check(bool condition, const char *name)
{
    ++checks;
    if (condition) {
        std::printf("[PASS] %s\n", name);
    } else {
        std::printf("[FAIL] %s\n", name);
        ++failures;
    }
}

bool approxEqual(double a, double b)
{
    const double epsilon = 1e-9;
    return a - b < epsilon && b - a < epsilon;
}

bool contains(const std::string &haystack, const char *needle)
{
    return haystack.find(needle) != std::string::npos;
}

void remove_runtime_files()
{
    static const char *files[] = {
        "data/users.dat", "data/parkings.dat", "data/reservations.dat",
        "data/services.dat", "data/reviews.dat", "data/complaints.dat",
        "data/users.txt", "data/parkings.txt", "data/reservations.txt",
        "data/services.txt", "data/reviews.txt", "data/complaints.txt"
    };
    for (const char *path : files) {
        (void)unlink(path);
    }
    (void)rmdir("data/avatars");
    (void)rmdir("data");
}

void resetDataDir()
{
    remove_runtime_files();
    (void)mkdir("data", S_IRWXU);
}

bool write_fixture(const char *path, const void *records,
                   size_t recordSize, uint32_t count)
{
    FILE *file = std::fopen(path, "wb");
    if (file == nullptr) {
        return false;
    }
    TestHeader header;
    std::memcpy(header.magic, "PKY2", 4);
    header.version = 2;
    header.count = count;
    bool ok = std::fwrite(&header, sizeof(header), 1, file) == 1 &&
              std::fwrite(records, recordSize, count, file) == count;
    if (std::fclose(file) != 0) {
        ok = false;
    }
    return ok;
}

// Overwrite the leading magic bytes of a .dat file to make its header invalid.
bool corrupt_magic(const char *path)
{
    FILE *file = std::fopen(path, "r+b");
    if (file == nullptr) {
        return false;
    }
    bool ok = std::fseek(file, 0, SEEK_SET) == 0 &&
              std::fwrite("JUNK", 1, 4, file) == 4;
    ok &= std::fclose(file) == 0;
    return ok;
}

// Write data/users.dat with a controlled header variant (version/count) and an
// optional number of trailing records.
bool write_users_variant(uint32_t version, uint32_t count, uint32_t records)
{
    FILE *file = std::fopen("data/users.dat", "wb");
    if (file == nullptr) {
        return false;
    }
    TestHeader header;
    std::memcpy(header.magic, "PKY2", 4);
    header.version = version;
    header.count = count;
    parky::UserPOD user{};
    bool ok = std::fwrite(&header, sizeof(header), 1, file) == 1;
    if (records > 0) {
        ok &= std::fwrite(&user, sizeof(user), records, file) == records;
    }
    ok &= std::fclose(file) == 0;
    return ok;
}

// Write a legacy .txt fixture with count numbered lines in one of six formats
// (0=users, 1=parkings, 2=reservations, 3=services, 4=reviews, 5=complaints).
bool write_legacy_lines(const char *path, int count, int kind)
{
    FILE *file = std::fopen(path, "w");
    if (file == nullptr) {
        return false;
    }
    bool ok = true;
    for (int i = 0; i < count && ok; ++i) {
        char line[512];
        int len = 0;
        switch (kind) {
        case 0:
            len = std::snprintf(line, sizeof(line),
                                "%d user_%04d pass_%04d user%04d@example.test %d %d\n",
                                i + 1, i, i, i, 3, 0);
            break;
        case 1:
            len = std::snprintf(line, sizeof(line),
                                "%d Parking_%04d Street_%04d 20 10 1\n", i + 1, i, i);
            break;
        case 2:
            len = std::snprintf(line, sizeof(line),
                                "%d %d %d 2026-01-%02d 10:00 %d 0\n",
                                i + 1, 7 + i % 8, 1 + i % 12, i % 28 + 1, 10 + i);
            break;
        case 3:
            len = std::snprintf(line, sizeof(line),
                                "%d Svc_%04d Desc_%04d 5.0 1\n", i + 1, i, i);
            break;
        case 4:
            len = std::snprintf(line, sizeof(line),
                                "%d %d %d %d Comment_%04d\n",
                                i + 1, 7 + i % 8, 1 + i % 12, 4, i);
            break;
        default:
            len = std::snprintf(line, sizeof(line),
                                "%d %d Subject_%04d Desc_%04d 0\n",
                                i + 1, 7 + i % 8, i, i);
            break;
        }
        ok = len > 0 &&
             std::fwrite(line, 1, static_cast<size_t>(len), file) ==
                 static_cast<size_t>(len);
    }
    ok &= std::fclose(file) == 0;
    return ok;
}

// Append an unparsable line to a legacy .txt file.
bool append_garbage_line(const char *path)
{
    FILE *file = std::fopen(path, "a");
    if (file == nullptr) {
        return false;
    }
    bool ok = std::fputs("total garbage line\n", file) >= 0;
    ok &= std::fclose(file) == 0;
    return ok;
}

// ---------------------------------------------------------------------------
// Existing behaviour tests (binary storage growth and role-based services).
// ---------------------------------------------------------------------------

int test_heap_growth_and_binary_round_trip()
{
    resetDataDir();
    parky::StorageRepository repo;
    TestHeader header;
    bool ok = true;

    std::vector<parky::ParkingPOD> parkings(RECORDS);
    std::vector<parky::ReservationPOD> reservations(RECORDS);
    for (int i = 0; i < RECORDS; ++i) {
        parky::ParkingPOD &p = parkings[i];
        p.id = i + 1;
        std::snprintf(p.name, sizeof(p.name), "Parking_%04d", i);
        std::snprintf(p.address, sizeof(p.address), "Address_%04d", i);
        p.totalSpots = 100 + i;
        p.availableSpots = 50 + i;
        p.status = i % 3;

        parky::ReservationPOD &r = reservations[i];
        r.id = i + 1;
        r.citizenId = 1000 + i;
        r.parkingId = i + 1;
        std::snprintf(r.date, sizeof(r.date), "2026-12-%02d", i % 28 + 1);
        std::snprintf(r.time, sizeof(r.time), "%02d:30", i % 24);
        r.spotNumber = i + 10;
        r.status = i % 3;
    }

    ok = write_fixture("data/parkings.dat", parkings.data(),
                       sizeof(parky::ParkingPOD), RECORDS) &&
         write_fixture("data/reservations.dat", reservations.data(),
                       sizeof(parky::ReservationPOD), RECORDS);
    check(ok, "write 501-record binary fixtures");
    if (!ok) {
        return 0;
    }

    check(repo.load() != 0, "load binary fixtures");
    check(repo.getParkingsPOD().size() == RECORDS &&
          repo.getReservationsPOD().size() == RECORDS,
          "heap collections grow beyond legacy capacities");
    check(repo.getParkingsPOD()[RECORDS - 1].id == RECORDS &&
          repo.getReservationsPOD()[RECORDS - 1].citizenId == 1000 + RECORDS - 1,
          "large record collections remain intact");

    FILE *file = std::fopen("data/parkings.dat", "rb");
    ok = file != nullptr && std::fread(&header, sizeof(header), 1, file) == 1;
    if (file != nullptr) {
        std::fclose(file);
    }
    check(ok && std::memcmp(header.magic, "PKY2", 4) == 0 &&
          header.version == 2 && header.count == RECORDS,
          "binary header contains PKY2, version 2, and record count");

    check(repo.save() != 0, "save large binary collections");

    // A fresh repository must reload the persisted collections unchanged.
    parky::StorageRepository reloaded;
    check(reloaded.load() != 0 &&
          reloaded.getParkingsPOD().size() == RECORDS &&
          reloaded.getReservationsPOD().size() == RECORDS &&
          reloaded.getParkingsPOD()[RECORDS - 1].totalSpots == 100 + RECORDS - 1 &&
          reloaded.getReservationsPOD()[RECORDS - 1].spotNumber == RECORDS - 1 + 10,
          "binary round trip preserves 501 parking and reservation records");

    // init() must take the fast path when valid binary data with at least two
    // parkings already exists (no seeding, no demo generation).
    parky::StorageRepository viaInit;
    check(viaInit.init() == 0 && viaInit.getParkingsPOD().size() == RECORDS,
          "init loads existing binary data instead of regenerating demo data");
    return 1;
}

int test_roles_and_business_logic()
{
    parky::StorageRepository repo;
    check(repo.init() == 0, "initialize isolated demo dataset");
    if (repo.getParkingsPOD().empty() || repo.getUsersPOD().empty()) {
        return 0;
    }

    parky::AdminService admin(repo);
    parky::AgentService agent(repo);
    parky::CitizenService citizen(repo);

    parky::User user;
    user.id = 9001;
    user.name = "test_admin_user";
    user.password = std::string("Init") + "ial1";
    user.email = "initial@example.test";
    user.role = parky::UserRole::Agent;
    check(admin.addUser(user), "admin creates a user");

    user.name = "updated_test_user";
    bool updatedOk = admin.updateUser(user);
    auto updated = admin.getUser(user.id);
    check(updatedOk && updated &&
          updated->getName() == "updated_test_user",
          "admin updates and retrieves a user");
    check(admin.deleteUser(user.id) && !admin.getUser(user.id),
          "admin deletes a user");

    parky::Parking newParking;
    newParking.id = 9001;
    newParking.name = "CRUD_Parking";
    newParking.address = "Test_Street";
    newParking.totalSpots = 20;
    newParking.availableSpots = 12;
    newParking.status = 1;
    check(admin.addParking(newParking), "admin creates a parking");

    newParking.availableSpots = 8;
    check(admin.updateParking(newParking) &&
          repo.getParkingsPOD().back().availableSpots == 8,
          "admin updates a parking");
    check(admin.deleteParking(newParking.id), "admin deletes a parking");
    check(admin.parkingOccupancyRate(1) >= 0.0 &&
          admin.parkingOccupancyRate(1) <= 100.0,
          "admin occupancy rate stays within 0 to 100 percent");

    check(agent.occupySpot(1) &&
          repo.getParkingsPOD()[0].availableSpots == 0,
          "agent marks a parking occupied");
    check(agent.approveReservation(repo.getReservationsPOD()[0].id) &&
          repo.getReservationsPOD()[0].status ==
              static_cast<int>(parky::ReservationStatus::Approved),
          "agent approves a reservation");

    parky::User citizenUser;
    citizenUser.id = 9002;
    citizenUser.name = "test_citizen";
    citizenUser.email = "citizen@example.test";
    citizenUser.password = std::string("weak") + "pass";
    check(!citizen.registerUser(citizenUser),
          "citizen registration rejects a weak password");

    citizenUser.password = std::string("Strong") + "Pass1";
    check(citizen.registerUser(citizenUser) &&
          citizen.login(citizenUser.email, citizenUser.password) ==
              citizenUser.id,
          "citizen registration accepts a strong password");
    check(citizen.computeBilling(1, 1, 3) == 18.0,
          "citizen booking tariff totals 18.00 TND");

    int parkingId = repo.getParkingsPOD()[0].id;
    int serviceId = repo.getServicesPOD()[0].id;
    check(citizen.bookService(citizenUser.id, parkingId, serviceId) &&
          repo.getReservationsPOD().back().citizenId == citizenUser.id,
          "citizen books a service");
    return 1;
}

// ---------------------------------------------------------------------------
// Model class coverage: getters, setters, POD conversion, safeCopy guards.
// ---------------------------------------------------------------------------

int test_model_classes()
{
    using parky::NAME_LENGTH;
    using parky::TEXT_LENGTH;

    parky::User user(1, "alice", "Secret1a", "alice@example.test",
                     parky::UserRole::Citizen, 5, "img.png");
    check(user.getId() == 1 && user.getName() == "alice" &&
          user.getPassword() == "Secret1a" &&
          user.getEmail() == "alice@example.test" &&
          user.getRole() == parky::UserRole::Citizen &&
          user.getAssignedParkingId() == 5 &&
          user.getAvatarPath() == "img.png",
          "user getters return constructor values");
    user.setId(2);
    user.setName("bob");
    user.setPassword("Secret2b");
    user.setEmail("bob@example.test");
    user.setRole(parky::UserRole::Admin);
    user.setAssignedParkingId(7);
    user.setAvatarPath("b.png");
    check(user.getId() == 2 && user.getName() == "bob" &&
          user.getPassword() == "Secret2b" &&
          user.getEmail() == "bob@example.test" &&
          user.getRole() == parky::UserRole::Admin &&
          user.getAssignedParkingId() == 7 &&
          user.getAvatarPath() == "b.png",
          "user setters update every field");

    parky::User passwordProbe;
    passwordProbe.setPassword("Ab1");
    check(!passwordProbe.isStrongPassword(), "password shorter than 8 is rejected");
    passwordProbe.setPassword("alllower1");
    check(!passwordProbe.isStrongPassword(), "password without uppercase is rejected");
    passwordProbe.setPassword("ALLUPPER1");
    check(!passwordProbe.isStrongPassword(), "password without lowercase is rejected");
    passwordProbe.setPassword("NoDigitsAb");
    check(!passwordProbe.isStrongPassword(), "password without digit is rejected");
    passwordProbe.setPassword("Abcdefg1");
    check(passwordProbe.isStrongPassword(), "mixed-case password with digit is accepted");

    parky::UserPOD pod = user.toPOD();
    check(pod.id == 2 && std::strcmp(pod.name, "bob") == 0 &&
          std::strcmp(pod.password, "Secret2b") == 0 &&
          pod.role == static_cast<int>(parky::UserRole::Admin) &&
          pod.assignedParkingId == 7,
          "user toPOD copies scalar and string fields");
    parky::User fromPod = parky::User::fromPOD(pod);
    check(fromPod.getName() == "bob" && fromPod.getRole() == parky::UserRole::Admin &&
          fromPod.getAvatarPath() == "b.png",
          "user fromPOD round trip preserves data");

    // safeCopy must truncate oversized strings and keep the buffer NUL-terminated.
    parky::User longUser;
    longUser.setName(std::string(100, 'n'));
    longUser.setPassword("x");
    longUser.setEmail(std::string(100, 'e'));
    parky::UserPOD longPod = longUser.toPOD();
    check(std::char_traits<char>::length(longPod.name) == NAME_LENGTH - 1 &&
          longPod.name[NAME_LENGTH - 1] == '\0',
          "safeCopy truncates an oversized user name");
    check(std::char_traits<char>::length(longPod.email) == NAME_LENGTH - 1,
          "safeCopy truncates an oversized user email");

    char guardBuffer[8] = {};
    parky::safeCopy(nullptr, sizeof(guardBuffer), std::string("data"));
    parky::safeCopy(guardBuffer, 0, std::string("data"));
    check(guardBuffer[0] == '\0', "safeCopy ignores a null buffer or zero size");
    parky::safeCopy(guardBuffer, sizeof(guardBuffer), "abcdef");
    check(std::strcmp(guardBuffer, "abcdef") == 0, "safeCopy copies a fitting string");
    parky::safeCopy(guardBuffer, sizeof(guardBuffer), "abcdefghij");
    check(std::strcmp(guardBuffer, "abcdefg") == 0,
          "safeCopy truncates to the buffer size minus one");

    parky::Parking parking(1, "Central", "Downtown", 50, 30, 1);
    check(parking.getId() == 1 && parking.getName() == "Central" &&
          parking.getAddress() == "Downtown" &&
          parking.getTotalSpots() == 50 && parking.getAvailableSpots() == 30 &&
          parking.getStatus() == 1,
          "parking getters return constructor values");
    parking.setId(2);
    parking.setName("North");
    parking.setAddress("Uptown");
    parking.setTotalSpots(50);
    parking.setAvailableSpots(30);
    parking.setStatus(0);
    check(parking.occupiedSpots() == 20, "occupiedSpots totals minus available");
    check(parking.occupancyRate() == 40.0f, "occupancyRate computes 40 percent");
    parking.setTotalSpots(0);
    check(parking.occupancyRate() == 0.0f, "occupancyRate is 0 with no total spots");
    parky::ParkingPOD parkingPod = parking.toPOD();
    check(parkingPod.id == 2 && std::strcmp(parkingPod.name, "North") == 0 &&
          parkingPod.status == 0,
          "parking toPOD copies fields");
    parky::Parking fromParkingPod = parky::Parking::fromPOD(parkingPod);
    check(fromParkingPod.getAddress() == "Uptown" && fromParkingPod.getTotalSpots() == 0,
          "parking fromPOD round trip preserves data");

    // Oversized addresses truncate at TEXT_LENGTH - 1 characters.
    parky::Parking longParking;
    longParking.setAddress(std::string(200, 'a'));
    parky::ParkingPOD longParkingPod = longParking.toPOD();
    check(std::char_traits<char>::length(longParkingPod.address) == TEXT_LENGTH - 1 &&
          longParkingPod.address[TEXT_LENGTH - 1] == '\0',
          "safeCopy truncates an oversized parking address");

    parky::Reservation reservation(1, 10, 20, "2026-01-02", "08:30", 7, 0);
    check(reservation.getId() == 1 && reservation.getCitizenId() == 10 &&
          reservation.getParkingId() == 20 && reservation.getDate() == "2026-01-02" &&
          reservation.getTime() == "08:30" && reservation.getSpotNumber() == 7,
          "reservation getters return constructor values");
    reservation.setId(2);
    reservation.setCitizenId(11);
    reservation.setParkingId(21);
    reservation.setDate("2026-02-03");
    reservation.setTime("09:45");
    reservation.setSpotNumber(8);
    reservation.setStatus(1);
    check(reservation.calculateTotal(2.0f, 3) == 6.0f,
          "calculateTotal multiplies hourly rate by hours");
    parky::ReservationPOD reservationPod = reservation.toPOD();
    check(reservationPod.citizenId == 11 && reservationPod.status == 1 &&
          std::strcmp(reservationPod.date, "2026-02-03") == 0,
          "reservation toPOD copies fields");
    parky::Reservation fromReservationPod = parky::Reservation::fromPOD(reservationPod);
    check(fromReservationPod.getTime() == "09:45" && fromReservationPod.getSpotNumber() == 8,
          "reservation fromPOD round trip preserves data");

    parky::ParkingService service(1, "Wash", "Exterior wash", 12.5f, 1);
    check(service.getId() == 1 && service.getName() == "Wash" &&
          service.getDescription() == "Exterior wash" &&
          service.getPrice() == 12.5f && service.getStatus() == 1,
          "service getters return constructor values");
    service.setId(2);
    service.setName("Charge");
    service.setDescription("EV charging");
    service.setPrice(18.0f);
    service.setStatus(0);
    parky::ServicePOD servicePod = service.toPOD();
    check(servicePod.id == 2 && std::strcmp(servicePod.name, "Charge") == 0 &&
          servicePod.price == 18.0f && servicePod.status == 0,
          "service toPOD copies fields");
    parky::ParkingService fromServicePod = parky::ParkingService::fromPOD(servicePod);
    check(fromServicePod.getDescription() == "EV charging",
          "service fromPOD round trip preserves data");
    parky::ParkingService longService;
    longService.setDescription(std::string(200, 'd'));
    parky::ServicePOD longServicePod = longService.toPOD();
    check(std::char_traits<char>::length(longServicePod.description) == TEXT_LENGTH - 1,
          "safeCopy truncates an oversized service description");

    parky::Review review(1, 10, 20, 5, "Great spot");
    check(review.getId() == 1 && review.getCitizenId() == 10 &&
          review.getParkingId() == 20 && review.getRating() == 5 &&
          review.getComment() == "Great spot",
          "review getters return constructor values");
    review.setId(2);
    review.setCitizenId(11);
    review.setParkingId(21);
    review.setRating(3);
    review.setComment("Average");
    parky::ReviewPOD reviewPod = review.toPOD();
    check(reviewPod.rating == 3 && std::strcmp(reviewPod.comment, "Average") == 0,
          "review toPOD copies fields");
    parky::Review fromReviewPod = parky::Review::fromPOD(reviewPod);
    check(fromReviewPod.getComment() == "Average",
          "review fromPOD round trip preserves data");
    parky::Review longReview;
    longReview.setComment(std::string(200, 'c'));
    check(std::char_traits<char>::length(longReview.toPOD().comment) == TEXT_LENGTH - 1,
          "safeCopy truncates an oversized review comment");

    parky::Complaint complaint(1, 10, "Billing", "Double charge", 0);
    check(complaint.getId() == 1 && complaint.getCitizenId() == 10 &&
          complaint.getSubject() == "Billing" &&
          complaint.getDescription() == "Double charge" && complaint.getStatus() == 0,
          "complaint getters return constructor values");
    complaint.setId(2);
    complaint.setCitizenId(11);
    complaint.setSubject("Access");
    complaint.setDescription("Gate stuck");
    complaint.setStatus(2);
    parky::ComplaintPOD complaintPod = complaint.toPOD();
    check(complaintPod.status == 2 && std::strcmp(complaintPod.subject, "Access") == 0,
          "complaint toPOD copies fields");
    parky::Complaint fromComplaintPod = parky::Complaint::fromPOD(complaintPod);
    check(fromComplaintPod.getDescription() == "Gate stuck",
          "complaint fromPOD round trip preserves data");
    parky::Complaint longComplaint;
    longComplaint.setSubject(std::string(100, 's'));
    longComplaint.setDescription(std::string(200, 'x'));
    parky::ComplaintPOD longComplaintPod = longComplaint.toPOD();
    check(std::char_traits<char>::length(longComplaintPod.subject) == NAME_LENGTH - 1 &&
          std::char_traits<char>::length(longComplaintPod.description) == TEXT_LENGTH - 1,
          "safeCopy truncates oversized complaint fields");
    return 1;
}

// ---------------------------------------------------------------------------
// Storage repository: load/save edge cases and data directory validation.
// ---------------------------------------------------------------------------

int test_storage_repository_paths()
{
    // Missing .dat files are treated as empty collections, not errors.
    resetDataDir();
    parky::StorageRepository empty;
    check(empty.load() != 0 && empty.getUsersPOD().empty(),
          "load treats missing .dat files as empty collections");

    // A corrupt header must be rejected.
    resetDataDir();
    parky::StorageRepository seeded;
    check(seeded.init() == 0, "init seeds demo data when storage is empty");
    FILE *file = std::fopen("data/users.dat", "wb");
    bool wrote = false;
    if (file != nullptr) {
        wrote = std::fwrite("JUNKJUNKJUNK", 1, 12, file) == 12;
        wrote &= std::fclose(file) == 0;
    }
    parky::StorageRepository corrupt;
    check(wrote && corrupt.load() == 0, "corrupt users.dat header is rejected");

    // A truncated record payload must be rejected.
    resetDataDir();
    bool truncatedWritten = false;
    file = std::fopen("data/users.dat", "wb");
    if (file != nullptr) {
        TestHeader header;
        std::memcpy(header.magic, "PKY2", 4);
        header.version = 2;
        header.count = 2; // Header announces two records...
        parky::UserPOD user{};
        truncatedWritten = std::fwrite(&header, sizeof(header), 1, file) == 1 &&
                          std::fwrite(&user, sizeof(user), 1, file) == 1; // ...one saved
        truncatedWritten &= std::fclose(file) == 0;
    }
    parky::StorageRepository truncatedRepo;
    check(truncatedWritten && truncatedRepo.load() == 0,
          "truncated record payload is rejected");

    // Trailing bytes after the last record must be rejected.
    resetDataDir();
    bool trailingWritten = false;
    file = std::fopen("data/users.dat", "wb");
    if (file != nullptr) {
        TestHeader header;
        std::memcpy(header.magic, "PKY2", 4);
        header.version = 2;
        header.count = 1;
        parky::UserPOD user{};
        trailingWritten = std::fwrite(&header, sizeof(header), 1, file) == 1 &&
                          std::fwrite(&user, sizeof(user), 1, file) == 1;
        if (trailingWritten) {
            std::fputc('X', file); // Unexpected byte after the record
        }
        trailingWritten &= std::fclose(file) == 0;
    }
    parky::StorageRepository trailingRepo;
    check(trailingWritten && trailingRepo.load() == 0,
          "trailing bytes after the last record are rejected");

    // seed() populates the baseline dataset and persists it.
    resetDataDir();
    parky::StorageRepository seedRepo;
    seedRepo.seed();
    check(seedRepo.getUsersPOD().size() == 3u &&
          seedRepo.getParkingsPOD().size() == 1u &&
          seedRepo.getServicesPOD().size() == 1u,
          "seed populates the baseline demo dataset");
    check(seedRepo.save() != 0, "save persists seeded records");
    parky::StorageRepository reloaded;
    check(reloaded.load() != 0 && reloaded.getUsersPOD().size() == 3u &&
          reloaded.getParkingsPOD()[0].totalSpots == 50 &&
          reloaded.getServicesPOD()[0].price == 10.0f,
          "seeded records round trip through disk");

    // The data path being a regular file must fail directory setup.
    remove_runtime_files();
    file = std::fopen("data", "wb");
    if (file != nullptr) {
        std::fclose(file);
    }
    parky::StorageRepository blockedRoot;
    check(blockedRoot.init() == -1, "init fails when the data path is a regular file");
    (void)unlink("data");

    // Same for the avatars subdirectory path.
    remove_runtime_files();
    (void)mkdir("data", S_IRWXU);
    file = std::fopen("data/avatars", "wb");
    if (file != nullptr) {
        std::fclose(file);
    }
    parky::StorageRepository blockedAvatars;
    check(blockedAvatars.init() == -1,
          "init fails when the avatars path is a regular file");
    (void)unlink("data/avatars");
    (void)rmdir("data");
    return 1;
}

// ---------------------------------------------------------------------------
// Legacy v1 .txt auto-import (v1 -> v2 upgrade path in init()).
// ---------------------------------------------------------------------------

int test_legacy_txt_import()
{
    resetDataDir();

    FILE *file = std::fopen("data/users.txt", "w");
    bool wrote = file != nullptr;
    if (file != nullptr) {
        wrote = std::fputs("1 admin admin admin@parky.local 1 0 none\n", file) >= 0 &&
                std::fputs("2 agent_x pass123 agentx@x.test 2 1 avatar_a.png\n", file) >= 0 &&
                std::fputs("3 bob secret123 bob@x.test 3 0\n", file) >= 0 &&
                std::fputs("this line is not a valid record\n", file) >= 0;
        wrote &= std::fclose(file) == 0;
    }
    check(wrote, "write legacy users.txt fixture");
    if (!wrote) {
        return 0;
    }

    file = std::fopen("data/parkings.txt", "w");
    if (file != nullptr) {
        std::fputs("1 Main_Street Downtown 40 10 1\n", file);
        std::fclose(file);
    }
    file = std::fopen("data/reservations.txt", "w");
    if (file != nullptr) {
        std::fputs("1 3 1 2026-01-01 10:00 5 0\n", file);
        std::fclose(file);
    }
    file = std::fopen("data/services.txt", "w");
    if (file != nullptr) {
        std::fputs("1 Wash Basic 9.5 1\n", file);
        std::fclose(file);
    }
    file = std::fopen("data/reviews.txt", "w");
    if (file != nullptr) {
        std::fputs("1 3 1 5 Great\n", file);
        std::fclose(file);
    }
    file = std::fopen("data/complaints.txt", "w");
    if (file != nullptr) {
        std::fputs("1 3 Issue Broken_gate 0\n", file);
        std::fclose(file);
    }

    parky::StorageRepository repo;
    check(repo.init() == 0, "init auto-imports legacy .txt data");
    check(repo.getUsersPOD().size() == 3u, "invalid legacy user lines are skipped");
    check(std::strcmp(repo.getUsersPOD()[0].avatarPath, "") == 0,
          "legacy avatar placeholder 'none' is cleared");
    check(std::strcmp(repo.getUsersPOD()[1].avatarPath, "avatar_a.png") == 0,
          "legacy avatar path is preserved");
    check(std::strcmp(repo.getUsersPOD()[2].avatarPath, "") == 0,
          "legacy user line without avatar keeps it empty");
    check(repo.getParkingsPOD().size() == 1u &&
          repo.getParkingsPOD()[0].totalSpots == 40,
          "legacy parking record is imported");
    check(repo.getReservationsPOD().size() == 1u &&
          repo.getReservationsPOD()[0].spotNumber == 5,
          "legacy reservation record is imported");
    check(repo.getServicesPOD().size() == 1u &&
          repo.getServicesPOD()[0].price == 9.5f,
          "legacy service record is imported");
    check(repo.getReviewsPOD().size() == 1u &&
          repo.getReviewsPOD()[0].rating == 5,
          "legacy review record is imported");
    check(repo.getComplaintsPOD().size() == 1u &&
          repo.getComplaintsPOD()[0].status == 0,
          "legacy complaint record is imported");

    // The import must persist PKY2 binary files for the next run.
    parky::StorageRepository reloaded;
    check(reloaded.load() != 0 && reloaded.getUsersPOD().size() == 3u &&
          reloaded.getParkingsPOD().size() == 1u,
          "legacy import persists binary .dat files");
    return 1;
}

// ---------------------------------------------------------------------------
// Branch conditions in storage: header validation, per-link load/save
// failures, init() fallbacks, legacy parser caps and malformed lines.
// ---------------------------------------------------------------------------

int test_storage_branch_conditions()
{
    static const char *datFiles[6] = {
        "data/users.dat", "data/parkings.dat", "data/reservations.dat",
        "data/services.dat", "data/reviews.dat", "data/complaints.dat"
    };
    char label[160];

    // Each link of the load() &&-chain must propagate its own failure:
    // corrupt the k-th .dat file while every earlier file stays valid.
    for (int k = 0; k < 6; ++k) {
        resetDataDir();
        parky::StorageRepository writer;
        writer.seed();
        bool ready = writer.save() != 0 && corrupt_magic(datFiles[k]);
        parky::StorageRepository broken;
        std::snprintf(label, sizeof(label),
                      "load stops at the first corrupt .dat file (link %d)", k);
        check(ready && broken.load() == 0, label);
    }

    // Each link of the saveAll() &&-chain must propagate its own failure:
    // strip write permission from the k-th .dat file.
    for (int k = 0; k < 6; ++k) {
        resetDataDir();
        parky::StorageRepository writer;
        writer.seed();
        writer.save();
        (void)chmod(datFiles[k], 0444);
        parky::StorageRepository reloader;
        reloader.load();
        std::snprintf(label, sizeof(label),
                      "save fails when .dat file %d is unwritable", k);
        check(reloader.save() == 0, label);
        (void)chmod(datFiles[k], 0644);
    }

    // Wrong format version must be rejected.
    resetDataDir();
    parky::StorageRepository wrongVersion;
    check(write_users_variant(3, 1, 1) && wrongVersion.load() == 0,
          "wrong format version is rejected");

    // An overflowing record count must be rejected.
    resetDataDir();
    parky::StorageRepository oversized;
    check(write_users_variant(2, 0xFFFFFFFFu, 0) && oversized.load() == 0,
          "oversized record count is rejected");

    // A truncated header must be rejected.
    resetDataDir();
    FILE *file = std::fopen("data/users.dat", "wb");
    bool wrote = false;
    if (file != nullptr) {
        wrote = std::fwrite("PKY2\002\000", 1, 6, file) == 6; // Header cut mid-count
        wrote &= std::fclose(file) == 0;
    }
    parky::StorageRepository truncatedHeader;
    check(wrote && truncatedHeader.load() == 0, "truncated header is rejected");

    // Zero-record files persist and reload as empty collections.
    resetDataDir();
    parky::StorageRepository emptyRepo;
    check(emptyRepo.load() != 0 && emptyRepo.save() != 0,
          "save persists empty collections as zero-record files");
    parky::StorageRepository emptyReload;
    check(emptyReload.load() != 0 && emptyReload.getUsersPOD().empty() &&
          emptyReload.getParkingsPOD().empty(),
          "zero-record .dat files reload as empty collections");

    // Legacy import with no users.txt: loadLegacy stops at the first file.
    resetDataDir();
    file = std::fopen("data/parkings.txt", "w");
    wrote = false;
    if (file != nullptr) {
        wrote = std::fputs("1 Main_Street Downtown 40 10 1\n", file) >= 0;
        wrote &= std::fclose(file) == 0;
    }
    parky::StorageRepository legacyPartial;
    check(wrote && legacyPartial.init() == 0 &&
          legacyPartial.getUsersPOD().size() == 14u,
          "init regenerates demo data when users.txt is missing");

    // Legacy files that parse to zero records are ignored.
    resetDataDir();
    file = std::fopen("data/users.txt", "w");
    wrote = false;
    if (file != nullptr) {
        wrote = std::fputs("garbage line\n", file) >= 0;
        wrote &= std::fclose(file) == 0;
    }
    parky::StorageRepository legacyEmpty;
    check(wrote && legacyEmpty.init() == 0 &&
          legacyEmpty.getUsersPOD().size() == 14u,
          "init ignores legacy files without parsable records");

    // A read-only data directory defeats both the legacy import persist and
    // the demo data persist, so init() must fail cleanly.
    resetDataDir();
    file = std::fopen("data/users.txt", "w");
    wrote = false;
    if (file != nullptr) {
        wrote = std::fputs("1 admin admin admin@parky.local 1 0 none\n", file) >= 0;
        wrote &= std::fclose(file) == 0;
    }
    (void)chmod("data", 0555);
    parky::StorageRepository readonlyRepo;
    check(wrote && readonlyRepo.init() == -1,
          "init fails when legacy import cannot persist");
    (void)chmod("data", 0700);

    // Valid binary users but fewer than two parkings regenerates demo data.
    resetDataDir();
    parky::UserPOD singleUser{};
    singleUser.id = 1;
    wrote = write_fixture("data/users.dat", &singleUser, sizeof(singleUser), 1) &&
            write_fixture("data/parkings.dat", nullptr, sizeof(parky::ParkingPOD), 0);
    parky::StorageRepository fewParkings;
    check(wrote && fewParkings.init() == 0 &&
          fewParkings.getParkingsPOD().size() == 12u,
          "init regenerates demo data with fewer than two parkings");

    // A .dat path that is a directory is not a regular file, so the legacy
    // import still runs (users.txt is readable) but its saveAll() persist
    // fails on the directory path, and the demo fallback fails the same way.
    resetDataDir();
    file = std::fopen("data/users.txt", "w");
    wrote = false;
    if (file != nullptr) {
        wrote = std::fputs("1 admin admin admin@parky.local 1 0 none\n", file) >= 0;
        wrote &= std::fclose(file) == 0;
    }
    (void)mkdir("data/users.dat", S_IRWXU);
    parky::StorageRepository dirRepo;
    check(wrote && dirRepo.init() == -1,
          "init fails when a .dat path is a directory");
    (void)rmdir("data/users.dat");

    // load() must fail when the data path itself is not a directory.
    remove_runtime_files();
    file = std::fopen("data", "wb");
    if (file != nullptr) {
        std::fclose(file);
    }
    parky::StorageRepository blockedLoad;
    check(blockedLoad.load() == 0,
          "load fails when the data path is a regular file");
    (void)unlink("data");

    // Legacy parsers stop at the 1000-record cap.
    resetDataDir();
    wrote = write_legacy_lines("data/users.txt", 1001, 0) &&
            write_legacy_lines("data/parkings.txt", 1001, 1) &&
            write_legacy_lines("data/reservations.txt", 1001, 2) &&
            write_legacy_lines("data/services.txt", 1001, 3) &&
            write_legacy_lines("data/reviews.txt", 1001, 4) &&
            write_legacy_lines("data/complaints.txt", 1001, 5);
    parky::StorageRepository cappedRepo;
    check(wrote && cappedRepo.init() == 0 &&
          cappedRepo.getUsersPOD().size() == 1000u &&
          cappedRepo.getParkingsPOD().size() == 1000u &&
          cappedRepo.getReservationsPOD().size() == 1000u &&
          cappedRepo.getServicesPOD().size() == 1000u &&
          cappedRepo.getReviewsPOD().size() == 1000u &&
          cappedRepo.getComplaintsPOD().size() == 1000u,
          "legacy parsers stop at the 1000-record cap");

    // A malformed line stops each fscanf-based legacy parser mid-file.
    resetDataDir();
    wrote = write_legacy_lines("data/users.txt", 2, 0) &&
            append_garbage_line("data/users.txt") &&
            write_legacy_lines("data/parkings.txt", 2, 1) &&
            append_garbage_line("data/parkings.txt") &&
            write_legacy_lines("data/reservations.txt", 2, 2) &&
            append_garbage_line("data/reservations.txt") &&
            write_legacy_lines("data/services.txt", 2, 3) &&
            append_garbage_line("data/services.txt") &&
            write_legacy_lines("data/reviews.txt", 2, 4) &&
            append_garbage_line("data/reviews.txt") &&
            write_legacy_lines("data/complaints.txt", 2, 5) &&
            append_garbage_line("data/complaints.txt");
    parky::StorageRepository malformedRepo;
    check(wrote && malformedRepo.init() == 0 &&
          malformedRepo.getUsersPOD().size() == 2u &&
          malformedRepo.getParkingsPOD().size() == 2u &&
          malformedRepo.getReservationsPOD().size() == 2u &&
          malformedRepo.getServicesPOD().size() == 2u &&
          malformedRepo.getReviewsPOD().size() == 2u &&
          malformedRepo.getComplaintsPOD().size() == 2u,
          "malformed legacy lines stop the parsers mid-file");
    return 1;
}

// ---------------------------------------------------------------------------
// AdminService: full CRUD, agent assignment, complaints, analytics, CSV.
// ---------------------------------------------------------------------------

int test_admin_service_full()
{
    resetDataDir();
    parky::StorageRepository repo;
    check(repo.init() == 0, "admin tests initialize demo dataset");
    parky::AdminService admin(repo);

    // User CRUD including automatic identifier assignment.
    parky::User user;
    user.name = "new_user";
    user.password = std::string("NewPass") + "1";
    user.email = "new@example.test";
    user.role = parky::UserRole::Citizen;
    check(admin.addUser(user), "admin adds a user without explicit id");
    check(admin.getUser(15).has_value(), "auto-assigned user id is 15");
    parky::User unknown;
    unknown.id = 9999;
    check(!admin.updateUser(unknown), "updateUser rejects unknown ids");
    check(!admin.deleteUser(9999), "deleteUser rejects unknown ids");
    check(admin.getAllUsers().size() == 15u, "getAllUsers lists every user");

    // Parking CRUD including automatic identifier assignment.
    parky::Parking parking;
    parking.name = "New_Parking";
    parking.address = "New_Street";
    parking.totalSpots = 30;
    parking.availableSpots = 30;
    parking.status = 1;
    check(admin.addParking(parking), "admin adds a parking without explicit id");
    check(repo.getParkingsPOD().back().id == 13, "auto-assigned parking id is 13");
    check(!admin.updateParking(parky::Parking()), "updateParking rejects unknown ids");
    check(!admin.deleteParking(9999), "deleteParking rejects unknown ids");

    // Agent management with role enforcement.
    parky::User agentUser;
    agentUser.name = "agent_z";
    agentUser.password = std::string("AgentPass") + "1";
    agentUser.email = "agentz@example.test";
    check(admin.addAgent(agentUser), "addAgent forces the agent role");
    check(admin.getUser(16) && admin.getUser(16)->getRole() == parky::UserRole::Agent,
          "added agent carries the agent role");
    check(admin.assignAgent(16, 2), "assignAgent links an agent to a parking");
    check(admin.getUser(16)->getAssignedParkingId() == 2,
          "agent assignment persists");
    check(!admin.assignAgent(16, 9999), "assignAgent rejects unknown parkings");
    check(!admin.assignAgent(15, 2), "assignAgent rejects non-agent users");
    check(!admin.assignAgent(9999, 2), "assignAgent rejects unknown users");
    parky::User agentUpdate = *admin.getUser(16);
    agentUpdate.setName("agent_z2");
    check(admin.updateAgent(agentUpdate) &&
          admin.getUser(16)->getName() == "agent_z2",
          "updateAgent modifies an existing agent");
    parky::User notAgent = *admin.getUser(15);
    check(!admin.updateAgent(notAgent), "updateAgent rejects non-agent users");
    parky::User missing;
    missing.id = 9999;
    check(!admin.updateAgent(missing), "updateAgent rejects unknown users");
    check(admin.deleteAgent(16), "deleteAgent removes an agent");
    check(!admin.deleteAgent(15), "deleteAgent rejects non-agent users");
    check(!admin.deleteAgent(9999), "deleteAgent rejects unknown users");

    // Complaint lifecycle.
    check(admin.listComplaints(3).size() == 3u,
          "listComplaints respects the requested limit");
    check(admin.listComplaints().size() == 8u,
          "listComplaints returns every complaint by default");
    check(admin.resolveComplaint(1) && repo.getComplaintsPOD()[0].status == 2,
          "resolveComplaint marks a complaint resolved");
    check(!admin.resolveComplaint(9999), "resolveComplaint rejects unknown ids");
    check(admin.deleteComplaint(2), "deleteComplaint removes a complaint");
    check(!admin.deleteComplaint(9999), "deleteComplaint rejects unknown ids");
    check(admin.listComplaints().size() == 7u,
          "deleted complaint disappears from the listing");

    // Analytics.
    check(approxEqual(admin.parkingOccupancyRate(1), 20.0),
          "occupancy rate for parking 1 is 20 percent");
    check(admin.parkingOccupancyRate(9999) == -1.0,
          "occupancy rate is -1 for an unknown parking");
    parky::Parking zeroTotal;
    zeroTotal.id = 900;
    zeroTotal.totalSpots = 0;
    zeroTotal.availableSpots = 0;
    check(admin.addParking(zeroTotal) && admin.parkingOccupancyRate(900) == 0.0,
          "occupancy rate is 0 when total spots is 0");
    check(admin.deleteParking(900), "cleanup zero-total parking");

    int totalSpots = 0;
    int occupiedSpots = 0;
    for (const auto &p : repo.getParkingsPOD()) {
        if (p.status == 1) {
            totalSpots += p.totalSpots;
            occupiedSpots += p.totalSpots - p.availableSpots;
        }
    }
    check(approxEqual(admin.globalOccupancyRate(),
                      occupiedSpots * 100.0 / totalSpots),
          "global occupancy rate matches manual aggregation");

    const int approvedTotal = static_cast<int>(std::count_if(
        repo.getReservationsPOD().begin(), repo.getReservationsPOD().end(),
        [](const parky::ReservationPOD &r) { return r.status == 1; }));
    const int approvedParking1 = static_cast<int>(std::count_if(
        repo.getReservationsPOD().begin(), repo.getReservationsPOD().end(),
        [](const parky::ReservationPOD &r) { return r.status == 1 && r.parkingId == 1; }));
    check(approxEqual(admin.parkingRevenue(1), approvedParking1 * 2.0),
          "parking revenue counts 2 TND per approved reservation");
    check(approxEqual(admin.globalRevenue(), approvedTotal * 2.0),
          "global revenue counts only approved reservations");

    // Service reservations add the service price to the global revenue.
    parky::CitizenService citizen(repo);
    parky::AgentService agent(repo);
    check(citizen.bookService(7, 1, 1), "citizen books service 1 for revenue test");
    int serviceReservationId = repo.getReservationsPOD().back().id;
    check(agent.approveReservation(serviceReservationId),
          "agent approves the service reservation");
    check(approxEqual(admin.globalRevenue(), approvedTotal * 2.0 + 14.0),
          "global revenue includes the base rate and the booked service price");

    // An inactive service must not contribute to revenue.
    check(citizen.bookService(7, 1, 2), "citizen books service 2 for revenue test");
    int secondServiceId = repo.getReservationsPOD().back().id;
    check(agent.approveReservation(secondServiceId),
          "agent approves the second service reservation");
    for (auto &s : repo.getServicesPOD()) {
        if (s.id == 2) {
            s.status = 0; // Deactivate service 2
        }
    }
    check(approxEqual(admin.globalRevenue(), approvedTotal * 2.0 + 16.0),
          "global revenue skips inactive services");

    // CSV export writes a header, per-parking rows, and agent assignment.
    check(admin.exportCsvReport("report.csv"), "exportCsvReport writes a report");
    std::ifstream csvFile("report.csv");
    std::stringstream buffer;
    buffer << csvFile.rdbuf();
    std::string csv = buffer.str();
    csvFile.close();
    check(contains(csv, "Parking ID,Name,Address,Total Spots"),
          "CSV report starts with the expected header");
    check(contains(csv, "agent_nadia"), "CSV report lists the assigned agent");
    check(contains(csv, "Unassigned"), "CSV report marks unassigned parkings");
    check(!admin.exportCsvReport("missing_dir/report.csv"),
          "exportCsvReport fails on an unwritable path");
    (void)unlink("report.csv");
    return 1;
}

// ---------------------------------------------------------------------------
// AgentService: assignment lookup, spot control, service and reservation CRUD.
// ---------------------------------------------------------------------------

int test_agent_service_full()
{
    resetDataDir();
    parky::StorageRepository repo;
    check(repo.init() == 0, "agent tests initialize demo dataset");
    parky::AgentService agent(repo);

    // Assigned parking lookup across positive and negative paths.
    auto assigned = agent.getAssignedParking(2);
    check(assigned.has_value() && assigned->getName() == "Tunis_Centre",
          "agent sees the assigned parking");
    check(agent.getAssignedParking(3).has_value() &&
          agent.getAssignedParking(3)->getName() == "Lac_1",
          "second agent sees its own parking");
    check(!agent.getAssignedParking(999), "unknown agent has no assigned parking");
    check(!agent.getAssignedParking(7), "citizen account has no assigned parking");

    parky::UserPOD idle{};
    idle.id = 50;
    idle.role = static_cast<int>(parky::UserRole::Agent);
    parky::safeCopy(idle.name, sizeof(idle.name), "idle_agent");
    repo.getUsersPOD().push_back(idle);
    check(!agent.getAssignedParking(50),
          "agent without assignment has no parking");
    repo.getUsersPOD().back().assignedParkingId = 9999;
    check(!agent.getAssignedParking(50),
          "agent assigned to a missing parking has no parking");

    // Spot control.
    check(agent.occupySpot(1) && repo.getParkingsPOD()[0].availableSpots == 0,
          "occupySpot fills the parking");
    check(repo.getParkingsPOD()[0].status == 1, "occupySpot keeps the parking active");
    check(agent.freeSpot(1) &&
          repo.getParkingsPOD()[0].availableSpots ==
              repo.getParkingsPOD()[0].totalSpots,
          "freeSpot releases every spot");
    check(!agent.occupySpot(9999) && !agent.freeSpot(9999),
          "spot operations reject unknown parkings");

    // Service CRUD.
    parky::ParkingService service;
    service.setName("Tire_Check");
    service.setDescription("Wheel inspection");
    service.setPrice(15.0f);
    service.setStatus(1);
    check(agent.addService(service), "agent adds a service without explicit id");
    check(repo.getServicesPOD().back().id == 7,
          "auto service id continues the sequence");
    service.setId(7);
    service.setPrice(17.5f);
    check(agent.updateService(service) &&
          repo.getServicesPOD().back().price == 17.5f,
          "agent updates a service");
    parky::ParkingService missing;
    missing.setId(9999);
    check(!agent.updateService(missing), "updateService rejects unknown services");
    check(agent.deleteService(7), "agent deletes a service");
    check(!agent.deleteService(9999), "deleteService rejects unknown services");
    check(agent.getServices().size() == 6u,
          "service listing reflects the deletion");
    check(agent.getServices()[0].getId() == 1 &&
          agent.getServices()[0].getName() == "Car_Wash",
          "service listing maps stored POD records");

    // Reservation decisions.
    check(!agent.approveReservation(9999) && !agent.rejectReservation(9999),
          "reservation decisions reject unknown ids");
    check(agent.rejectReservation(1) &&
          repo.getReservationsPOD()[0].status == 3,
          "agent rejects a reservation");
    check(agent.approveReservation(2) &&
          repo.getReservationsPOD()[1].status == 1,
          "agent approves another reservation");
    size_t parking1Count = static_cast<size_t>(std::count_if(
        repo.getReservationsPOD().begin(), repo.getReservationsPOD().end(),
        [](const parky::ReservationPOD &r) { return r.parkingId == 1; }));
    check(agent.getReservationsForParking(1).size() == parking1Count,
          "getReservationsForParking filters by parking");
    check(agent.getReservationsForParking(9999).empty(),
          "getReservationsForParking returns nothing for unknown parkings");

    // Issue reporting stores a pending complaint for the reporter.
    check(agent.submitIssue(2, "Gate_Broken", "Gate 3 is jammed"),
          "agent submits an issue");
    check(repo.getComplaintsPOD().back().id == 9 &&
          repo.getComplaintsPOD().back().citizenId == 2 &&
          repo.getComplaintsPOD().back().status == 0,
          "submitted issue is stored as a pending complaint");
    return 1;
}

// ---------------------------------------------------------------------------
// CitizenService: validation, login, search, booking, reviews, receipts.
// ---------------------------------------------------------------------------

int test_citizen_service_full()
{
    resetDataDir();
    parky::StorageRepository repo;
    check(repo.init() == 0, "citizen tests initialize demo dataset");
    parky::CitizenService citizen(repo);
    parky::AgentService agent(repo);

    // Registration validation matrix.
    parky::User user;
    user.name = "ab";
    user.password = std::string("GoodPass") + "1";
    user.email = "ab@example.test";
    check(!citizen.registerUser(user), "registration rejects short names");
    user.name = "newcomer";
    user.password = std::string("short");
    check(!citizen.registerUser(user), "registration rejects short passwords");
    user.password = std::string("alllower1");
    check(!citizen.registerUser(user), "registration rejects passwords without uppercase");
    user.password = std::string("ALLUPPER1");
    check(!citizen.registerUser(user), "registration rejects passwords without lowercase");
    user.password = std::string("NoDigitsAb");
    check(!citizen.registerUser(user), "registration rejects passwords without digits");
    user.password = std::string("Good") + "Pass1";
    user.email = "bademail";
    check(!citizen.registerUser(user), "registration rejects emails without @");
    user.email = "newcomer@example";
    check(!citizen.registerUser(user), "registration rejects emails without a dot");
    user.email = "newcomer@example.test";
    // registerUser assigns the next free reservation id as the user id.
    const int expectedCitizenId = static_cast<int>(repo.getReservationsPOD().size()) + 1;
    check(citizen.registerUser(user), "registration accepts a valid citizen");
    check(user.getRole() == parky::UserRole::Citizen,
          "registered account is forced to the citizen role");

    // Duplicate email and duplicate name are rejected.
    parky::User sameEmail = user;
    sameEmail.setName("other_name");
    check(!citizen.registerUser(sameEmail), "registration rejects duplicate emails");
    parky::User sameName;
    sameName.name = "newcomer";
    sameName.password = std::string("GoodPass") + "9";
    sameName.email = "other@example.test";
    check(!citizen.registerUser(sameName), "registration rejects duplicate names");

    // Whitespace and pipe characters are rejected inside auth fields.
    parky::User spaced = user;
    spaced.setName("has space");
    spaced.setEmail("spaced@example.test");
    check(!citizen.registerUser(spaced),
          "registration rejects names containing whitespace");
    parky::User piped = user;
    piped.setName("has|pipe");
    piped.setEmail("piped@example.test");
    check(!citizen.registerUser(piped),
          "registration rejects names containing '|'");
    check(!citizen.login("newcomer@example.test", std::string("bad pass")).has_value(),
          "login rejects passwords containing whitespace");

    // Login validation matrix.
    check(citizen.login("newcomer@example.test", std::string("Good") + "Pass1") ==
              expectedCitizenId,
          "login returns the citizen id on success");
    check(!citizen.login("bademail", std::string("Good") + "Pass1").has_value(),
          "login rejects malformed emails");
    check(!citizen.login("newcomer@example.test", std::string("Wrong") + "Pass1").has_value(),
          "login rejects wrong passwords");
    check(!citizen.login("admin@parky.local", std::string("admin")).has_value(),
          "login rejects non-citizen accounts");

    // Multi-criteria parking search.
    check(citizen.searchParkings("", "", false).size() == 12u,
          "unfiltered search returns every parking");
    check(citizen.searchParkings("Tunis", "", false).size() == 1u,
          "name filter narrows the search");
    check(citizen.searchParkings("", "Lac", false).size() == 2u,
          "address filter narrows the search");
    check(agent.occupySpot(1) && citizen.searchParkings("", "", true).size() == 11u,
          "availability filter hides parkings without free spots");
    check(citizen.searchParkings("Tunis", "Lac", false).empty(),
          "combined filters intersect");
    check(citizen.searchParkings("Zzzz", "", false).empty(),
          "search returns nothing for unmatched names");

    // Spot reservation and cancellation.
    check(!citizen.reserveSpot(7, 9999, "2026-04-01", "10:00", 5),
          "reserveSpot rejects unknown parkings");
    check(agent.occupySpot(2) &&
          !citizen.reserveSpot(7, 2, "2026-04-01", "10:00", 5),
          "reserveSpot rejects parkings without free spots");
    int beforeAvailable = repo.getParkingsPOD()[2].availableSpots;
    check(citizen.reserveSpot(7, 3, "2026-04-01", "10:00", 7),
          "reserveSpot books a free spot");
    check(repo.getParkingsPOD()[2].availableSpots == beforeAvailable - 1,
          "reserveSpot decrements the available spot count");
    int spotReservationId = repo.getReservationsPOD().back().id;
    check(spotReservationId == 19, "reserveSpot continues the reservation id sequence");
    check(!citizen.cancelReservation(8, spotReservationId),
          "cancelReservation rejects another citizen's reservation");
    check(!citizen.cancelReservation(7, 9999),
          "cancelReservation rejects unknown reservations");
    check(agent.approveReservation(spotReservationId) &&
          !citizen.cancelReservation(7, spotReservationId),
          "cancelReservation rejects approved reservations");
    repo.getReservationsPOD().back().status = 0; // Restore pending for the test
    check(citizen.cancelReservation(7, spotReservationId),
          "citizen cancels a pending reservation");
    check(repo.getParkingsPOD()[2].availableSpots == beforeAvailable,
          "cancellation restores the available spot count");
    check(repo.getReservationsPOD().back().status == 3,
          "cancelled reservation is marked rejected");

    // Cancelling a service booking must not touch parking spots.
    int availableBeforeService = repo.getParkingsPOD()[2].availableSpots;
    check(citizen.bookService(7, 3, 1), "citizen books a service for cancellation");
    int serviceReservationId = repo.getReservationsPOD().back().id;
    check(citizen.cancelReservation(7, serviceReservationId),
          "citizen cancels a service booking");
    check(repo.getParkingsPOD()[2].availableSpots == availableBeforeService,
          "service cancellation leaves parking spots untouched");

    // Billing combines hourly rate and active service prices only.
    check(citizen.computeBilling(3, 0, 3) == 6.0,
          "billing charges 2 TND per hour");
    check(citizen.computeBilling(3, 0, 0) == 0.0 &&
          citizen.computeBilling(3, 0, -2) == 0.0,
          "billing ignores non-positive hour counts");
    check(citizen.computeBilling(3, 1, 0) == 12.0,
          "billing adds an active service price");
    check(citizen.computeBilling(3, 999, 2) == 4.0,
          "billing ignores unknown services");
    for (auto &s : repo.getServicesPOD()) {
        if (s.id == 2) {
            s.status = 0;
        }
    }
    check(citizen.computeBilling(3, 2, 0) == 0.0,
          "billing ignores inactive services");
    for (auto &s : repo.getServicesPOD()) {
        if (s.id == 2) {
            s.status = 1;
        }
    }

    // Reviews and complaints.
    check(!citizen.submitReview(7, 1, 0, "Bad"),
          "submitReview rejects ratings below 1");
    check(!citizen.submitReview(7, 1, 6, "Too much"),
          "submitReview rejects ratings above 5");
    check(citizen.submitReview(7, 1, 5, "Great spot"),
          "submitReview accepts a valid rating");
    check(repo.getReviewsPOD().back().rating == 5 &&
          repo.getReviewsPOD().back().citizenId == 7,
          "submitted review is stored");
    check(citizen.submitComplaint(7, "Billing", "Charged twice"),
          "citizen submits a complaint");
    check(repo.getComplaintsPOD().back().id == 9 &&
          repo.getComplaintsPOD().back().status == 0,
          "submitted complaint is stored as pending");

    // HTML receipt for a spot reservation.
    check(citizen.reserveSpot(7, 4, "2026-05-01", "09:30", 11),
          "citizen books parking 4 for a receipt");
    int receiptId = repo.getReservationsPOD().back().id;
    std::string receipt = citizen.generateHtmlReceipt(7, receiptId);
    check(contains(receipt, "PARKY") && contains(receipt, "Receipt ID:"),
          "receipt renders the Parky header");
    check(contains(receipt, "Menzah") && contains(receipt, "Spot:"),
          "receipt shows the parking name and spot number");
    check(contains(receipt, "Pending") && contains(receipt, "Total: 2.00 TND"),
          "receipt shows pending status and the hourly fee");
    check(contains(receipt, "Parking Fee:"),
          "spot receipt lists the parking fee line");

    // Receipt status variants for the same reservation.
    check(agent.approveReservation(receiptId) &&
          contains(citizen.generateHtmlReceipt(7, receiptId), "Approved"),
          "approved receipt shows the approved status");
    repo.getReservationsPOD().back().status = 2;
    check(contains(citizen.generateHtmlReceipt(7, receiptId), "Completed"),
          "completed receipt shows the completed status");
    repo.getReservationsPOD().back().status = 3;
    check(contains(citizen.generateHtmlReceipt(7, receiptId), "Rejected"),
          "rejected receipt shows the rejected status");

    // Receipt for a service booking includes the service line, not a spot.
    check(citizen.bookService(7, 4, 2), "citizen books service 2 for a receipt");
    int serviceReceiptId = repo.getReservationsPOD().back().id;
    receipt = citizen.generateHtmlReceipt(7, serviceReceiptId);
    check(contains(receipt, "EV_Charging"),
          "service receipt names the booked service");
    check(contains(receipt, "Total: 18.00 TND"),
          "service receipt totals the service price");
    check(!contains(receipt, "Spot:"), "service receipt omits the spot line");

    // Receipt for a booking whose parking no longer exists.
    check(citizen.bookService(7, 9999, 2),
          "service booking accepts an unknown parking id");
    int missingParkingReceiptId = repo.getReservationsPOD().back().id;
    receipt = citizen.generateHtmlReceipt(7, missingParkingReceiptId);
    check(!receipt.empty() && !contains(receipt, "Parking:"),
          "receipt without a parking record skips the parking section");

    // Negative receipt paths.
    check(citizen.generateHtmlReceipt(7, 99999).empty(),
          "receipt is empty for an unknown reservation");
    check(citizen.generateHtmlReceipt(8, receiptId).empty(),
          "receipt is empty for another citizen's reservation");

    // Reservation lookup per citizen.
    const size_t citizen7Count = static_cast<size_t>(std::count_if(
        repo.getReservationsPOD().begin(), repo.getReservationsPOD().end(),
        [](const parky::ReservationPOD &r) { return r.citizenId == 7; }));
    check(citizen.getReservationsForCitizen(7).size() == citizen7Count,
          "getReservationsForCitizen lists the citizen's bookings");
    check(citizen.getReservationsForCitizen(9999).empty(),
          "getReservationsForCitizen returns nothing for unknown citizens");
    return 1;
}

// ---------------------------------------------------------------------------
// 1000-record capacity guards across all services.
// ---------------------------------------------------------------------------

int test_capacity_guards()
{
    resetDataDir();
    parky::StorageRepository repo;
    check(repo.init() == 0, "capacity tests initialize demo dataset");

    // Fill every collection to the legacy 1000-record capacity.
    for (int i = 0; i < 1000; ++i) {
        repo.getUsersPOD().push_back(parky::UserPOD{});
        repo.getParkingsPOD().push_back(parky::ParkingPOD{});
        repo.getReservationsPOD().push_back(parky::ReservationPOD{});
        repo.getServicesPOD().push_back(parky::ServicePOD{});
        repo.getReviewsPOD().push_back(parky::ReviewPOD{});
        repo.getComplaintsPOD().push_back(parky::ComplaintPOD{});
    }

    parky::AdminService admin(repo);
    parky::AgentService agent(repo);
    parky::CitizenService citizen(repo);

    parky::User user;
    user.id = 5000;
    user.name = "capacity_user";
    user.password = std::string("CapPass") + "1";
    user.email = "cap@example.test";
    check(!admin.addUser(user), "addUser stops at the 1000 record capacity");
    check(!citizen.registerUser(user),
          "registerUser stops at the 1000 record capacity");
    parky::Parking parking;
    parking.name = "Capacity_Parking";
    check(!admin.addParking(parking), "addParking stops at the 1000 record capacity");
    parky::ParkingService service;
    service.setName("Capacity_Service");
    check(!agent.addService(service),
          "addService stops at the 1000 record capacity");
    check(!citizen.reserveSpot(7, 1, "2026-04-01", "10:00", 5),
          "reserveSpot stops at the 1000 record capacity");
    check(!citizen.bookService(7, 1, 1),
          "bookService stops at the 1000 record capacity");
    check(!citizen.submitReview(7, 1, 5, "Full"),
          "submitReview stops at the 1000 record capacity");
    check(!citizen.submitComplaint(7, "Full", "Storage is full"),
          "submitComplaint stops at the 1000 record capacity");
    check(!agent.submitIssue(2, "Full", "Storage is full"),
          "submitIssue stops at the 1000 record capacity");
    return 1;
}

} // namespace

int main()
{
    // Create the sandbox directory directly; tolerate it already existing
    // instead of probing with access()/stat() (avoids a TOCTOU race).
    if (mkdir(TEST_DIR, S_IRWXU) != 0 && errno != EEXIST) {
        perror("create tests/tmp_data");
        return 1;
    }
    // Enter the sandbox through a directory file descriptor instead of a
    // second name-based lookup; closing the mkdir->chdir race window.
    int dirfd = open(TEST_DIR, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (dirfd < 0) {
        perror("open tests/tmp_data");
        return 1;
    }
    if (fchdir(dirfd) != 0) {
        perror("enter tests/tmp_data");
        close(dirfd);
        return 1;
    }
    close(dirfd);

    int result = 1;
    result &= test_heap_growth_and_binary_round_trip();
    remove_runtime_files();
    (void)mkdir("data", S_IRWXU);
    if (!test_roles_and_business_logic()) {
        ++failures;
    }
    remove_runtime_files();
    (void)mkdir("data", S_IRWXU);
    result &= test_model_classes();
    result &= test_storage_repository_paths();
    result &= test_legacy_txt_import();
    result &= test_storage_branch_conditions();
    result &= test_admin_service_full();
    result &= test_agent_service_full();
    result &= test_citizen_service_full();
    result &= test_capacity_guards();
    remove_runtime_files();

    if (chdir("../..") != 0) {
        perror("return from tests/tmp_data");
        return 1;
    }
    (void)rmdir(TEST_DIR);
    std::printf("%d checks, %d failures\n", checks, failures);
    return result && failures == 0 ? 0 : 1;
}
