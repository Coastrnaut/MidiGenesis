// Qt-free check of MG-1240: staging a draft promotion lists the bars where the target's chords changed after the draft
// branched while the draft wrote notes there against the old chords (spec
// specs/1240-mg-1240-draft-promotion-flags-harmonic-interference). Cases: ac1 (main changes C, F in bars 3-4 to Am, Dm;
// the draft's bass in bars 3-4 is flagged with both chord lists; the merge stays clean and staging writes nothing),
// planted (the check switched off lists nothing: the old behaviour), ac2 (a held note and a removed chord are flagged;
// no flag for: draft with the same new chords,
// chords changed only in bars without draft notes, drums, removed-only notes, an untouched main).
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/workspace/candidate_promotion.h"
#include "midigenesis/workspace/workbench_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg::ws;
using mg::Composition;

mg::ChordEvent chord(const Composition& c, int bar0, const std::string& sym) {
    mg::ChordEvent e;
    e.start = c.timeMap.barToTick(bar0);
    e.duration = c.timeMap.barToTick(bar0 + 1) - e.start;
    e.symbol = sym;
    return e;
}

Composition song() {
    Composition c;
    c.title = "Interference";
    const char* syms[] = {"C", "G", "C", "F", "G", "C"};
    for (int b = 0; b < 6; ++b) c.chords.push_back(chord(c, b, syms[b]));
    for (const char* name : {"Bass", "Drums", "Keys"}) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = name;
        if (std::string(name) == "Drums") t.channel = mg::kPercussionChannel;
        mg::Note n;  // one note in bar 1 so the track is not empty
        n.id = c.allocateId();
        n.pitch = 36;
        n.duration = 240;
        t.notes.push_back(n);
        c.tracks.push_back(t);
    }
    return c;
}

mg::Result<CommitResult> edit(WorkspaceService& s, const std::function<void(Composition&)>& f) {
    auto snap = s.snapshot("main");
    if (!snap.ok()) return snap.error();
    Composition c = snap->envelope.score;
    f(c);
    ChangeRequest r;
    r.branch = "main";
    r.baseToken = snap->token.str();
    r.proposed = envelopeFromScore(c, snap->envelope.constraints).value();
    r.kind = ChangeKind::ManualEdit;
    r.reason = "edit";
    return s.commit(r, Actor::user());
}

// Adds one note per bar (1-based bars) on the named track.
void addNotes(Composition& c, const std::string& track, std::vector<int> bars, int pitch) {
    for (auto& t : c.tracks)
        if (t.name == track)
            for (int b : bars) {
                mg::Note n;
                n.id = c.allocateId();
                n.start = c.timeMap.barToTick(b - 1);
                n.duration = 480;
                n.pitch = pitch;
                t.notes.push_back(n);
            }
}

struct Setup {
    MemoryWorkspaceStore store;
    std::optional<WorkspaceService> svc;
    SavedCandidate saved;
};

// Seeds main, saves a draft made by `draft` from main, then applies `mainEdit` to main (if any).
int prepare(Setup& w, const std::function<void(Composition&)>& draft, const std::function<void(Composition&)>& mainEdit) {
    w.svc.emplace(WorkspaceService::create(w.store, "Interference").take());
    CHECK(edit(*w.svc, [](Composition& c) { c = song(); }).ok());
    const auto base = w.svc->snapshot("main").value();
    Composition cand = base.envelope.score;
    draft(cand);
    auto saved = saveCandidate(*w.svc, base, "candidate/bass", envelopeFromScore(cand).value(), "bass", "bass line", "bars 3-4");
    CHECK(saved.ok());
    w.saved = saved.value();
    if (mainEdit) CHECK(edit(*w.svc, mainEdit).ok());
    return 0;
}

void reharmonise(Composition& c) {  // bars 3-4: C, F -> Am, Dm
    c.chords[2].symbol = "Am";
    c.chords[3].symbol = "Dm";
}

