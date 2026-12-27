// MG-2011 (backlog.cap_0436.ac01_refuse_promotion_disabled_rejected_o): a rejected candidate cannot be promoted. Qt-free, in
// memory. An assistant's candidate version (author agent:<role>, its own draft branch) is rejected with the MG-509 reject-and-
// retain record. Then: staging its promotion into main is refused with ws.promote.rejected before any merge is offered;
// accepting a promotion staged BEFORE the rejection is refused in the same save (whole promotion and one limited to bars);
// every refusal leaves main's token, every branch record, every event and every decision unchanged. Keeping the rejected
// candidate as a named alternative still works (MG-509) and leaves main unchanged. Reinstated, it promotes on the first try.
// Planted F1: the "refused and unchanged" check, run on the promotion of a never-rejected candidate (which succeeds), must
// report "rejected candidate promoted"; F2 is the stage-then-reject race above; F3 the reinstate path.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/candidate_rejection.h"
#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
constexpr Tick kBar = 1920;

Composition song() {
    Composition c;
    Track t;
    t.id = c.allocateId();
    t.name = "Bass";
    for (int b = 0; b < 8; ++b) {
        Note n;
        n.id = c.allocateId();
        n.start = b * kBar;
        n.duration = 480;
        n.pitch = 40;
        t.notes.push_back(n);
    }
    c.tracks.push_back(t);
    return c;
}

// An assistant candidate on its own draft branch: bars first+1 and second+1 changed (so a promotion limited to the first
// leaves part behind).
Result<ws::SavedCandidate> candidate(ws::WorkspaceService& s, int shift, int first, int second) {
    const auto head = s.snapshot("main");
    if (!head.ok()) return head.error();
    Composition c = head->envelope.score;
    c.tracks[0].notes[first].pitch += shift;
    c.tracks[0].notes[second].pitch += shift;
    return ws::saveCandidate(s, head.value(), "candidate/bass", ws::envelopeFromScore(c).value(), "bass_specialist", "bass idea");
}

struct World {
    std::string mainToken;
    std::vector<std::string> branches;
    std::size_t events = 0, decisions = 0;
    bool operator==(const World&) const = default;
};

World capture(ws::WorkspaceService& s, ws::MemoryWorkspaceStore& store) {
    World w;
    w.mainToken = s.snapshot("main")->token.str();
    for (const auto& b : s.branches().value())
        w.branches.push_back(b.id.str() + "|" + b.name + "|" + (b.head ? b.head->str() : "") + "|" + (b.archived ? "1" : "0"));
    auto rd = store.read();
    w.events = rd.value()->events(1000000).value().size();
    w.decisions = rd.value()->decisions(1000000).value().size();
    return w;
}

// The guard check: empty when `attempt` was refused with ws.promote.rejected and nothing changed.
template <typename T>
std::string refusedUnchanged(const Result<T>& attempt, const World& before, const World& after) {
    if (attempt.ok()) return "rejected candidate promoted";
    if (attempt.error().code != "ws.promote.rejected") return "refused with " + attempt.error().code + " instead of ws.promote.rejected";
    if (attempt.error().message.find("reinstate") == std::string::npos) return "the refusal does not say how to reinstate";
    if (!(before == after)) return "the refusal changed the workspace";
    return {};
}

