// Workspace health and write guard (MG-335). See include/midigenesis/workspace/health.h and
// specs/335-mg-335-workspace-health/contracts/health.md.
#include "midigenesis/workspace/health.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/migration_safety.h"

#include <cctype>
#include <cstdio>
#include <string>

namespace mg::ws {

std::string olderExportAdvice(const std::vector<std::string>& problems) {
    for (const auto& p : problems)
        if (p.rfind("upgrade steps", 0) == 0) return {};  // the copy cannot be upgraded, so nothing could be exported
    return ". Without a backup, midigenesis_ws export DIR --out FILE.mid reads what it can from a temporary copy; the song stays as it is";
}

namespace {

std::string mib(std::uint64_t bytes) { return std::to_string(bytes / (1024ull * 1024ull)) + " MiB"; }

HealthIssue corruptIssue(const std::vector<std::string>& problems, int olderSchema = 0) {
    if (olderSchema > 0)  // MG-4909, MG-4961: nothing upgrades a damaged song, and an export reads a temporary copy
        return {"ws.health.corrupt",
                "the stored data failed its integrity check (" + std::to_string(problems.size()) + " problem(s)); the song has an older format (" +
                    std::to_string(olderSchema) + ")",
                "nothing was changed; keep this copy as it is - restore a backup into a new workspace with midigenesis_ws restore "
                "BACKUP_FOLDER --into NEWDIR, or in the studio with File > Restore Backup as New Workspace" + olderExportAdvice(problems)};
    return {"ws.health.corrupt",
            "the stored data failed its integrity check" + (problems.empty() ? std::string() : " (" + std::to_string(problems.size()) + " problem(s))") +
                "; saving is stopped",  // the guard's recheck knows only the state; its caller counts the problems
            "the versions already saved are left exactly as they are; do not keep editing this copy - export an intact version "
            "or restore a backup into a new workspace with File > Restore Backup as New Workspace in the studio"};
}

HealthIssue unknownIssue() {
    return {"ws.health.integrity_unknown", "the integrity of the stored data could not be checked; saving is stopped",
            "nothing was written; close other programs using the workspace and run the health check again"};
}

HealthIssue lowSpaceIssue(std::uint64_t free, std::uint64_t margin) {
    return {"ws.health.low_space", "only " + mib(free) + " free on the drive, below the safety margin of " + mib(margin) + "; saving is stopped",
            "all saved versions are safe; free space on the drive (or move the workspace to a larger local drive), then save again"};
}

HealthIssue saveFailedIssue(const Error& e) {
    return {"ws.health.save_failed", "the last save failed (" + e.code + "); further saves are stopped until the workspace is checked again",
            "the versions saved before the failure are safe and the failed change was not stored; fix the cause (free space, "
            "permissions, the drive) and run the health check, then save again"};
}

}  // namespace

std::string_view integrityStateName(IntegrityState s) {
    switch (s) {
        case IntegrityState::Ok: return "ok";
        case IntegrityState::Problems: return "problems";
        case IntegrityState::Unknown: return "unknown";
    }
    return "unknown";
}

std::string_view readOnlyCauseName(ReadOnlyCause c) {
    switch (c) {
        case ReadOnlyCause::None: return "none";
        case ReadOnlyCause::HeldByOtherSession: return "held_by_other_session";
        case ReadOnlyCause::OpenedReadOnly: return "opened_read_only";
        case ReadOnlyCause::FileNotWritable: return "file_not_writable";
    }
    return "none";
}

bool isStickyStoreError(std::string_view code) {
    return code == "ws.store.disk_full" || code == "ws.store.io" || code == "ws.store.corrupt" || code == "ws.store.permission";
}

HealthReport assessHealth(WorkspaceService* svc, const HealthFacts& f) {
    HealthReport r;
    r.integrity = f.integrity;
    r.problems = f.problems;
    r.freeBytes = f.freeBytes;
    r.minFreeBytes = f.minFreeBytes;
    r.readOnly = f.readOnly;
    r.olderSchema = f.olderSchema;
    if (svc) {
        auto branches = svc->branches();
        if (branches.ok()) {
            for (const auto& b : branches.value()) {
                if (!b.head) continue;
                auto snap = svc->snapshotAt(b.head->str());
                if (!snap.ok()) continue;
                if (!r.lastCommit || snap->revision.sequence > r.lastCommit->sequence)
                    r.lastCommit = LastCommit{snap->revision.sequence, snap->revision.id, snap->revision.createdAt, snap->revision.author, b.name};
            }
        }
    }
    if (f.olderSchema > 0 && f.integrity == IntegrityState::Ok)
        r.issues.push_back({"ws.health.older_format", olderFormatText(f.olderSchema), olderFormatChecked()});
    if (f.integrity == IntegrityState::Problems) r.issues.push_back(corruptIssue(f.problems, f.olderSchema));
    if (f.integrity == IntegrityState::Unknown) r.issues.push_back(unknownIssue());
    if (f.freeBytes && *f.freeBytes < f.minFreeBytes) r.issues.push_back(lowSpaceIssue(*f.freeBytes, f.minFreeBytes));
    if (f.lastSaveFailure) r.issues.push_back(saveFailedIssue(*f.lastSaveFailure));
    switch (f.readOnly) {
        case ReadOnlyCause::None: break;
        case ReadOnlyCause::HeldByOtherSession:
            r.issues.push_back({"ws.health.read_only",
                                "the workspace is open in another session" + (f.readOnlyDetail.empty() ? std::string() : " (" + f.readOnlyDetail + ")") +
                                    "; it can only be read here",
                                "your saved versions are safe; close the workspace in the other session to edit it here"});
            break;
        case ReadOnlyCause::OpenedReadOnly:
            r.issues.push_back({"ws.health.read_only", "the workspace was opened read-only",
                                "nothing will be written; open it normally to make changes"});
            break;
        case ReadOnlyCause::FileNotWritable:
            r.issues.push_back({"ws.health.read_only", "the workspace file or folder cannot be written" +
                                    (f.readOnlyDetail.empty() ? std::string() : " (" + f.readOnlyDetail + ")"),
                                "your saved versions are safe; check the file's read-only setting and the folder permissions"});
            break;
    }
    const bool refused = f.integrity != IntegrityState::Ok || (f.freeBytes && *f.freeBytes < f.minFreeBytes) || f.lastSaveFailure.has_value() ||
                         f.readOnly != ReadOnlyCause::None;
    r.writesAllowed = !refused;
    if (!f.freeBytes)
        r.issues.push_back({"ws.health.space_unknown", "the free space on the drive could not be determined",
                            "saving stays allowed; keep an eye on the drive's free space"});
    return r;
}

Json healthToJson(const HealthReport& r) {
    Json j = Json::object();
    j["ok"] = r.writesAllowed;
    j["integrity"] = std::string(integrityStateName(r.integrity));
    Json ps = Json::array();
    for (const auto& p : r.problems) ps.push(p);
    j["problems"] = ps;
    if (r.lastCommit) {
        Json l = Json::object();
        l["sequence"] = Json(r.lastCommit->sequence);
        l["id"] = r.lastCommit->id.str();
        l["at"] = formatUtc(r.lastCommit->at);
        l["author"] = r.lastCommit->author;
        l["branch"] = r.lastCommit->branch;
        j["lastCommit"] = l;
    } else {
        j["lastCommit"] = Json();
    }
    j["freeBytes"] = r.freeBytes ? Json(*r.freeBytes) : Json();
    j["minFreeBytes"] = Json(r.minFreeBytes);
    j["readOnly"] = std::string(readOnlyCauseName(r.readOnly));
    j["writesAllowed"] = r.writesAllowed;
    Json is = Json::array();
    for (const auto& i : r.issues) {
        Json x = Json::object();
        x["code"] = i.code;
        x["message"] = i.message;
        x["action"] = i.action;
        is.push(x);
    }
    j["issues"] = is;
    if (r.olderSchema > 0 && r.integrity == IntegrityState::Ok) j["olderFormat"] = olderFormatJson(r.olderSchema);
    return j;
}

HealthGuardedStore::HealthGuardedStore(WorkspaceStore& inner, SpaceProbe space, std::uint64_t minFreeBytes)
    : inner_(&inner), space_(std::move(space)), minFree_(minFreeBytes) {}

void HealthGuardedStore::setIntegrity(IntegrityState s, std::vector<std::string> problems) {
    integrity_ = s;
    problems_ = std::move(problems);
}

std::optional<Error> HealthGuardedStore::gate() const {
    if (integrity_ == IntegrityState::Problems) {
        const auto i = corruptIssue(problems_);
        return Error{i.code, i.message + "; " + i.action};
    }
    if (integrity_ == IntegrityState::Unknown) {
        const auto i = unknownIssue();
        return Error{i.code, i.message + "; " + i.action};
    }
    if (sticky_) {
        const auto i = saveFailedIssue(*sticky_);
        return Error{i.code, i.message + "; " + i.action};
    }
    if (space_) {
        if (auto free = space_(); free && *free < minFree_) {
            const auto i = lowSpaceIssue(*free, minFree_);
            return Error{i.code, i.message + "; " + i.action};
        }
    }
    return std::nullopt;
}

Status HealthGuardedStore::recheck(IntegrityState integrity) {
    integrity_ = integrity;
    if (integrity != IntegrityState::Ok) {
        auto g = gate();
        return g ? Status(*g) : okStatus();
    }
    if (space_) {
        if (auto free = space_(); free && *free < minFree_) {
            const auto i = lowSpaceIssue(*free, minFree_);
            return Status::fail(i.code, i.message + "; " + i.action);
        }
    }
    sticky_.reset();
    return okStatus();
}

void HealthGuardedStore::observe(const Error& e) {
    if (isStickyStoreError(e.code)) sticky_ = e;
}

Result<std::unique_ptr<StoreReader>> HealthGuardedStore::read() { return inner_->read(); }

Result<std::unique_ptr<StoreTransaction>> HealthGuardedStore::write() {
    if (auto refused = gate()) return *refused;
    auto tx = inner_->write();
    if (!tx.ok()) observe(tx.error());
    return tx;
}

StorageStatus describeStorage(std::optional<std::uint64_t> freeBytes, std::uint64_t minFreeBytes, const std::optional<SavedAt>& last) {
    auto oneDecimal = [](double v) {
        char buf[32];
        std::snprintf(buf, sizeof buf, "%.1f", v);
        return std::string(buf);
    };
    std::string free;
    if (!freeBytes) free = "free space unknown";
    else if (*freeBytes >= 1000000000ull) free = oneDecimal(static_cast<double>(*freeBytes) / 1e9) + " GB free";
    else free = oneDecimal(static_cast<double>(*freeBytes) / 1e6) + " MB free";
    const std::string saved = last ? "last saved " + last->when + " (version " + std::to_string(last->version) + ")" : "nothing saved yet";
    StorageStatus st;
    st.low = freeBytes && *freeBytes < minFreeBytes;
    if (st.low) {
        std::string s = saved;
        s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])));
        st.text = "Low space: " + free + " (needs " + oneDecimal(static_cast<double>(minFreeBytes) / (1024.0 * 1024.0)) +
                  " MiB); saving will stop until space is freed. " + s;
    } else {
        st.text = "Space: " + free + ", " + saved;
    }
    st.accessible = "Storage: " + st.text;
    return st;
}