int caseAc1() {
    Setup w;
    CHECK(prepare(w, [](Composition& c) { addNotes(c, "Bass", {3, 4}, 48); }, reharmonise) == 0);
    const auto headBefore = w.svc->snapshot("main")->token.str();
    auto staged = stagePromotion(*w.svc, "main", w.saved.revision.str(), w.saved.hash);
    if (!staged.ok()) std::fprintf(stderr, "%s\n", staged.error().message.c_str());
    CHECK(staged.ok() && staged->merge.clean());
    CHECK(staged->interference.size() == 1);
    const auto& f = staged->interference.front();
    CHECK(f.kind == "harmonic_interference" && f.trackName == "Bass");
    CHECK((f.bars == std::vector<int>{3, 4}));
    CHECK((f.draftChords == std::vector<std::vector<std::string>>{{"C"}, {"F"}}));
    CHECK((f.mainChords == std::vector<std::vector<std::string>>{{"Am"}, {"Dm"}}));
    CHECK(f.key == "harmonic_interference:" + std::to_string(f.track));
    const auto j = harmonicInterferenceJson(f).dump();
    CHECK(j.find("\"bars\":[3,4]") != std::string::npos && j.find("\"main_chords\":[[\"Am\"],[\"Dm\"]]") != std::string::npos);
    CHECK(w.svc->snapshot("main")->token.str() == headBefore);  // staging writes nothing
    // The promotion itself is unchanged: the person may still accept it.
    auto person = DocumentBridge::attach(*w.svc, "main");
    CHECK(person.ok() && commitPromotion(person.value(), staged.value(), "accept").ok());
    std::printf("ac1: bass in bars 3-4 flagged (draft C,F / main Am,Dm); merge clean; staging writes nothing; promotion still allowed\n");
    return 0;
}

int casePlanted() {
    Setup w;
    CHECK(prepare(w, [](Composition& c) { addNotes(c, "Bass", {3, 4}, 48); }, reharmonise) == 0);
    auto staged = stagePromotion(*w.svc, "main", w.saved.revision.str(), w.saved.hash, {}, PromotionStageOptions{false});
    CHECK(staged.ok() && staged->merge.clean() && staged->interference.empty());  // without the check AC-1 goes unreported
    std::printf("planted: with the check off the AC-1 promotion lists nothing\n");
    return 0;
}

int caseAc2() {
    auto none = [](const std::function<void(Composition&)>& draft, const std::function<void(Composition&)>& mainEdit) {
        Setup w;
        if (prepare(w, draft, mainEdit) != 0) return false;
        auto staged = stagePromotion(*w.svc, "main", w.saved.revision.str(), w.saved.hash);
        return staged.ok() && staged->interference.empty();
    };
    // Draft already carries the same new chords.
    CHECK(none([](Composition& c) { addNotes(c, "Bass", {3, 4}, 48); reharmonise(c); }, reharmonise));
    // Chords changed only in bars 5-6; draft notes in bars 3-4.
    CHECK(none([](Composition& c) { addNotes(c, "Bass", {3, 4}, 48); },
               [](Composition& c) { c.chords[4].symbol = "Em"; c.chords[5].symbol = "Am"; }));
    // Drums only.
    CHECK(none([](Composition& c) { addNotes(c, "Drums", {3, 4}, 38); }, reharmonise));
    // Draft only removes a note (the bar-1 bass note) - nothing written in changed bars.
    CHECK(none([](Composition& c) { c.tracks[0].notes.clear(); addNotes(c, "Drums", {2}, 38); }, reharmonise));
    // Main untouched since the draft.
    CHECK(none([](Composition& c) { addNotes(c, "Bass", {3, 4}, 48); }, {}));
    // The pure check: a note held from bar 2 into bar 3 sounds in the changed bar; a chord removed from bar 4 is a change.
    const Composition base = song();
    Composition main = base, draft = base;
    main.chords[2].symbol = "Am";
    addNotes(draft, "Bass", {2}, 48);
    draft.tracks[0].notes.back().duration = draft.timeMap.barToTick(3) - draft.timeMap.barToTick(1);
    auto held = harmonicInterference(base, main, draft);
    CHECK(held.size() == 1 && held[0].bars == std::vector<int>{3});
    Composition removed = base;
    removed.chords.erase(removed.chords.begin() + 3);
    Composition inBar4 = base;
    addNotes(inBar4, "Bass", {4}, 48);
    auto gone = harmonicInterference(base, removed, inBar4);
    CHECK(gone.size() == 1 && gone[0].bars == std::vector<int>{4});
    CHECK(gone[0].draftChords == std::vector<std::vector<std::string>>{{"F"}} && gone[0].mainChords.size() == 1 && gone[0].mainChords[0].empty());
    std::printf("ac2: same chords, other bars, drums, removed notes and an untouched main list nothing\n");
    return 0;
}

