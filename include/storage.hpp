#ifndef STORAGE_HPP
#define STORAGE_HPP

#include "models.hpp"
#include <vector>
#include <string>
#include <memory>

namespace parky {

class StorageRepository {
public:
    StorageRepository() = default;
    ~StorageRepository() = default;

    StorageRepository(const StorageRepository&) = delete;
    StorageRepository& operator=(const StorageRepository&) = delete;
    StorageRepository(StorageRepository&&) = default;
    StorageRepository& operator=(StorageRepository&&) = default;

    int init();
    int load();
    int save();
    void seed();
    bool generateDemoData();
    void cleanup();

    std::vector<UserPOD>& getUsersPOD() { return users; }
    const std::vector<UserPOD>& getUsersPOD() const { return users; }

    std::vector<ParkingPOD>& getParkingsPOD() { return parkings; }
    const std::vector<ParkingPOD>& getParkingsPOD() const { return parkings; }

    std::vector<ReservationPOD>& getReservationsPOD() { return reservations; }
    const std::vector<ReservationPOD>& getReservationsPOD() const { return reservations; }

    std::vector<ServicePOD>& getServicesPOD() { return services; }
    const std::vector<ServicePOD>& getServicesPOD() const { return services; }

    std::vector<ReviewPOD>& getReviewsPOD() { return reviews; }
    const std::vector<ReviewPOD>& getReviewsPOD() const { return reviews; }

    std::vector<ComplaintPOD>& getComplaintsPOD() { return complaints; }
    const std::vector<ComplaintPOD>& getComplaintsPOD() const { return complaints; }

private:
    static constexpr const char* DATA_DIR = "data";

    std::vector<UserPOD> users;
    std::vector<ParkingPOD> parkings;
    std::vector<ReservationPOD> reservations;
    std::vector<ServicePOD> services;
    std::vector<ReviewPOD> reviews;
    std::vector<ComplaintPOD> complaints;

    bool ensureDataDir();
    bool fileExists(const std::string& path) const;
    bool loadLegacy();

    template<typename POD>
    bool loadRecords(const std::string& path, std::vector<POD>& vec);

    template<typename POD>
    bool saveRecords(const std::string& path, const std::vector<POD>& vec);

    void seedData();
    bool saveAll();
};

template<typename POD>
bool StorageRepository::loadRecords(const std::string& path, std::vector<POD>& vec) {
    FILE* file = fopen(path.c_str(), "rb");
    if (!file) {
        return errno == ENOENT;
    }

    struct ParkyFileHeader {
        char magic[4];
        uint32_t version;
        uint32_t count;
    } header;

    if (fread(&header, sizeof(header), 1, file) != 1 ||
        std::memcmp(header.magic, "PKY2", 4) != 0 || header.version != 2 ||
        header.count > 2147483647U) {
        fclose(file);
        return false;
    }

    vec.clear();
    vec.reserve(header.count);

    POD pod;
    for (uint32_t i = 0; i < header.count; ++i) {
        if (fread(&pod, sizeof(POD), 1, file) != 1) {
            fclose(file);
            return false;
        }
        vec.push_back(pod);
    }

    if (fgetc(file) != EOF || ferror(file)) {
        fclose(file);
        return false;
    }

    fclose(file);
    return true;
}

template<typename POD>
bool StorageRepository::saveRecords(const std::string& path, const std::vector<POD>& vec) {
    struct ParkyFileHeader {
        char magic[4];
        uint32_t version;
        uint32_t count;
    } header;

    std::memcpy(header.magic, "PKY2", 4);
    header.version = 2;
    header.count = static_cast<uint32_t>(vec.size());

    FILE* file = fopen(path.c_str(), "wb");
    if (!file) {
        return false;
    }

    bool ok = fwrite(&header, sizeof(header), 1, file) == 1;

    if (ok && !vec.empty()) {
        ok = fwrite(vec.data(), sizeof(POD), vec.size(), file) == vec.size();
    }

    if (fclose(file) != 0) {
        ok = false;
    }

    return ok;
}

} // namespace parky

#endif // STORAGE_HPP