// Qt-free MG-2481 check (specs/2481-mg-2481-extends-mg-388-candidate-promotion): promotion preview states and note
// delta, and the note lineage of a promoted alternative. An assistant (`bass`) saves a candidate that raises note 5,
// softens note 6, removes note 7 and adds one note; the person may then promote it with MG-388's promoteCandidate.
// Modes:
//   preview          AC-1: ready with exactly the 4 note changes and their values, target head named, stale, not a
//                    candidate, name taken, already promoted (after the person's promotion); unknown version refused;
//                    previews store nothing.
//   preview-planted  the same oracle against MG-388's view (hash check only, no delta) must fail.
//   lineage          AC-2: after promotion and one later edit of note 5 on the alternative, every head note's origin
//                    equals the oracle, the removed note is listed, main is refused; nothing stored.
//   lineage-planted  the same oracle with every note credited to the candidate must fail.
#include "mg_test_main.h"
#include <cstdio>
#include <exception>
#include <functional>
#include <map>
#include <string>

#include "midigenesis/workspace/promotion_view.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;

mg::Composition song() {
    mg::Composition c;
    c.title = "Promote view";
    mg::Track t;
    t.id = c.allocateId();
    t.name = "Bass";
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

mg::Result<CommitResult> edit(WorkspaceService& s, const std::string& branch, const std::function<void(mg::Composition&)>& f) {
    auto snap = s.snapshot(branch);
    if (!snap.ok()) return snap.error();
    mg::Composition c = snap.value().envelope.score;
    f(c);
    ChangeRequest r;
    r.branch = branch;
    r.baseToken = snap.value().token.str();
    r.proposed = envelopeFromScore(c, snap.value().envelope.constraints).value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "edit";
    return s.commit(r, Actor::user());
}

std::size_t events(WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

struct Fixture {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    Snapshot base;
    SavedCandidate cand;
    mg::StableId n5 = 0, n6 = 0, n7 = 0, added = 0;
};

int build(Fixture& f) {
    f.svc.emplace(WorkspaceService::create(f.store, "Promote view").take());
    CHECK(edit(*f.svc, "main", [](mg::Composition& c) { c = song(); }).ok());
    f.base = f.svc->snapshot("main").take();
    mg::Composition c = f.base.envelope.score;
    auto& notes = c.tracks[0].notes;
    f.n5 = notes[5].id;
    f.n6 = notes[6].id;
    f.n7 = notes[7].id;
    notes[5].pitch += 7;
    notes[6].velocity = 60;
    notes.erase(notes.begin() + 7);
    mg::Note n;
    n.id = c.allocateId();
    n.start = 8 * 480;
    n.duration = 240;
    n.pitch = 52;
    notes.push_back(n);
    f.added = n.id;
    c.tracks[0].name = "Bass low";  // one non-note change
    auto saved = saveCandidate(*f.svc, f.base, "candidate/bass", envelopeFromScore(c).take(), "bass", "darker bass", "notes 5-8");
    CHECK(saved.ok());
    f.cand = saved.value();
    return 0;
}

PromotionRequest request(const Fixture& f, std::string name = "Darker") { return {f.cand.revision.str(), f.cand.hash, std::move(name), "", "keep", std::nullopt}; }

using PreviewFn = std::function<mg::Result<PromotionPreview>(WorkspaceService&, const PromotionRequest&, const std::optional<std::string>&)>;
// Planted fault: MG-388's view - the hash check only (ready or refused), no delta, no other states.
mg::Result<PromotionPreview> hashOnly(WorkspaceService& s, const PromotionRequest& r, const std::optional<std::string>& target) {
    auto snap = s.snapshotAt(r.candidate);
    if (!snap.ok()) return snap.error();
    PromotionPreview p;
    p.candidate = snap.value().revision.id;
    p.candidateHash = snap.value().revision.envelopeHash;
    p.chosenHash = r.candidateHash;
    p.author = snap.value().revision.author;
    if (p.author.rfind("agent:", 0) == 0) p.role = p.author.substr(6);
    if (!snap.value().revision.parents.empty()) {
        auto base = s.snapshotAt(snap.value().revision.parents.front().str());
        if (!base.ok()) return base.error();
        p.base = base.value().revision.id;
        p.baseHash = base.value().revision.envelopeHash;
    }
    if (target) {
        auto th = s.snapshot(*target);
        if (!th.ok()) return th.error();
        p.targetBranch = *target;
        p.targetHead = th.value().revision.id;
    }
    p.state = snap.value().revision.envelopeHash == r.candidateHash ? PromotionState::Ready : PromotionState::Stale;
    return p;
}

const mg::ws::NoteChange* changeOf(const PromotionPreview& p, mg::StableId id) {
    for (const auto& c : p.notes)
        if (c.note == id) return &c;
    return nullptr;
}

int checkPreview(const PreviewFn& preview) {
    Fixture f;
    if (build(f) != 0) return 1;
    auto& s = *f.svc;
    const std::size_t e0 = events(f.store);
    auto ready = preview(s, request(f), std::string("main"));
    CHECK(ready.ok() && ready.value().state == PromotionState::Ready && ready.value().deltaCurrent);
    const auto& p = ready.value();
    CHECK(p.role == "bass" && p.base == f.base.revision.id && p.baseHash == f.base.revision.envelopeHash && p.candidateHash == f.cand.hash);
    CHECK(p.targetHead == f.base.revision.id);
    CHECK(p.notes.size() == 4 && p.count(DiffKind::Added) == 1 && p.count(DiffKind::Removed) == 1 && p.count(DiffKind::Modified) == 2);
    const auto* c5 = changeOf(p, f.n5);
    CHECK(c5 && c5->before && c5->after && c5->before->pitch == 45 && c5->after->pitch == 52);
    const auto* c6 = changeOf(p, f.n6);
    CHECK(c6 && c6->after && c6->after->velocity == 60 && (c6->fields == std::vector<std::string>{"velocity"}));
    CHECK(changeOf(p, f.n7) && changeOf(p, f.n7)->kind == DiffKind::Removed && changeOf(p, f.added)->kind == DiffKind::Added);
    CHECK(p.otherChanges == 1 && p.text().find("1 added, 1 removed, 2 modified, 0 moved notes; 1 other changes") != std::string::npos);
    auto r = request(f);
    r.candidateHash = std::string(64, 'a');
    auto stale = preview(s, r, std::nullopt);
    CHECK(stale.ok() && stale.value().state == PromotionState::Stale && !stale.value().deltaCurrent && stale.value().notes.size() == 4);
    r = request(f);
    r.candidate = f.base.revision.id.str();
    r.candidateHash = f.base.revision.envelopeHash;
    CHECK(preview(s, r, std::nullopt).value().state == PromotionState::NotCandidate);
    CHECK(preview(s, request(f, "MAIN"), std::nullopt).value().state == PromotionState::NameTaken);
    r = request(f);
    r.candidate = "rev_" + std::string(36, '0');
    CHECK(!preview(s, r, std::nullopt).ok());
    CHECK(events(f.store) == e0);  // previews store nothing
    // The person promotes (MG-388, explicit act); the preview then says already promoted.
    auto done = s.promoteCandidate(request(f), Actor::user());
    CHECK(done.ok());
    auto again = preview(s, request(f, "Other"), std::nullopt);
    CHECK(again.ok() && again.value().state == PromotionState::AlreadyPromoted && again.value().promotedTo == done.value().branch.id.str());
    return 0;
}

using LineageFn = std::function<mg::Result<PromotionLineage>(WorkspaceService&, std::string_view)>;
// Planted fault: what the hash alone can say - every note came with the promoted candidate.
mg::Result<PromotionLineage> allCandidate(WorkspaceService& s, std::string_view branch) {
    auto real = promotionLineage(s, branch);
    if (!real.ok()) return real.error();
    auto l = real.value();
    for (auto& e : l.entries) {
        e.origin = NoteOrigin::Candidate;
        e.revision = l.candidate;
    }
    l.removed.clear();
    return l;
}

int checkLineage(const LineageFn& lineage) {
    Fixture f;
    if (build(f) != 0) return 1;
    auto& s = *f.svc;
    auto done = s.promoteCandidate(request(f), Actor::user());
    CHECK(done.ok());
    auto later = edit(s, "Darker", [&](mg::Composition& c) {
        for (auto& n : c.tracks[0].notes)
            if (n.id == f.n5) n.pitch -= 1;
    });
    CHECK(later.ok());
    const std::size_t e0 = events(f.store);
    auto l = lineage(s, "Darker");
    CHECK(l.ok() && l.value().candidate == f.cand.revision && l.value().base == f.base.revision.id && l.value().head == later.value().revision);
    std::map<mg::StableId, const LineageEntry*> by;
    for (const auto& e : l.value().entries) by[e.note] = &e;
    CHECK(by.size() == 8);
    for (const auto& [id, e] : by) {
        if (id == f.n5) {
            CHECK(e->origin == NoteOrigin::Later && e->revision == later.value().revision && e->alsoCandidate);
        } else if (id == f.n6 || id == f.added) {
            CHECK(e->origin == NoteOrigin::Candidate && e->revision == f.cand.revision);
        } else {
            CHECK(e->origin == NoteOrigin::Base && e->revision == f.base.revision.id && e->fields.empty());
        }
    }
    CHECK((l.value().removed == std::vector<mg::StableId>{f.n7}));
    CHECK(!promotionLineage(s, "main").ok() && promotionLineage(s, "main").error().code == "ws.promote.lineage");
    CHECK(events(f.store) == e0);
    f.store.setReadOnly(true);
    CHECK(promotionLineage(s, "Darker").ok());
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(promotion_view_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        if (mode == "preview") {
            if (checkPreview(PreviewFn(&previewPromotion)) != 0) return 1;
            std::printf("promotion_view_check: OK preview (5 states, 4 note changes with values, nothing stored)\n");
            return 0;
        }
        if (mode == "lineage") {
            if (checkLineage(LineageFn(&promotionLineage)) != 0) return 1;
            std::printf("promotion_view_check: OK lineage (8 notes credited, 1 removed, later edit named)\n");
            return 0;
        }
        if (mode == "preview-planted" || mode == "lineage-planted") {
            std::fprintf(stderr, "planted run: the CHECK failure below is expected\n");
            const int rc = mode == "preview-planted" ? checkPreview(PreviewFn(&hashOnly)) : checkLineage(LineageFn(&allCandidate));
            CHECK(rc != 0);
            std::printf("promotion_view_check: OK planted (%s caught)\n", mode.c_str());
            return 0;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::fprintf(stderr, "usage: promotion_view_check preview|preview-planted|lineage|lineage-planted\n");
    return 2;
}
