// MG-966 (Round 7 HA): planted run folders, byte I/O and a test-only sha256 (FIPS 180-4) for converted tests.
// The sha256 here is independent of the product's hashing code, so a converted test of a product hash writer does not
// round-trip through the code under test (T1). Product-free: standard library only.
#pragma once

#include <filesystem>
#include <stdexcept>
#include <string>

namespace mgh {

std::string readBytes(const std::filesystem::path& path);  // throws std::runtime_error when unreadable
void writeBytes(const std::filesystem::path& path, const std::string& bytes);  // creates parent folders

std::string sha256Hex(const std::string& bytes);
std::string sha256File(const std::filesystem::path& path);

// A fresh folder `<work>/<name>` (removed first if it exists) that a test fills with planted files.
// Relative names must stay inside the folder: absolute names and `..` parts are refused (std::invalid_argument).
class PlantedFolder {
public:
    PlantedFolder(const std::filesystem::path& work, const std::string& name);
    std::filesystem::path add(const std::string& rel, const std::string& bytes);
    std::filesystem::path copy(const std::string& rel, const std::filesystem::path& from);
    const std::filesystem::path& path() const { return root_; }

private:
    std::filesystem::path checked(const std::string& rel) const;
    std::filesystem::path root_;
};

}  // namespace mgh
