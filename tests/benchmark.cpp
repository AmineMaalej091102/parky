// benchmark.cpp - Binary vs ASCII serialization benchmark for the C++17
// StorageRepository.
#define _POSIX_C_SOURCE 200809L

#include "storage.hpp"
#include "models.hpp"

#include <cstdio>
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define BENCH_DIR "tests/bench_tmp_data"
#define RECORDS 5000

namespace {

double elapsed_seconds(const struct timespec *start,
                       const struct timespec *end)
{
    return static_cast<double>(end->tv_sec - start->tv_sec) +
           static_cast<double>(end->tv_nsec - start->tv_nsec) / 1000000000.0;
}

long file_size(const char *path)
{
    // Open directly and measure by seeking to the end; no stat() pre-check.
    FILE *file = std::fopen(path, "rb");
    if (file == nullptr) {
        return -1L;
    }
    if (std::fseek(file, 0, SEEK_END) != 0) {
        std::fclose(file);
        return -1L;
    }
    long size = std::ftell(file);
    std::fclose(file);
    return size;
}

bool write_ascii(const parky::StorageRepository &repo)
{
    FILE *file = std::fopen("data/parkings.txt", "w");
    if (file == nullptr) {
        return false;
    }
    for (const auto &p : repo.getParkingsPOD()) {
        if (std::fprintf(file, "%d %s %s %d %d %d\n", p.id, p.name,
                         p.address, p.totalSpots, p.availableSpots,
                         p.status) < 0) {
            std::fclose(file);
            return false;
        }
    }
    if (std::fclose(file) != 0) {
        return false;
    }

    file = std::fopen("data/reservations.txt", "w");
    if (file == nullptr) {
        return false;
    }
    for (const auto &r : repo.getReservationsPOD()) {
        if (std::fprintf(file, "%d %d %d %s %s %d %d\n", r.id, r.citizenId,
                         r.parkingId, r.date, r.time, r.spotNumber,
                         r.status) < 0) {
            std::fclose(file);
            return false;
        }
    }
    return std::fclose(file) == 0;
}

void cleanup_files()
{
    static const char *files[] = {
        "data/users.dat", "data/parkings.dat", "data/reservations.dat",
        "data/services.dat", "data/reviews.dat", "data/complaints.dat",
        "data/parkings.txt", "data/reservations.txt"
    };
    for (const char *path : files) {
        (void)unlink(path);
    }
    (void)rmdir("data/avatars");
    (void)rmdir("data");
}

} // namespace

int main()
{
    struct timespec start;
    struct timespec end;
    double asciiTime;
    double binaryTime;
    long asciiBytes;
    long binaryBytes;
    long firstSize;
    long secondSize;
    bool ok = true;
    int dirfd;

    // Create the sandbox directory directly; tolerate it already existing
    // instead of probing with access()/stat() (avoids a TOCTOU race).
    if (mkdir(BENCH_DIR, S_IRWXU) != 0 && errno != EEXIST) {
        perror("create tests/bench_tmp_data");
        return 1;
    }
    // Enter the sandbox through a directory file descriptor instead of a
    // second name-based lookup; closing the mkdir->chdir race window.
    dirfd = open(BENCH_DIR, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (dirfd < 0) {
        perror("open tests/bench_tmp_data");
        return 1;
    }
    if (fchdir(dirfd) != 0) {
        perror("enter tests/bench_tmp_data");
        close(dirfd);
        return 1;
    }
    close(dirfd);
    cleanup_files();
    (void)mkdir("data", S_IRWXU);

    parky::StorageRepository repo;
    repo.getParkingsPOD().resize(RECORDS);
    repo.getReservationsPOD().resize(RECORDS);
    for (int i = 0; i < RECORDS; ++i) {
        parky::ParkingPOD &p = repo.getParkingsPOD()[i];
        p.id = i + 1;
        std::snprintf(p.name, sizeof(p.name), "Parking_%05d", i + 1);
        std::snprintf(p.address, sizeof(p.address),
                      "Street_%05d_Tunis_Center", i + 1);
        p.totalSpots = 100 + i % 500;
        p.availableSpots = 10 + i % 100;
        p.status = i % 3;

        parky::ReservationPOD &r = repo.getReservationsPOD()[i];
        r.id = i + 1;
        r.citizenId = 10000 + i;
        r.parkingId = i + 1;
        std::snprintf(r.date, sizeof(r.date), "2026-12-%02d", i % 28 + 1);
        std::snprintf(r.time, sizeof(r.time), "%02d:%02d", i % 24, i % 60);
        r.spotNumber = i + 1;
        r.status = i % 3;
    }

    if (clock_gettime(CLOCK_MONOTONIC, &start) != 0 || !write_ascii(repo) ||
        clock_gettime(CLOCK_MONOTONIC, &end) != 0) {
        std::fprintf(stderr, "ASCII benchmark serialization failed.\n");
        ok = false;
    }
    asciiTime = ok ? elapsed_seconds(&start, &end) : 0.0;
    firstSize = file_size("data/parkings.txt");
    secondSize = file_size("data/reservations.txt");
    asciiBytes = firstSize < 0 || secondSize < 0 ? -1L : firstSize + secondSize;

    if (clock_gettime(CLOCK_MONOTONIC, &start) != 0 || repo.save() == 0 ||
        clock_gettime(CLOCK_MONOTONIC, &end) != 0) {
        std::fprintf(stderr, "Binary benchmark serialization failed.\n");
        ok = false;
    }
    binaryTime = ok ? elapsed_seconds(&start, &end) : 0.0;
    firstSize = file_size("data/parkings.dat");
    secondSize = file_size("data/reservations.dat");
    binaryBytes = firstSize < 0 || secondSize < 0 ?
                  -1L : firstSize + secondSize;

    if (asciiBytes < 0 || binaryBytes < 0) {
        std::fprintf(stderr, "Unable to read benchmark file sizes.\n");
        ok = false;
    } else {
        std::printf("Records per entity: %d\n", RECORDS);
        std::printf("ASCII .txt:  %.6f seconds, %ld bytes (parking + reservation)\n",
                    asciiTime, asciiBytes);
        std::printf("Binary .dat: %.6f seconds, %ld bytes (parking + reservation)\n",
                    binaryTime, binaryBytes);
    }

    cleanup_files();
    (void)chdir("../..");
    (void)rmdir(BENCH_DIR);
    return ok ? 0 : 1;
}