// Durability policy and save status (MG-337). See include/midigenesis/workspace/durability.h and
// specs/337-mg-337-durability-policy/contracts/durability.md.
#include "midigenesis/workspace/durability.h"

#include <cctype>

#include "midigenesis/core/json.h"

namespace mg::ws {

namespace {

std::string describe(const EffectiveModes& m) {
    return "journal_mode=" + m.journalMode + " synchronous=" + std::to_string(m.synchronous) +
           " foreign_keys=" + std::string(m.foreignKeys ? "1" : "0");
}

bool startsWithIgnoreCase(std::string_view s, std::string_view prefix) {
    if (s.size() < prefix.size()) return false;
    for (std::size_t i = 0; i < prefix.size(); ++i)
        if (std::tolower(static_cast<unsigned char>(s[i])) != std::tolower(static_cast<unsigned char>(prefix[i]))) return false;
    return true;
}

bool isSep(char c) { return c == '\\' || c == '/'; }

}  // namespace

std::string_view durabilityClassName(DurabilityClass c) {
    switch (c) {
        case DurabilityClass::Durable: return "durable";
        case DurabilityClass::Fallback: return "fallback";
        case DurabilityClass::ReadOnly: return "read_only";
        case DurabilityClass::Refused: return "refused";
    }
    return "refused";
}

DurabilityReport assessDurability(const EffectiveModes& modes, const DurabilityRequest& request) {
    DurabilityReport r;
    r.modes = modes;
    if (request.networkPath) r.warnings.emplace_back(kNetworkLocationWarning);
    if (request.syncFolder) r.warnings.emplace_back(kSyncFolderWarning);
    if (request.readOnly || modes.readOnly) {
        r.cls = DurabilityClass::ReadOnly;  // never writes: report only
        return r;
    }
    if (modes.synchronous < 2 || !modes.foreignKeys) {
        r.cls = DurabilityClass::Refused;
        r.refusal = Error{"ws.store.pragma", "effective settings " + describe(modes) + " (required synchronous FULL or EXTRA and foreign keys on)"};
        return r;
    }
    if (modes.journalMode == "wal") {
        r.cls = DurabilityClass::Durable;
        return r;
    }
    if (modes.journalMode == "delete" && request.allowRollbackFallback) {
        r.cls = DurabilityClass::Fallback;
        return r;
    }
    r.cls = DurabilityClass::Refused;
    r.refusal = Error{"ws.store.durability",
                      "write-ahead logging is not available on this storage (effective " + describe(modes) + ")" +
                          (request.allowRollbackFallback ? "; the rollback-journal fallback could not be verified either"
                                                         : "; store the workspace on a local disk or open it with the explicit "
                                                           "rollback-journal fallback")};
    return r;
}

bool isNetworkPath(std::string_view p) {
    if (p.size() < 3 || !isSep(p[0]) || !isSep(p[1])) return false;
    // Win32 device namespaces: \\?\ and \\.\ (local unless \\?\UNC\).
    if ((p[2] == '?' || p[2] == '.') && p.size() >= 4 && isSep(p[3])) return startsWithIgnoreCase(p.substr(4), "unc") && p.size() > 7 && isSep(p[7]);
    return !isSep(p[2]);
}

std::string durabilityEventPayload(const DurabilityReport& report) {
    Json j = Json::object();
    j["actor"] = "system";
    j["class"] = std::string(durabilityClassName(report.cls));
    j["engine"] = report.modes.sqliteVersion;
    j["foreign_keys"] = report.modes.foreignKeys;
    j["journal_mode"] = report.modes.journalMode;
    j["synchronous"] = report.modes.synchronous;
    Json w = Json::array();
    for (const auto& x : report.warnings) w.push(Json(x));
    j["warnings"] = std::move(w);
    return j.dump();
}

std::string_view saveStateName(SaveState s) {
    switch (s) {
        case SaveState::Clean: return "clean";
        case SaveState::Pending: return "pending";
        case SaveState::Saving: return "saving";
        case SaveState::Saved: return "saved";
        case SaveState::Failed: return "failed";
    }
    return "failed";
}

void SaveTracker::markPending() {
    std::lock_guard g(mutex_);
    pending_ = true;
    if (view_.state != SaveState::Failed && !view_.saving) view_.state = SaveState::Pending;
}

void SaveTracker::beginSave() {
    std::lock_guard g(mutex_);
    view_.saving = true;
    if (view_.state != SaveState::Failed) view_.state = SaveState::Saving;
}

void SaveTracker::committed(std::optional<RevisionToken> token) {
    std::lock_guard g(mutex_);
    view_.state = SaveState::Saved;
    view_.saving = false;
    pending_ = false;
    view_.error.reset();
    view_.confirmedByReadBack = false;
    if (token) view_.token = std::move(token);
    ++view_.commits;
}

void SaveTracker::confirmedFromReadBack(RevisionToken token) {
    std::lock_guard g(mutex_);
    if (view_.state != SaveState::Failed) return;
    view_.state = SaveState::Saved;
    view_.saving = false;
    pending_ = false;
    view_.error.reset();
    view_.token = std::move(token);
    view_.confirmedByReadBack = true;
    ++view_.commits;
}

void SaveTracker::confirmedAt(std::int64_t atMs, std::int64_t oldestEditMs) {
    std::lock_guard g(mutex_);
    if (view_.state != SaveState::Saved) return;
    view_.confirmedAtMs = atMs;
    view_.confirmDelayMs = atMs > oldestEditMs ? atMs - oldestEditMs : 0;
}

void SaveTracker::failed(const Error& error) {
    std::lock_guard g(mutex_);
    view_.state = SaveState::Failed;
    view_.saving = false;
    view_.error = error;
    ++view_.failures;
}

void SaveTracker::discardPending() {
    std::lock_guard g(mutex_);
    view_.saving = false;
    pending_ = false;
    if (view_.state == SaveState::Failed) return;
    view_.state = view_.commits > 0 ? SaveState::Saved : SaveState::Clean;
}

void SaveTracker::clearFailure() {
    std::lock_guard g(mutex_);
    if (view_.state != SaveState::Failed) return;
    view_.error.reset();
    view_.state = pending_ ? SaveState::Pending : view_.commits > 0 ? SaveState::Saved : SaveState::Clean;
}

SaveView SaveTracker::view() const {
    std::lock_guard g(mutex_);
    return view_;
}

bool SaveTracker::criticalPersistenceAvailable() const {
    std::lock_guard g(mutex_);
    return view_.state != SaveState::Failed;
}

}  // namespace mg::ws
