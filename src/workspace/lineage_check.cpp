// MG-3832: the lineage check of a replayed version (see include/midigenesis/workspace/lineage_check.h).
#include "midigenesis/core/private_marks.h"
#include "midigenesis/workspace/lineage_check.h"

#include <algorithm>
#include <map>
#include <set>

#include "midigenesis/ai/model_support.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/revision_provenance.h"

namespace mg::ws {

namespace {

using Versions = std::map<std::string, const HistoryRevisionEntry*>;

Versions versionsOf(const HistoryManifest& m) {
    Versions out;
    for (const auto& r : m.revisions) out[r.id] = &r;
    return out;
}

std::string joined(const std::vector<std::string>& ids) {
    std::string text;
    for (const auto& id : ids) text += (text.empty() ? "" : " ") + id;
    return text;
}

std::string engineOf(const HistoryRevisionEntry& r) { return r.engine.empty() ? std::string(kUnknownProvenance) : r.engine; }

void addBuild(std::vector<LineageBuild>& builds, const HistoryRevisionEntry& r) {
    for (auto& b : builds)
        if (b.compiler == r.compiler && b.fpMode == r.fpMode && b.buildType == r.buildType && b.engineVersion == engineOf(r)) {
            ++b.versions;
            return;
        }
    builds.push_back({r.compiler, r.fpMode, r.buildType, engineOf(r), 1});
}

// Walks every parent of `revision`. A missing parent is a problem unless the song records a clean-up.
void walkChain(const HistoryManifest& song, const Versions& versions, const std::string& revision, LineageReport& out) {
    std::set<std::string> seen;
    std::vector<std::string> todo{revision};
    std::map<std::uint64_t, const HistoryRevisionEntry*, std::greater<>> chain;
    while (!todo.empty()) {
        const std::string id = todo.back();
        todo.pop_back();
        if (!seen.insert(id).second) continue;
        const auto it = versions.find(id);
        if (it == versions.end()) {
            if (song.removedSequences.empty()) out.chainProblem = "version " + id + " of the chain is missing";
            else out.chainComplete = false;
            continue;
        }
        const HistoryRevisionEntry& version = *it->second;
        chain[version.sequence] = &version;
        for (const auto& parent : version.parents) {
            todo.push_back(parent);
            const auto p = versions.find(parent);
            if (p != versions.end() && p->second->sequence >= version.sequence)
                out.chainProblem = "version " + std::to_string(version.sequence) + " names a parent that is not older";
        }
    }
    out.chainVersions = chain.size();
    for (const auto& [sequence, version] : chain) addBuild(out.builds, *version);
}

void compareVersion(const HistoryRevisionEntry& archived, const HistoryRevisionEntry& now, LineageReport& out) {
    const auto differ = [&](const char* value, const std::string& was, const std::string& is) {
        if (was == is) return;
        ++out.differenceCount;
        if (out.differences.size() < kMaxListedLineageDifferences) out.differences.push_back({archived.id, archived.sequence, value, was, is});
    };
    differ("sequence", std::to_string(archived.sequence), std::to_string(now.sequence));
    if (archived.score != now.score) differ("content", archived.score, now.score);
    else differ("content", archived.envelope, now.envelope);
    differ("plan", archived.plan, now.plan);
    differ("constraints", archived.constraints, now.constraints);
    differ("locks", archived.locks, now.locks);
    differ("parents", joined(archived.parents), joined(now.parents));
    differ("author", archived.author, now.author);
    differ("engineVersion", engineOf(archived), engineOf(now));
    differ("compiler", archived.compiler, now.compiler);
    differ("fpMode", archived.fpMode, now.fpMode);
    differ("buildType", archived.buildType, now.buildType);
}

void compareWithArchive(const HistoryManifest& song, const Versions& versions, const HistoryManifest& archived, LineageReport& out) {
    out.archivedVersions = archived.revisions.size();
    const std::set<std::uint64_t> removed(song.removedSequences.begin(), song.removedSequences.end());
    std::size_t found = 0;
    for (const auto& was : archived.revisions) {
        const auto it = versions.find(was.id);
        if (it != versions.end()) {
            ++found;
            compareVersion(was, *it->second, out);
        } else if (removed.count(was.sequence)) {
            ++out.removedSince;
        } else {
            ++out.differenceCount;
            if (out.differences.size() < kMaxListedLineageDifferences)
                out.differences.push_back({was.id, was.sequence, "version", was.score, std::string()});
        }
    }
    out.addedSince = song.revisions.size() - found;
    if (found == 0) out.archiveProblem = "the archive holds no version of this song: it is the archive of another song";
    out.archive = out.differenceCount == 0 && out.archiveProblem.empty() ? ArchiveState::Verified : ArchiveState::Changed;
}

const char* nameOf(ArchiveState s) {
    switch (s) {
        case ArchiveState::NotChecked: return "not_checked";
        case ArchiveState::Verified: return "verified";
        case ArchiveState::Changed: return "changed";
    }
    return "not_checked";
}

Json count(std::size_t n) { return Json(static_cast<std::uint64_t>(n)); }

}  // namespace

LineageReport checkLineage(const HistoryManifest& song, const std::string& revision, const HistoryManifest* archived) {
    LineageReport out;
    const Versions versions = versionsOf(song);
    walkChain(song, versions, revision, out);
    if (archived) compareWithArchive(song, versions, *archived, out);
    if (!out.chainProblem.empty() || out.archive == ArchiveState::Changed) out.state = LineageState::Changed;
    return out;
}

std::string lineageReason(const LineageReport& r) {
    if (!r.chainProblem.empty()) return r.chainProblem;
    if (!r.archiveProblem.empty()) return r.archiveProblem;
    if (!r.differences.empty()) {
        const auto& d = r.differences.front();
        const std::string which = "version " + std::to_string(d.sequence);
        return d.value == "version" ? which + " of the archive is not in the song" : which + ": " + d.value + " differs from the archive";
    }
    if (r.archive == ArchiveState::Verified) return "every archived version is in the song unchanged";
    return "the song's own chain of versions is whole; no archive was given";
}

PlanSaver planSavedBy(WorkspaceService& service, const RevisionRecord& at) {
    PlanSaver saver{at, true};
    for (int step = 0; !saver.version.parents.empty(); ++step) {
        if (step >= 10000) {
            saver.complete = false;
            break;
        }
        auto parent = service.snapshotAt(saver.version.parents.front().str());
        if (!parent.ok()) {
            saver.complete = false;
            break;
        }
        if (parent->revision.planState != PlanState::Attached || parent->revision.planHash != at.planHash) break;
        saver.version = parent->revision;
    }
    return saver;
}

namespace {
// MG-2322 (research R4): the support record of the plan's recorded call from the workspace's own audit rows: the row
// the plan origin names and the earlier rows of its session with the same provider and model. No model metadata is
// stored per row, so the record says hints "not recorded". A missing row or a read error leaves it unset (old route).
std::optional<Json> supportOf(WorkspaceService& service, std::int64_t auditId) {
    auto rd = service.store().read();
    if (!rd.ok()) return std::nullopt;
    auto row = rd.value()->providerAudit(auditId);
    if (!row.ok() || !row.value()) return std::nullopt;
    const ProviderAuditRecord& origin = *row.value();
    auto session = rd.value()->providerAuditForSession(origin.sessionLabel);
    if (!session.ok()) return std::nullopt;
    std::vector<ai::SupportObservation> obs;
    for (const auto& r : session.value()) {
        if (r.seq > auditId || r.providerName != origin.providerName || r.model != origin.model) continue;
        ai::SupportObservation o;
        o.mock = r.mock;
        o.completed = r.outcome == AuditOutcome::Completed;
        o.toolsOffered = !r.tools.empty();
        o.endedWithToolCall = r.stopReason == "tool_use";
        o.structureRequested = r.tools.empty() && !r.schemaHash.empty() && r.schemaHash != ai::noStructureSchemaHash();
        o.modelReported = !r.model.empty();
        o.servedModel = r.model;
        o.requestedModel = r.model;
        obs.push_back(std::move(o));
    }
    const ai::ProviderKind kind = ai::providerKindFromName(origin.providerKind).value_or(ai::ProviderKind::Offline);
    return ai::modelSupportToJson(
        ai::modelSupportRecord(origin.providerName, kind, origin.model, ai::adapterCapabilitiesFor(kind, false), {}, false, obs));
}
}  // namespace

std::optional<exporter::RecordedPlan> recordedPlanOf(WorkspaceService& service, const Snapshot& version) {
    const PlanView plan = planViewOf(version.envelope);
    if (plan.state != PlanState::Attached || plan.planText.empty()) return std::nullopt;
    exporter::RecordedPlan out;
    out.planSha256 = sha256Hex(withoutPrivateLine(plan.planText));
    auto meta = service.revisionMetadata(planSavedBy(service, version.revision).version.id.str());
    if (meta.ok() && meta->planOrigin) {
        out.model = meta->planOrigin->model;
        out.auditId = meta->planOrigin->auditId;
        if (out.auditId) out.support = supportOf(service, *out.auditId);  // MG-2322
    } else if (meta.ok() && meta->provider) {
        out.model = meta->provider->model;
    }
    return out;
}

Json lineageReportJson(const LineageReport& r) {
    Json j = Json::object();
    j["state"] = r.state == LineageState::Verified ? "verified" : "changed";
    j["reason"] = lineageReason(r);
    Json chain = Json::object();
    chain["versions"] = count(r.chainVersions);
    chain["complete"] = r.chainComplete;
    if (!r.chainProblem.empty()) chain["problem"] = r.chainProblem;
    j["chain"] = chain;
    Json archive = Json::object();
    archive["state"] = nameOf(r.archive);
    if (r.archive != ArchiveState::NotChecked) {
        archive["versions"] = count(r.archivedVersions);
        archive["added_since"] = count(r.addedSince);
        archive["removed_since"] = count(r.removedSince);
    }
    j["archive"] = archive;
    j["difference_count"] = count(r.differenceCount);
    Json differences = Json::array();
    for (const auto& d : r.differences) {
        Json e = Json::object();
        e["revision"] = d.revision;
        e["sequence"] = Json(d.sequence);
        e["value"] = d.value;
        e["archived"] = d.archived;
        e["now"] = d.now;
        differences.push(e);
    }
    j["differences"] = differences;
    Json builds = Json::array();
    for (const auto& b : r.builds) {
        Json e = Json::object();
        e["compiler"] = b.compiler;
        e["fpMode"] = b.fpMode;
        e["buildType"] = b.buildType;
        e["engineVersion"] = b.engineVersion;
        e["versions"] = count(b.versions);
        builds.push(e);
    }
    j["builds"] = builds;
    return j;
}

}  // namespace mg::ws
