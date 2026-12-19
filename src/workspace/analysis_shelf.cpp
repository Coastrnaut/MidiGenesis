// MG-1484 analysis shelf. See midigenesis/workspace/analysis_shelf.h.
#include "midigenesis/workspace/analysis_shelf.h"

#include <algorithm>
#include <cctype>
#include <system_error>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/platform.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::ws {
namespace {

constexpr std::size_t kMaxRecordBytes = 64u * 1024u * 1024u;

bool validRevision(std::string_view r) {
    if (r.empty() || r.size() > 64) return false;
    return std::all_of(r.begin(), r.end(), [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-'; });
}

std::optional<AnalysisRecord> recordFromJson(const Json& j) {
    if (!j.isObject() || j["schema"].asString() != kAnalysisRecordSchema) return std::nullopt;
    if (!j["revision"].isString() || !j["score_hash"].isString() || !j["analyser_version"].isString() || !j.contains("result")) return std::nullopt;
    AnalysisRecord r;
    r.revision = j["revision"].asString();
    r.scoreHash = j["score_hash"].asString();
    r.analyserVersion = j["analyser_version"].asString();
    r.result = j["result"];
    return r;
}

std::string fileNameFor(std::string_view version) { return sha256Hex(std::string(version)) + ".json"; }

}  // namespace

Status checkAnalyserVersion(std::string_view v) {
    const bool ok = !v.empty() && v.size() <= 64 && std::all_of(v.begin(), v.end(), [](char c) {
        return std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '-' || c == '_' || c == '+' || c == ' ';
    });
    if (!ok) return Status::fail("ws.analysis.bad_version", "an analyser version is 1..64 bytes of letters, digits, '.', '-', '_', '+' and spaces");
    return okStatus();
}

Analyser defaultAnalyser() {
    Analyser a;
    a.version = std::string(kEngineVersion);
    a.run = [](const Composition& c) -> Result<Json> {
        Json metrics = Json::object();
        for (const auto& m : analysis::computeMetrics(c)) {
            Json e = Json::object();
            e["value"] = m.value;
            e["confidence"] = m.confidence;
            e["unknown"] = m.unknown;
            metrics[m.id] = e;
        }
        Json j = Json::object();
        j["metrics"] = metrics;
        return j;
    };
    return a;
}

Json analysisRecordJson(const AnalysisRecord& r) {
    Json j = Json::object();
    j["schema"] = kAnalysisRecordSchema;
    j["revision"] = r.revision;
    j["score_hash"] = r.scoreHash;
    j["analyser_version"] = r.analyserVersion;
    j["result"] = r.result;
    return j;
}

const char* storeOutcomeName(StoreOutcome o) { return o == StoreOutcome::AlreadyPresent ? "already_present" : "stored"; }

Result<StoreOutcome> AnalysisShelf::store(const AnalysisRecord& record) const {
    if (auto v = checkAnalyserVersion(record.analyserVersion); !v.ok()) return Result<StoreOutcome>::fail(v.error().code, v.error().message);
    if (!validRevision(record.revision))
        return Result<StoreOutcome>::fail("ws.analysis.bad_revision", "a revision id is 1..64 letters, digits, '_' or '-'");
    const std::filesystem::path dir = root_ / pathFromUtf8(record.revision);
    const std::filesystem::path file = dir / fileNameFor(record.analyserVersion);
    std::error_code ec;
    if (std::filesystem::exists(file, ec)) {
        auto text = platform::readLimited(file, kMaxRecordBytes);
        std::optional<AnalysisRecord> old;
        if (text.ok())
            if (auto j = Json::parse(text.value()); j.ok()) old = recordFromJson(j.value());
        if (old && old->revision == record.revision && old->analyserVersion == record.analyserVersion && old->scoreHash == record.scoreHash &&
            old->result.dump() == record.result.dump())
            return StoreOutcome::AlreadyPresent;
        return Result<StoreOutcome>::fail("ws.analysis.conflict", "revision " + record.revision + " already has a different result under analyser version '" +
                                                                      record.analyserVersion + "'; the stored result is kept");
    }
    std::filesystem::create_directories(dir, ec);
    if (ec) return Result<StoreOutcome>::fail("io.open", "cannot create the analysis folder: " + ec.message());
    auto st = platform::saveAtomic(file, analysisRecordJson(record).dump(1) + "\n");
    if (!st.ok()) return Result<StoreOutcome>::fail(st.error().code, st.error().message);
    return StoreOutcome::Stored;
}

Result<std::vector<ShelfEntry>> AnalysisShelf::list(std::string_view revision, std::string_view currentScoreHash) const {
    if (!validRevision(revision))
        return Result<std::vector<ShelfEntry>>::fail("ws.analysis.bad_revision", "a revision id is 1..64 letters, digits, '_' or '-'");
    std::vector<ShelfEntry> good, damaged;
    const std::filesystem::path dir = root_ / pathFromUtf8(std::string(revision));
    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec)) return good;
    for (const auto& de : std::filesystem::directory_iterator(dir, ec)) {
        if (!de.is_regular_file(ec)) continue;
        const std::string name = pathToUtf8(de.path().filename());
        if (name.size() < 5 || name.compare(name.size() - 5, 5, ".json") != 0 || name.front() == '.') continue;  // temporary files start with '.'
        ShelfEntry e;
        e.file = name;
        std::optional<AnalysisRecord> rec;
        if (auto text = platform::readLimited(de.path(), kMaxRecordBytes); text.ok())
            if (auto j = Json::parse(text.value()); j.ok()) rec = recordFromJson(j.value());
        if (!rec || rec->revision != revision || fileNameFor(rec->analyserVersion) != name) {
            e.status = "damaged";
            e.code = "ws.analysis.damaged";
            damaged.push_back(std::move(e));
            continue;
        }
        const bool stale = rec->scoreHash != currentScoreHash;
        e.status = stale ? "stale" : "current";
        e.code = stale ? "ws.analysis.stale" : "";
        e.record = std::move(rec);
        good.push_back(std::move(e));
    }
    std::sort(good.begin(), good.end(), [](const ShelfEntry& a, const ShelfEntry& b) { return a.record->analyserVersion < b.record->analyserVersion; });
    std::sort(damaged.begin(), damaged.end(), [](const ShelfEntry& a, const ShelfEntry& b) { return a.file < b.file; });
    for (auto& d : damaged) good.push_back(std::move(d));
    return good;
}

Result<ReanalyseResult> reanalyse(WorkspaceService& service, std::string_view revision, const Analyser& analyser, const AnalysisShelf& shelf) {
    if (auto v = checkAnalyserVersion(analyser.version); !v.ok()) return Result<ReanalyseResult>::fail(v.error().code, v.error().message);
    auto snap = service.snapshotAt(revision);
    if (!snap.ok()) return Result<ReanalyseResult>::fail(snap.error().code, snap.error().message);
    if (!analyser.run) return Result<ReanalyseResult>::fail("ws.analysis.no_analyser", "the analyser has no function");
    auto result = analyser.run(snap.value().envelope.score);
    if (!result.ok()) return Result<ReanalyseResult>::fail(result.error().code, result.error().message);
    ReanalyseResult out;
    out.record.revision = snap.value().revision.id.str();
    out.record.scoreHash = snap.value().revision.scoreHash;
    out.record.analyserVersion = analyser.version;
    out.record.result = std::move(result).take();
    auto stored = shelf.store(out.record);
    if (!stored.ok()) return Result<ReanalyseResult>::fail(stored.error().code, stored.error().message);
    out.outcome = stored.value();
    return out;
}

}  // namespace mg::ws
