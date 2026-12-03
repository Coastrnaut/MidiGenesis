// Qt-free candidate promotion check (MG-388): links only mg_core and runs in every preset including core-only.
// An assistant (`bass`, provider local-qwen / qwen3) saves candidates with the shared saveCandidate path. Promoting one to
// a named alternative creates exactly one branch whose head is the very candidate version, names it, records one promote
// decision and one candidate.promoted record; the captured world (every other branch head token, history and undo
// target, the named versions apart from the new one, stored content count and bytes) is unchanged and the candidate's
// hash is identical. Staging against main writes nothing; accepting adds one version whose parents are the old head and
// the candidate, with a promote decision; a moved main, a locked note and a contained candidate are refused. Every
// refusal (person's own version, wrong hash, unknown version, record mismatch, taken names, assistant caller, read-only)
// writes nothing.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg::ws;

mg::Composition song() {
    mg::Composition c;
    c.title = "Promote";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    t.program = 33;
    for (int i = 0; i < 8; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * 480;
        n.duration = 240;
        n.pitch = 40 + i;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

mg::Result<CommitResult> edit(WorkspaceService& s, const std::string& branch, const std::function<void(mg::Composition&)>& f,
                              ChangeKind kind = ChangeKind::ManualEdit) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return snap.error();
    mg::Composition c = snap->envelope.score;
    f(c);
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = snap->token.str();
    r.proposed = envelopeFromScore(c, snap->envelope.constraints).value();
    r.kind = kind;
    r.reason = "edit";
    return s.commit(r, Actor::user());
}

bool operator==(const BlobStats& a, const BlobStats& b) { return a.blobs == b.blobs && a.bytes == b.bytes; }

struct World {
    std::map<std::string, std::string> heads, undo;
    std::map<std::string, std::vector<std::string>> history;
    std::vector<std::string> names;
    BlobStats blobs;
    std::size_t decisions = 0;
    bool operator==(const World&) const = default;
};

World capture(WorkspaceService& s, MemoryWorkspaceStore& store) {
    World w;
    for (const auto& b : s.branches().value()) {
        w.heads[b.name] = s.snapshot(b.name)->token.str();
        for (const auto& h : s.history(b.name, 1000).value()) w.history[b.name].push_back(h.record.id.str());
        auto st = s.undoState(b.name).value();
        w.undo[b.name] = st.undoTarget ? st.undoTarget->str() : "";
    }
    for (const auto& n : s.namedVersions().value()) w.names.push_back(n.name + "=" + n.revision.str());
    auto rd = store.read();
    w.blobs = rd.value()->blobs().stats();
    w.decisions = rd.value()->decisions(100000).value().size();
    return w;
}

// The world without the given new branch and name (what must be unchanged after a promotion).
World without(World w, const std::string& branch, const std::string& name) {
    w.heads.erase(branch);
    w.undo.erase(branch);
    w.history.erase(branch);
    std::erase_if(w.names, [&](const std::string& n) { return n.rfind(name + "=", 0) == 0; });
    return w;
}

int run() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "Promote");
    CHECK(svc.ok());
    auto& s = svc.value();
    CHECK(edit(s, "main", [](mg::Composition& c) { c = song(); }).ok());
    CHECK(edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[1].pitch += 1; }).ok());
    const auto base = s.snapshot("main").value();
    // The assistant's candidate: changes notes 5 and 6, saved through the shared candidate path.
    mg::Composition cand = base.envelope.score;
    cand.tracks[0].notes[5].pitch += 7;
    cand.tracks[0].notes[6].velocity = 60;
    const ProviderRef qwen{"local-qwen", "qwen3"};
    auto saved = saveCandidate(s, base, "candidate/bass", envelopeFromScore(cand).value(), "bass", "darker bass", "notes 5-6", qwen);
    CHECK(saved.ok());
    const std::string candHash = saved->hash;
    // A person's edit on main after the candidate was prepared (touches note 0 only).
    CHECK(edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[0].pitch += 2; }).ok());

    auto listed = listCandidateVersions(s);
    CHECK(listed.ok() && listed->size() == 1 && listed->front().revision == saved->revision && listed->front().role == "bass" &&
          listed->front().provider == qwen && listed->front().hash == candHash);

    // ---- refusals: nothing written ----
    World before = capture(s, store);
    PromotionRequest bad{saved->revision.str(), candHash, "Darker bass", "", "keep", std::nullopt};
    {
        PromotionRequest r = bad;
        r.candidateHash = std::string(64, 'a');
        CHECK(CODE(s.promoteCandidate(r, Actor::user()), "ws.promote.hash"));
        r = bad;
        r.candidate = base.revision.id.str();  // the person's own version
        r.candidateHash = base.revision.envelopeHash;
        CHECK(CODE(s.promoteCandidate(r, Actor::user()), "ws.promote.candidate"));
        r = bad;
        r.candidate = "rev_" + std::string(36, '0');
        CHECK(!s.promoteCandidate(r, Actor::user()).ok());
        r = bad;
        r.alternativeName = "MAIN";  // taken ignoring case
        CHECK(CODE(s.promoteCandidate(r, Actor::user()), "ws.service.name"));
        CHECK(s.nameVersion(base.revision.id.str(), "Taken", Actor::user()).ok());
        before = capture(s, store);
        r = bad;
        r.versionName = "taken";
        CHECK(CODE(s.promoteCandidate(r, Actor::user()), "ws.version.exists"));
        CHECK(CODE(s.promoteCandidate(bad, Actor::agent("bass")), "ws.service.not_permitted"));
        // A record blob that names another version.
        auto tx = store.write();
        CHECK(tx.ok());
        mg::Json rec = mg::Json::object();
        rec["candidateRevision"] = mg::Json(base.revision.id.str());
        rec["candidateHash"] = mg::Json(candHash);
        auto put = tx.value()->writeBlobs().put(BlobKind::Candidate, rec.dump());
        CHECK(put.ok() && tx.value()->commit().ok());
        before = capture(s, store);
        r = bad;
        r.recordHash = put->ref.hash;
        CHECK(CODE(s.promoteCandidate(r, Actor::user()), "ws.promote.record"));
        r.recordHash = std::string(64, 'b');
        CHECK(CODE(s.promoteCandidate(r, Actor::user()), "ws.promote.record"));
        store.setReadOnly(true);
        CHECK(CODE(s.promoteCandidate(bad, Actor::user()), "ws.service.read_only"));
        store.setReadOnly(false);
        CHECK(capture(s, store) == before);
    }

    // ---- named alternative ----
    // A matching record (as MG-363 stores) is accepted.
    auto tx = store.write();
    CHECK(tx.ok());
    mg::Json rec = mg::Json::object();
    rec["candidateRevision"] = mg::Json(saved->revision.str());
    rec["candidateHash"] = mg::Json(candHash);
    auto recPut = tx.value()->writeBlobs().put(BlobKind::Candidate, rec.dump());
    CHECK(recPut.ok() && tx.value()->commit().ok());
    before = capture(s, store);
    PromotionRequest req{saved->revision.str(), candHash, "Darker bass", "Darker bass take", "keep this idea", recPut->ref.hash};
    auto promoted = s.promoteCandidate(req, Actor::user());
    if (!promoted.ok()) std::fprintf(stderr, "%s\n", promoted.error().message.c_str());
    CHECK(promoted.ok());
    CHECK(promoted->branch.kind == BranchKind::Alternative && promoted->branch.head == saved->revision &&
          promoted->branch.forkedFrom == saved->revision && promoted->candidateHash == candHash);
    World after = capture(s, store);
    World expect = before;
    expect.decisions += 1;
    CHECK(without(after, "Darker bass", "Darker bass take") == expect);  // every other branch, name and content unchanged
    CHECK(s.snapshot("Darker bass")->revision.envelopeHash == candHash);
    CHECK(s.snapshotAt(saved->revision.str())->token.contentHash == candHash);  // candidate hash retained
    CHECK(promoted->name && promoted->name->revision == saved->revision);
    CHECK(s.findVersionName("darker bass take")->revision == saved->revision);
    {
        auto rd = store.read();
        auto decs = rd.value()->decisions(10).value();
        CHECK(decs.front().kind == DecisionKind::Promote && decs.front().resultRevision == saved->revision &&
              decs.front().baseRevision == base.revision.id);
        auto evs = rd.value()->eventsFor(saved->revision.str()).value();
        int records = 0;
        for (const auto& e : evs)
            if (e.kind == kCandidatePromotedEvent) {
                ++records;
                auto p = mg::Json::parse(e.payload);
                CHECK(p.ok() && p.value()["candidate_hash"].asString() == candHash && p.value()["record"].asString() == recPut->ref.hash &&
                      p.value()["mode"].asString() == "alternative");
            }
        CHECK(records == 1);
    }
    CHECK(s.verifyGraph(true).value().ok());
    // Re-opened service on the same store: everything still there.
    auto reopened = WorkspaceService::open(store);
    CHECK(reopened.ok() && reopened->snapshot("Darker bass")->revision.envelopeHash == candHash);

    // ---- staged patch ----
    before = capture(s, store);
    auto staged = stagePromotion(s, "main", saved->revision.str(), candHash);
    if (!staged.ok()) std::fprintf(stderr, "%s\n", staged.error().message.c_str());
    CHECK(staged.ok() && staged->merge.clean() && staged->candidateHash == candHash && staged->author == "agent:bass");
    CHECK(capture(s, store) == before);  // staging writes nothing; main untouched
    CHECK(CODE(stagePromotion(s, "main", saved->revision.str(), std::string(64, 'c')), "ws.promote.hash"));
    auto person = DocumentBridge::attach(s, "main");
    CHECK(person.ok());
    const auto oldHead = s.snapshot("main")->revision.id;
    auto accepted = commitPromotion(person.value(), staged.value(), "take the darker bass");
    if (!accepted.ok()) std::fprintf(stderr, "%s\n", accepted.error().message.c_str());
    CHECK(accepted.ok());
    {
        auto head = s.snapshot("main").value();
        CHECK(head.revision.id == accepted->revision);
        CHECK(head.revision.parents.size() == 2 && head.revision.parents[0] == oldHead && head.revision.parents[1] == saved->revision);
        CHECK(head.envelope.score.tracks[0].notes[5].pitch == cand.tracks[0].notes[5].pitch);  // candidate change taken
        CHECK(head.envelope.score.tracks[0].notes[0].pitch == base.envelope.score.tracks[0].notes[0].pitch + 2);  // main edit kept
        auto rd = store.read();
        auto d = rd.value()->decisions(1).value().front();
        CHECK(d.kind == DecisionKind::Promote && d.resultRevision == accepted->revision && d.rationale.find(candHash) != std::string::npos);
        CHECK(s.snapshotAt(saved->revision.str())->token.contentHash == candHash);
    }
    // Already contained now.
    CHECK(CODE(stagePromotion(s, "main", saved->revision.str(), candHash), "ws.merge.nothing"));

    // ---- stale and locked ----
    const auto base2 = s.snapshot("main").value();
    mg::Composition cand2 = base2.envelope.score;
    cand2.tracks[0].notes[3].pitch += 5;
    auto saved2 = saveCandidate(s, base2, "candidate/bass", envelopeFromScore(cand2).value(), "bass", "note 3", "", qwen);
    CHECK(saved2.ok());
    auto staged2 = stagePromotion(s, "main", saved2->revision.str(), saved2->hash);
    CHECK(staged2.ok() && staged2->merge.clean());
    auto person2 = DocumentBridge::attach(s, "main");
    CHECK(person2.ok());
    CHECK(edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[7].pitch += 1; }).ok());  // main moves
    before = capture(s, store);
    CHECK(CODE(commitPromotion(person2.value(), staged2.value(), "late"), "ws.service.stale"));
    CHECK(capture(s, store) == before);
    // Lock note 3 on main: the staged candidate now conflicts and cannot be accepted.
    CHECK(edit(s, "main", [](mg::Composition& c) { c.tracks[0].notes[3].locked = true; }, ChangeKind::LockChange).ok());
    auto staged3 = stagePromotion(s, "main", saved2->revision.str(), saved2->hash);
    CHECK(staged3.ok() && !staged3->merge.clean());
    auto person3 = DocumentBridge::attach(s, "main");
    CHECK(person3.ok());
    before = capture(s, store);
    CHECK(CODE(commitPromotion(person3.value(), staged3.value(), "locked"), "ws.merge.conflicts"));
    CHECK(capture(s, store) == before);
    CHECK(s.verifyGraph(true).value().ok());
    std::printf("promotion: alternative (world unchanged, hash retained), staged accept with two parents, 9 refusals write nothing\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(workspace_candidate_promotion_core_check) {
    if (run() != 0) return 1;
    std::printf("workspace_candidate_promotion_check: OK\n");
    return 0;
}