Result<WriteScopeReport> checkWriteScope(WorkspaceStore& store) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto branches = rd.value()->branches();
    if (!branches.ok()) return branches.error();
    WriteScopeReport out;
    const BlobStore& blobs = rd.value()->blobs();
    for (const auto& b : branches.value()) {
        if (!b.head) continue;
        ++out.branchesChecked;
        const std::string where = "branch " + b.name + ": version " + b.head->str() + ": ";
        auto rec = rd.value()->revision(*b.head);
        ++out.objectsRead;
        if (!rec.ok()) {
            out.problems.push_back(where + rec.error().code + ": " + rec.error().message);
            continue;
        }
        if (!rec.value()) {
            out.problems.push_back(where + "ws.service.revision: the version record is missing");
            continue;
        }
        auto envelope = blobs.get(rec.value()->envelopeHash, BlobKind::Envelope);
        ++out.objectsRead;
        if (!envelope.ok()) {
            out.problems.push_back(where + envelope.error().code + ": " + envelope.error().message);
            continue;
        }
        std::optional<Error> partError;
        auto decoded = decodeEnvelope(envelope.value(), [&](const std::string& h) -> std::optional<std::string> {
            ++out.objectsRead;
            auto part = blobs.get(h);
            if (part.ok()) return part.value();
            if (!partError) partError = part.error();
            return std::nullopt;
        });
        if (partError) out.problems.push_back(where + partError->code + ": " + partError->message);
        else if (!decoded.ok()) out.problems.push_back(where + decoded.error().code + ": " + decoded.error().message);
    }
    return out;
}

}  // namespace mg::ws
