// MG-3802: batch records of a song (see batch_store.h).
#include "midigenesis/workspace/batch_store.h"

#include <algorithm>
#include <system_error>
#include <tuple>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"

namespace mg::ws {

Status BatchStore::write(const mg::ai::BatchRecord& record, bool isNew) const {
    if (!writable_) return Status::fail("ws.batch.read_only", "the song is open read-only; no batch record can be kept");
    const Json j = record.toJson();
    const std::string text = j.dump() + "\n";
    if (auto ok = mg::ai::BatchRecord::fromJson(j); !ok.ok()) return Status::fail("ws.batch.invalid", ok.error().message);
    if (text.size() > kMaxBatchRecordBytes) return Status::fail("ws.batch.invalid", "the batch record is too large");
    const std::filesystem::path file = dir_ / (record.key + ".json");
    std::error_code ec;
    const bool there = std::filesystem::exists(file, ec);
    if (isNew && there) return Status::fail("ws.batch.exists", "a batch record with this name is already kept");
    if (!isNew && !there) return Status::fail("ws.batch.missing", "the batch record is no longer in the song folder");
    std::filesystem::create_directories(dir_, ec);
    if (ec) return Status::fail("io.open", "cannot create the folder for batch records: " + ec.message());
    return platform::saveAtomic(file, text);
}

Status BatchStore::add(const mg::ai::BatchRecord& record) const { return write(record, true); }
Status BatchStore::update(const mg::ai::BatchRecord& record) const { return write(record, false); }

BatchStore::Loaded BatchStore::load() const {
    Loaded out;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(dir_, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        if (name.front() == '.' || it->path().extension() != ".json") continue;  // '.': left over from an interrupted write
        bool good = false;
        if (const auto text = platform::readLimited(it->path(), kMaxBatchRecordBytes); text.ok())
            if (const auto j = Json::parse(text.value()); j.ok())
                if (auto r = mg::ai::BatchRecord::fromJson(j.value()); r.ok() && r.value().key + ".json" == name) {
                    out.records.push_back(std::move(r).take());
                    good = true;
                }
        if (!good) out.damaged.push_back(name);
    }
    std::sort(out.records.begin(), out.records.end(), [](const auto& a, const auto& b) { return std::tie(a.created, a.key) < std::tie(b.created, b.key); });
    std::sort(out.damaged.begin(), out.damaged.end());
    return out;
}

}  // namespace mg::ws