int run() {
    ws::MemoryWorkspaceStore store;
    auto created = ws::WorkspaceService::create(store, "Rejected");
    CHECK(created.ok());
    auto& s = created.value();
    {
        auto person = ws::DocumentBridge::attach(s).take();
        CHECK(person.edit(song(), "seed").ok());
    }
    auto a = candidate(s, 3, 0, 5);
    CHECK(a.ok());
    {  // the person edits main afterwards (bar 8 only): promotions are real three-way merges
        auto person = ws::DocumentBridge::attach(s).take();
        Composition e = person.score();
        e.tracks[0].notes[7].pitch = 38;
        CHECK(person.edit(e, "later").ok());
    }
    ws::IdGenerator& ids = ws::processIdGenerator();
    const std::string aRev = a->revision.str();

    // Staged before the rejection: a whole promotion and one limited to bar 1 (leaves bar 6 behind).
    auto early = ws::stagePromotion(s, "main", aRev, a->hash);
    CHECK(early.ok() && early->merge.clean() && !early->merge.partial());
    ws::MergeScope bar1;
    bar1.begin = 0;
    bar1.end = kBar;
    auto earlyPart = ws::stagePromotion(s, "main", aRev, a->hash, bar1);
    CHECK(earlyPart.ok() && earlyPart->merge.clean() && earlyPart->merge.partial());

    auto rej = orch::rejectCandidate(s, ids, {aRev, a->hash}, "not this one", ws::Actor::user(), ws::UtcTime{1700000100000});
    CHECK(rej.ok() && rej->rejected);

    // ---- scenario 2: staging is refused before any merge is offered ----
    {
        const World before = capture(s, store);
        auto staged = ws::stagePromotion(s, "main", aRev, a->hash);
        const std::string p = refusedUnchanged(staged, before, capture(s, store));
        if (!p.empty()) std::fprintf(stderr, "stage: %s\n", p.c_str());
        CHECK(p.empty());
    }
    // ---- scenario 3 / F2: a promotion staged before the rejection cannot be accepted after it ----
    {
        auto person = ws::DocumentBridge::attach(s, "main").take();
        const World before = capture(s, store);
        auto accepted = ws::commitPromotion(person, early.value(), "take it");
        std::string p = refusedUnchanged(accepted, before, capture(s, store));
        if (!p.empty()) std::fprintf(stderr, "accept: %s\n", p.c_str());
        CHECK(p.empty());
        auto part = ws::commitPromotion(person, earlyPart.value(), "take bar 1");
        p = refusedUnchanged(part, before, capture(s, store));
        if (!p.empty()) std::fprintf(stderr, "accept part: %s\n", p.c_str());
        CHECK(p.empty());
        // A read-only workspace keeps its own refusal first (FR-004 order); nothing is stored.
        store.setReadOnly(true);
        auto ro = ws::commitPromotion(person, early.value(), "take it");
        CHECK(!ro.ok() && ro.error().code != "ws.promote.rejected");
        store.setReadOnly(false);
        CHECK(capture(s, store) == before);
    }
    // ---- scenario 1: keeping it as a named alternative still works (MG-509); main untouched; the rejection stays ----
    {
        const std::string mainBefore = s.snapshot("main")->token.str();
        CHECK(orch::keepAsAlternative(s, {aRev, a->hash}, "Kept A", "", "", ws::Actor::user()).ok());
        CHECK(s.snapshot("main")->token.str() == mainBefore);
        CHECK(orch::candidateDisposition(s, a->revision)->rejected);
    }
    // ---- planted F1: the guard check on a never-rejected candidate's promotion must report it ----
    {
        auto b = candidate(s, 5, 2, 3);  // other bars than A, so A still merges cleanly later
        CHECK(b.ok());
        auto staged = ws::stagePromotion(s, "main", b->revision.str(), b->hash);
        CHECK(staged.ok() && staged->merge.clean());
        auto person = ws::DocumentBridge::attach(s, "main").take();
        const World before = capture(s, store);
        auto promoted = ws::commitPromotion(person, staged.value(), "take b");
        CHECK(promoted.ok());
        const std::string p = refusedUnchanged(promoted, before, capture(s, store));
        CHECK(p == "rejected candidate promoted");
        std::printf("planted F1 caught: %s\n", p.c_str());
    }
    // ---- scenario 4 / F3: reinstated, it promotes on the first try ----
    {
        auto back = orch::reinstateCandidate(s, ids, a->revision, "changed my mind", ws::Actor::user(), ws::UtcTime{1700000200000});
        CHECK(back.ok() && !back->rejected);
        auto staged = ws::stagePromotion(s, "main", aRev, a->hash);
        if (!staged.ok()) std::fprintf(stderr, "%s: %s\n", staged.error().code.c_str(), staged.error().message.c_str());
        CHECK(staged.ok() && staged->merge.clean());
        auto person = ws::DocumentBridge::attach(s, "main").take();
        auto promoted = ws::commitPromotion(person, staged.value(), "take it after all");
        if (!promoted.ok()) std::fprintf(stderr, "%s: %s\n", promoted.error().code.c_str(), promoted.error().message.c_str());
        CHECK(promoted.ok());
        auto head = s.snapshot("main").value();
        CHECK(head.revision.id == promoted->revision && head.revision.parents.size() == 2 && head.revision.parents[1] == a->revision);
    }
    CHECK(s.verifyGraph(true).value().ok());
    return 0;
}

}  // namespace

MG_TEST_MAIN(rejected_promotion_check) {
    if (run() != 0) return 1;
    std::printf("rejected_promotion_check: OK\n");
    return 0;
}
