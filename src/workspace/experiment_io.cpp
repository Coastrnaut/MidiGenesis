// MG-3629..3633: shared file helpers (see include/midigenesis/workspace/experiment_io.h).
#include "midigenesis/workspace/experiment_io.h"

#include <atomic>
#include <system_error>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"

namespace mg::exper {

namespace fs = std::filesystem;

Result<Json> readJson(const fs::path& path, std::size_t maxBytes) {
    auto text = platform::readLimited(path, maxBytes);
    if (!text.ok()) return text.error();
    return Json::parse(text.value());
}

Status writeJson(const fs::path& path, const Json& value) {
    std::error_code ec;
    if (path.has_parent_path()) fs::create_directories(path.parent_path(), ec);
    return platform::saveAtomic(path, value.dump() + "\n");
}

Status writeJsonOnce(const fs::path& path, const Json& value) {
    const std::string bytes = value.dump() + "\n";
    std::error_code ec;
    if (path.has_parent_path()) fs::create_directories(path.parent_path(), ec);
    if (!fs::exists(path, ec)) {
        static std::atomic<unsigned> counter{0};
        const fs::path tmp = path.parent_path() / ("." + pathToUtf8(path.filename()) + "." +
                                                   std::to_string(platform::currentProcessId()) + "-" +
                                                   std::to_string(counter++) + ".once");
        auto made = platform::saveAtomic(tmp, bytes);
        if (!made.ok()) return made;
        auto placed = platform::placeNewFile(tmp, path);
        fs::remove(tmp, ec);
        if (!placed.ok() && placed.error().code != "io.exists") return placed;
    }
    auto have = platform::readLimited(path, bytes.size() + 1);
    if (!have.ok()) return have.error();
    if (have.value() != bytes)
        return Status::fail("io.immutable_changed", "a write-once record already holds different bytes: " + pathToUtf8(path));
    return okStatus();
}

std::string digestOf(const Json& value) { return sha256Hex(value.dump()); }

std::string fileDigest(const fs::path& path) {
    auto d = sha256File(pathToUtf8(path));
    return d.ok() ? d.value().first : std::string();
}

Json without(const Json& value, const std::string& key) {
    if (!value.isObject()) return value;
    JsonObject o = value.asObject();
    o.erase(key);
    return Json(std::move(o));
}

}  // namespace mg::exper
