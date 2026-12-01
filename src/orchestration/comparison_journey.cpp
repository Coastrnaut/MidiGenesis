// Comparison journey fingerprint (MG-511). Contract: specs/511-mg-511-comparison-journey/contracts/comparison-journey.md.
#include "midigenesis/orchestration/comparison_journey.h"

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/candidate_annotations.h"
#include "midigenesis/orchestration/candidate_branch.h"
#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/preference_feedback.h"
#include "midigenesis/orchestration/revision_request.h"

namespace mg::orch {

Result<JourneyFingerprint> captureJourney(ws::WorkspaceService& service, const ws::TaskId& task, const std::optional<ws::SessionId>& session,
                                          const std::vector<std::pair<std::string, std::string>>& viewKeys) {
    JourneyFingerprint f;
    // File stores allow one open transaction per handle: every read snapshot below is short and never held across a
    // service call (which opens its own).
    auto list = listCandidates(service, task);
    if (!list.ok()) return list.error();
    for (const auto& c : list.value()) {
        std::string recordBytes, patchBytes;
        {
            auto rd = service.store().read();
            if (!rd.ok()) return rd.error();
            auto rec = rd.value()->blobs().get(c.recordHash, ws::BlobKind::Candidate);
            if (!rec.ok()) return rec.error();
            auto patch = rd.value()->blobs().get(c.record.patchHash, ws::BlobKind::Patch);
            if (!patch.ok()) return patch.error();
            recordBytes = std::move(rec).take();
            patchBytes = std::move(patch).take();
        }
        std::string version = "<gone>";
        if (auto snap = service.snapshotAt(c.record.candidateRevision.str()); snap.ok()) version = snap->revision.envelopeHash;
        const bool verified = loadCandidate(service, c.recordHash).ok();
        f.candidates[c.recordHash] = "record=" + sha256Hex(recordBytes) + "|patch=" + sha256Hex(patchBytes) + "|version=" + version +
                                     (verified ? "|verified" : "|unverified");
        auto d = candidateDisposition(service, c.record.candidateRevision);
        if (!d.ok()) return d.error();
        f.rejections[c.record.candidateRevision.str()] = std::string(d->rejected ? "rejected" : "open") + "|" + std::to_string(d->history.size());
        auto hist = annotationHistory(service, c.recordHash);
        if (!hist.ok()) return hist.error();
        std::string a;
        for (const auto& v : hist.value()) {
            a += std::to_string(v.version) + ":" + v.content.note + "|" + (v.content.favorite ? "fav" : "-") + "|";
            for (const auto& t : v.content.tags) a += t + ",";
            a += "|" + std::to_string(v.at.ms) + ";";
        }
        f.annotations[c.recordHash] = a;
    }

    {
        auto rd = service.store().read();
        if (!rd.ok()) return rd.error();
        auto ds = rd.value()->decisions(100000);
        if (!ds.ok()) return ds.error();
        for (auto it = ds->rbegin(); it != ds->rend(); ++it)
            f.decisions.push_back(std::string(ws::decisionKindName(it->kind)) + "|" + it->baseRevision.str() + "|" +
                                  (it->resultRevision ? it->resultRevision->str() : "") + "|" + it->actor + "|" + it->rationale);
        if (session) {
            auto at = rd.value()->attemptsForSession(*session);
            if (!at.ok()) return at.error();
            f.attempts = at->size();
        }
    }

    auto bs = service.branches();
    if (!bs.ok()) return bs.error();
    for (const auto& b : bs.value()) {
        f.branches.push_back(b.id.str() + "|" + b.name + "|" + std::string(ws::branchKindName(b.kind)) + "|" + (b.head ? b.head->str() : "") + "|" +
                             (b.forkedFrom ? b.forkedFrom->str() : "") + "|" + (b.archived ? "1" : "0"));
        auto o = alternativeOrigin(service, b.id.str());
        if (!o.ok()) return o.error();
        if (o.value()) f.origins.push_back(b.name + "|" + (*o.value()).candidate.str() + "|" + (*o.value()).candidateHash + "|" +
                                           ((*o.value()).verified ? "verified" : "unverified"));
    }
    auto main = service.snapshot("main");
    if (!main.ok()) return main.error();
    f.mainToken = main->token.str();

    auto prefs = activePreferences(service, task);
    if (!prefs.ok()) return prefs.error();
    for (const auto& p : prefs.value())
        f.preferences.push_back(p.first + "|" + p.second + "|" + std::string(preferenceChoiceName(p.choice)) + "|" + p.reason + "|" +
                                std::to_string(p.at.ms));
    auto resets = preferenceResets(service, task);
    if (!resets.ok()) return resets.error();
    f.preferenceResets = resets->size();

    auto revs = revisionRequests(service, task);
    if (!revs.ok()) return revs.error();
    for (const auto& v : revs.value())
        f.revisions.push_back(v.id + "|" + std::string(revisionStateName(v.state)) + "|" + v.child + "|" + v.payloadHash);

    for (const auto& [scope, key] : viewKeys) {
        auto v = service.viewPreference(scope, key);
        if (!v.ok()) return v.error();
        f.views[scope + "/" + key] = v.value() ? *v.value() : std::string("<none>");
    }
    return f;
}

std::vector<std::string> journeyDifferences(const JourneyFingerprint& a, const JourneyFingerprint& b) {
    std::vector<std::string> out;
    for (const auto& [k, v] : a.candidates) {
        auto it = b.candidates.find(k);
        if (it == b.candidates.end() || it->second != v) out.push_back("candidates[" + k + "]");
    }
    for (const auto& [k, v] : b.candidates)
        if (!a.candidates.count(k)) out.push_back("candidates[" + k + "]");
    if (a.decisions != b.decisions) out.push_back("decisions");
    if (a.branches != b.branches) out.push_back("branches");
    if (a.mainToken != b.mainToken) out.push_back("mainToken");
    if (a.annotations != b.annotations) out.push_back("annotations");
    if (a.preferences != b.preferences) out.push_back("preferences");
    if (a.preferenceResets != b.preferenceResets) out.push_back("preferenceResets");
    if (a.revisions != b.revisions) out.push_back("revisions");
    if (a.rejections != b.rejections) out.push_back("rejections");
    if (a.origins != b.origins) out.push_back("origins");
    if (a.views != b.views) out.push_back("views");
    if (a.attempts != b.attempts) out.push_back("attempts");
    return out;
}

}  // namespace mg::orch
