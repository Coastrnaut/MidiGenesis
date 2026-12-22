// Receipt landing and restore (MG-2448). See include/midigenesis/workspace/receipt_landing.h.
#include "midigenesis/workspace/receipt_landing.h"

#include <utility>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/request_journal.h"

namespace mg::ws {

namespace {

constexpr std::size_t kMaxWalk = 100000;

struct Loaded {
    AttemptRecord attempt;
    TaskRecord task;
    std::optional<CandidateRecord> candidate;
    std::string outcome;
};

Result<Loaded> load(WorkspaceStore& store, const AttemptId& id) {
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    auto& r = *rd.value();
    auto a = r.attempt(id);
    if (!a.ok()) return a.error();
    if (!a.value()) return Result<Loaded>::fail("ws.landing.not_found", "no request " + id.str());
    auto t = r.task(a.value()->task);
    if (!t.ok()) return t.error();
    if (!t.value()) return Result<Loaded>::fail("ws.landing.not_found", "no task " + a.value()->task.str());
    auto c = r.candidateForAttempt(id);
    if (!c.ok()) return c.error();
    auto e = r.journalEntry(id);
    if (!e.ok()) return e.error();
    if (c.value() && c.value()->baseRevision != t.value()->baseRevision)
        return Result<Loaded>::fail("ws.landing.base_mismatch", "the stored candidate was proposed against version " + c.value()->baseRevision.str() +
                                                                    ", not its task's base " + t.value()->baseRevision.str());
    Loaded out{*a.value(), *t.value(), c.value(), std::string(outcomeName(classifyOutcome(*a.value(), e.value(), c.value().has_value())))};
    return out;
}

// The proposed version named by a candidate's mg.candidate/1 document, every component hash verified.
Result<std::pair<RevisionEnvelope, std::string>> proposedOf(WorkspaceStore& store, const CandidateRecord& c) {
    using R = Result<std::pair<RevisionEnvelope, std::string>>;
    auto rd = store.read();
    if (!rd.ok()) return rd.error();
    const BlobStore& blobs = rd.value()->blobs();
    auto doc = blobs.get(c.resultHash, BlobKind::Candidate);
    if (!doc.ok()) return doc.error();
    auto j = Json::parse(doc.value());
    if (!j.ok() || j.value()["schema"].asString() != "mg.candidate/1") return R::fail("ws.envelope.corrupt", "candidate document is malformed");
    const std::string envHash = j.value()["envelope"].asString();
    auto bytes = blobs.get(envHash, BlobKind::Envelope);
    if (!bytes.ok()) return bytes.error();
    auto env = decodeEnvelope(bytes.value(), [&](const std::string& h) -> std::optional<std::string> {
        auto g = blobs.get(h);
        if (g.ok()) return g.value();
        return std::nullopt;
    });
    if (!env.ok()) return env.error();
    if (envelopeHash(env.value()) != envHash) return R::fail("ws.envelope.corrupt", "the proposed version does not match its hash");
    return std::make_pair(std::move(env).take(), envHash);
}

}  // namespace

std::string_view landingStateName(LandingState s) {
    switch (s) {
        case LandingState::Landed: return "landed";
        case LandingState::ReceivedNotLanded: return "received_not_landed";
        case LandingState::NotLandedUnchanged: return "not_landed_unchanged";
        case LandingState::NotLandedChanged: return "not_landed_changed";
    }
    return "not_landed_changed";
}

std::string EditLanding::text() const {
    std::string t;
    switch (state) {
        case LandingState::Landed: t = "The edit landed as version " + landedRevision->str() + " (its notes are in the song's history)."; break;
        case LandingState::ReceivedNotLanded: t = "The result was received and stored; it has not been applied (it waits for your decision or was declined)."; break;
        case LandingState::NotLandedUnchanged: t = "The edit did not land; the song's notes are unchanged since version " + baseRevision.str() + "."; break;
        case LandingState::NotLandedChanged: t = "The edit did not land; the song's notes changed since version " + baseRevision.str() + " by other edits."; break;
    }
    if (!baseIsAncestor) t += " Version " + baseRevision.str() + " is not on this branch's line from its head.";
    return t;
}

Result<EditLanding> editLanding(WorkspaceService& song, const AttemptId& attempt, std::string_view branch) {
    auto l = load(song.store(), attempt);
    if (!l.ok()) return l.error();
    const Loaded& ld = l.value();
    auto head = song.snapshot(branch);
    if (!head.ok()) return head.error();
    auto rd = song.store().read();
    if (!rd.ok()) return rd.error();
    auto base = rd.value()->revision(ld.task.baseRevision);
    if (!base.ok()) return base.error();
    if (!base.value()) return Result<EditLanding>::fail("ws.landing.not_found", "no version " + ld.task.baseRevision.str());
    if (base.value()->branch != head.value().branch.id)
        return Result<EditLanding>::fail("ws.landing.branch", "the request was based on another branch than " + std::string(branch));
    EditLanding out;
    out.attempt = attempt;
    out.task = ld.task.id;
    out.branch = head.value().branch.name;
    out.requestOutcome = ld.outcome;
    out.baseRevision = base.value()->id;
    out.baseScoreHash = base.value()->scoreHash;
    out.headRevision = head.value().revision.id;
    out.headScoreHash = head.value().revision.scoreHash;
    out.scoreUnchanged = out.headScoreHash == out.baseScoreHash;
    if (ld.candidate) {
        out.candidate = ld.candidate->id;
        auto p = proposedOf(song.store(), *ld.candidate);
        if (!p.ok()) return p.error();
        auto enc = encodeEnvelope(p.value().first);
        if (!enc.ok()) return enc.error();
        out.proposedScoreHash = enc.value().score.hash;
    }
    // First-parent line from the head back to the base (exclusive): the newest version with the proposed notes.
    std::optional<RevisionRecord> cur = head.value().revision;
    bool reached = false;
    for (std::size_t n = 0; cur && n < kMaxWalk; ++n) {
        if (cur->id == out.baseRevision) {
            reached = true;
            break;
        }
        if (out.candidate && !out.landedRevision && cur->scoreHash == out.proposedScoreHash) out.landedRevision = cur->id;
        if (cur->parents.empty()) break;
        auto next = rd.value()->revision(cur->parents[0]);
        if (!next.ok()) return next.error();
        cur = next.value();
    }
    out.baseIsAncestor = reached;
    if (out.landedRevision) out.state = LandingState::Landed;
    else if (out.candidate) out.state = LandingState::ReceivedNotLanded;
    else if (out.scoreUnchanged) out.state = LandingState::NotLandedUnchanged;
    else out.state = LandingState::NotLandedChanged;
    return out;
}

Result<RestoredReceipt> restoreReceipt(WorkspaceService& song, const AttemptId& attempt) {
    auto l = load(song.store(), attempt);
    if (!l.ok()) return l.error();
    RestoredReceipt out;
    if (!l.value().candidate) return out;
    const CandidateRecord& c = *l.value().candidate;
    auto p = proposedOf(song.store(), c);
    if (!p.ok()) return p.error();
    out.count = 1;
    out.candidate = c;
    out.proposed = std::move(p.value().first);
    out.proposedHash = p.value().second;
    auto orig = song.snapshotAt(c.baseRevision.str());
    if (!orig.ok()) return orig.error();
    if (orig.value().revision.id != c.baseRevision || envelopeHash(orig.value().envelope) != orig.value().revision.envelopeHash)
        return Result<RestoredReceipt>::fail("ws.landing.original", "the Original version does not match its stored hash");
    out.original = orig.value().revision.id;
    out.originalHash = orig.value().revision.envelopeHash;
    return out;
}

}  // namespace mg::ws
