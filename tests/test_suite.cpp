// test_suite.cpp - Direct C++17 tests for the Parky object-oriented backend
// (StorageRepository, AdminService, AgentService, CitizenService).
#define _POSIX_C_SOURCE 200809L

#include "storage.hpp"
#include "admin_service.hpp"
#include "agent_service.hpp"
#include "citizen_service.hpp"
#include "models.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cerrno>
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

int test_heap_growth_and_binary_round_trip()
{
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
    remove_runtime_files();
    (void)mkdir("data", S_IRWXU);
    int result = test_heap_growth_and_binary_round_trip();
    remove_runtime_files();
    (void)mkdir("data", S_IRWXU);
    if (!test_roles_and_business_logic()) {
        ++failures;
    }
    remove_runtime_files();
    if (chdir("../..") != 0) {
        perror("return from tests/tmp_data");
        return 1;
    }
    (void)rmdir(TEST_DIR);
    std::printf("%d checks, %d failures\n", checks, failures);
    return result && failures == 0 ? 0 : 1;
}