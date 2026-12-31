// MG-1629: see include/midigenesis/workspace/archive_estimate.h.
#include "midigenesis/workspace/archive_estimate.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <set>

#include "midigenesis/core/fs.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/workspace/archive_renders.h"
#include "midigenesis/workspace/storage_budget.h"

namespace mg::ws {

namespace {
std::string megabytes(std::uint64_t bytes) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f MB", static_cast<double>(bytes) / 1'000'000.0);
    return buf;
}

// The drafts a portable archive leaves out by default (kLocalOnlyDraftsExclusion, the rule of snapshotInto): those an event
// names as local only and no checkpoint names.
Result<std::set<std::string>> localOnlyDrafts(StoreReader& reader) {
    auto inventory = reader.inventory();
    if (!inventory.ok()) return inventory.error();
    auto events = reader.events(std::max<std::size_t>(inventory->events, 1));
    if (!events.ok()) return events.error();
    std::set<std::string> out;
    for (const auto& e : events.value()) {
        if (e.payload.find(orch::kLocalOnlyDraftField) == std::string::npos) continue;
        const auto j = Json::parse(e.payload);
        if (j.ok() && j->isObject() && j.value()[orch::kLocalOnlyDraftField].isString()) out.insert(j.value()[orch::kLocalOnlyDraftField].asString());
    }
    auto drafts = reader.checkpointDrafts();
    if (!drafts.ok()) return drafts.error();
    for (const auto& kept : drafts.value()) out.erase(*kept.draftHash);
    return out;
}
}  // namespace

Result<ArchiveEstimate> estimateArchive(StoreReader& reader, const ArchiveRequest& request) {
    ArchiveEstimate e;
    e.compact = request.compact;
    std::set<std::string> leftOut;  // not read either: a damaged one does not stop the export (MG-1629 FR-005)
    if (request.localDrafts != ArchiveLocalDrafts::Included) {
        auto local = localOnlyDrafts(reader);
        if (!local.ok()) return local.error();
        leftOut = std::move(local).take();
    }
    auto kinds = storedKinds(reader, leftOut);
    if (!kinds.ok()) return kinds.error();
    StorageReport report;
    report.kinds = std::move(kinds).take();
    std::uint64_t content = 0;
    for (const auto& c : storageConsumers(report)) {
        if (c.bytes == 0) continue;
        e.parts.push_back({c.kind, c.text, c.bytes});
        content += c.bytes;
    }
    if (request.renders) {
        auto renders = renderHeads(reader);
        if (!renders.ok()) return renders.error();
        if (const std::uint64_t b = renders->bytes(); b > 0) {
            e.parts.push_back({"renders", "Listening copies of each branch", b});
            content += b;
        }
    }
    for (const auto& a : request.assets) {
        std::error_code ec;
        const std::filesystem::path p = pathFromUtf8(a.sourcePath);
        if (!validArchiveAssetName(a.name) || !std::filesystem::is_regular_file(std::filesystem::symlink_status(p, ec)))
            return Error{"ws.archive.asset", "an attached file cannot be read"};
        const auto size = std::filesystem::file_size(p, ec);
        if (ec) return Error{"ws.archive.asset", "an attached file cannot be read"};
        e.parts.push_back({"asset:" + a.name, a.name, static_cast<std::uint64_t>(size)});
        content += size;
    }
    e.parts.push_back({"records", "Archive records", kArchiveRecordsBaseBytes + content / 16});
    std::sort(e.parts.begin(), e.parts.end(), [](const ArchivePart& x, const ArchivePart& y) {
        return x.bytes != y.bytes ? x.bytes > y.bytes : x.kind < y.kind;
    });
    for (const auto& p : e.parts) e.bytes += p.bytes;
    for (const auto& p : e.parts)
        if (p.bytes * 5 >= e.bytes && e.dominant.size() < 3) e.dominant.push_back(p);
    if (e.dominant.empty() && !e.parts.empty()) e.dominant.push_back(e.parts.front());
    return e;
}

std::string archiveEstimateFailedText(const Error& error) { return "The size could not be worked out: " + error.message; }

Json archiveEstimateJson(const Result<ArchiveEstimate>& estimate) {
    if (estimate.ok()) return archiveEstimateJson(estimate.value());
    Json j = Json::object();
    j["error"] = estimate.error().code;
    j["text"] = archiveEstimateFailedText(estimate.error());
    return j;
}

Json archiveEstimateJson(const ArchiveEstimate& e) {
    Json j = Json::object();
    j["bytes"] = Json(e.bytes);
    Json parts = Json::array();
    for (const auto& p : e.parts) {
        Json o = Json::object();
        o["kind"] = p.kind;
        o["text"] = p.text;
        o["bytes"] = Json(p.bytes);
        parts.push(o);
    }
    j["parts"] = parts;
    Json dom = Json::array();
    for (const auto& p : e.dominant) dom.push(Json(p.kind));
    j["dominant"] = dom;
    j["text"] = archiveEstimateText(e);
    j["compact_may_be_smaller"] = e.compact;
    return j;
}

std::string archiveEstimateText(const ArchiveEstimate& e) {
    std::string t = "About " + megabytes(e.bytes) + "; most of it: ";
    for (std::size_t i = 0; i < e.dominant.size(); ++i)
        t += (i ? ", " : "") + e.dominant[i].text + " (" + megabytes(e.dominant[i].bytes) + ")";
    if (e.compact) t += "; the compact archive may be smaller";
    return t;
}

}  // namespace mg::ws