int caseScope() {
    // The draft wrote bass and keys in bars 3-4; only what the promotion merges is listed.
    Setup w;
    CHECK(prepare(w, [](Composition& c) { addNotes(c, "Bass", {3, 4}, 48); addNotes(c, "Keys", {3, 4}, 60); }, reharmonise) == 0);
    const auto main = w.svc->snapshot("main").value();
    auto names = [&](const MergeScope& scope) {
        auto staged = stagePromotion(*w.svc, "main", w.saved.revision.str(), w.saved.hash, scope);
        return staged.ok() ? harmonicInterferencePlaces(staged->interference) : "error " + staged.error().code;
    };
    CHECK(names({}) == "Bass (bars 3-4); Keys (bars 3-4)");
    MergeScope keysOnly;
    keysOnly.tracks = {main.envelope.score.tracks[2].id};
    CHECK(names(keysOnly) == "Keys (bars 3-4)");
    MergeScope barFour;
    barFour.begin = main.envelope.score.timeMap.barToTick(3);
    barFour.end = main.envelope.score.timeMap.barToTick(4);
    CHECK(names(barFour) == "Bass (bar 4); Keys (bar 4)");
    HarmonicInterference gaps;
    gaps.trackName = "Bass";
    gaps.bars = {1, 3, 4, 5, 9};
    CHECK(harmonicInterferencePlaces({gaps}) == "Bass (bars 1, 3-5, 9)" && harmonicInterferencePlaces({}).empty());
    CHECK((barRanges({1, 3, 4, 5, 9}) == std::vector<std::string>{"1", "3-5", "9"}) && barRanges({}).empty());
    std::printf("scope: only merged tracks and bars are listed\n");
    return 0;
}

// MG-3559: draft and main each added a track, so the notes of the draft get new numbers. The clash is found all the same.
int caseNewNumbers() {
    const auto addPart = [](const std::string& name) {
        return [name](Composition& c) {
            mg::Track t;
            t.id = c.allocateId();
            t.name = name;
            t.channel = 5;
            c.tracks.push_back(t);
            addNotes(c, name, {3, 4}, 60);
        };
    };
    Setup w;
    CHECK(prepare(w, addPart("Organ"), [&](Composition& c) { addPart("Strings")(c); reharmonise(c); }) == 0);
    auto staged = stagePromotion(*w.svc, "main", w.saved.revision.str(), w.saved.hash);
    CHECK(staged.ok() && staged->merge.clean() && staged->merge.renumbered.size() == 3);
    CHECK(staged->interference.size() == 1 && staged->interference[0].trackName == "Organ");
    CHECK((staged->interference[0].bars == std::vector<int>{3, 4}));
    const auto& tracks = staged->merge.proposed.score.tracks;
    CHECK(std::count_if(tracks.begin(), tracks.end(), [&](const mg::Track& t) { return t.id == staged->interference[0].track && t.name == "Organ"; }) == 1);
    std::printf("new numbers: the clash of a track with a new number is listed\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN(promotion_interference_check) {
    if (caseAc1() != 0) return 1;
    if (casePlanted() != 0) return 1;
    if (caseAc2() != 0) return 1;
    if (caseScope() != 0) return 1;
    if (caseNewNumbers() != 0) return 1;
    std::printf("promotion_interference_check: OK\n");
    return 0;
}
