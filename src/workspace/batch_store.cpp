// MG-3802: batch records of a song (see batch_store.h).
#include "midigenesis/workspace/batch_store.h"

#include <algorithm>
#include <optional>
#include <system_error>
#include <tuple>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"

namespace mg::ws {

namespace {
// The record of this file; nothing when it can't be read or its name is not its key.
std::optional<mg::ai::BatchRecord> readRecord(const std::filesystem::path& file) {
    const auto text = platform::readLimited(file, kMaxBatchRecordBytes);
    if (!text.ok()) return std::nullopt;
    const auto j = Json::parse(text.value());
    if (!j.ok()) return std::nullopt;
    auto r = mg::ai::BatchRecord::fromJson(j.value());
    if (!r.ok() || r.value().key + ".json" != pathToUtf8(file.filename())) return std::nullopt;
    return std::move(r).take();
}
}  // namespace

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
    // MG-4948: a state that is written late must not reopen a batch that another window has closed since (its cost would count twice).
    const auto closed = [](mg::ai::BatchState s) { return s == mg::ai::BatchState::Finished || s == mg::ai::BatchState::Cancelled || s == mg::ai::BatchState::Refused; };
    if (!isNew && there && !closed(record.state))
        if (const auto kept = readRecord(file); kept && closed(kept->state)) return okStatus();
    if (!isNew && !there) return Status::fail("ws.batch.missing", "the batch record is no longer in the song folder");
    std::filesystem::create_directories(dir_, ec);
    if (ec) return Status::fail("io.open", "cannot create the folder for batch records: " + ec.message());
    return platform::saveAtomic(file, text);
}

Status BatchStore::add(const mg::ai::BatchRecord& record) const { return write(record, true); }
Status BatchStore::update(const mg::ai::BatchRecord& record) const { return write(record, false); }

bool BatchStore::songFolderThere() const {
    std::error_code ec;
    return std::filesystem::is_directory(dir_.parent_path(), ec);
}

BatchStore::Loaded BatchStore::load() const {
    Loaded out;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(dir_, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        if (name.front() == '.' || it->path().extension() != ".json") continue;  // '.': left over from an interrupted write
        if (auto r = readRecord(it->path())) out.records.push_back(std::move(*r));
        else out.damaged.push_back(name);
    }
    std::sort(out.records.begin(), out.records.end(), [](const auto& a, const auto& b) { return std::tie(a.created, a.key) < std::tie(b.created, b.key); });
    std::sort(out.damaged.begin(), out.damaged.end());
    return out;
}

}  // namespace mg::ws
