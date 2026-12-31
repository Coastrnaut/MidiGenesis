// MG-5404: bars that are written again keep the early first note of the next bar, and take their own early first note with them, by
// every way in. Stored patches keep the rule they were made with. Offline, no Qt, nothing sent (the model is a scripted answer).
// Cases: rule, fit, patch, region, check, selection, ways, locks, stored (first argument); the second one is the fixture folder.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <functional>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/motif_develop.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/generators/scoped_write.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/pianoroll/clipboard.h"
#include "midigenesis/workspace/stale_proposal.h"
#include "midigenesis/workspace/take_comp.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

constexpr Tick kBar = 1920;
constexpr StableId kLead = 1;
std::string fixtures;

Note note(Tick start, Tick duration, int pitch) {
    Note n;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    return n;
}

// Four bars of one melody. The first note of bar 2 starts 2 ticks early.
Composition song() {
    Composition c;
    c.title = "bars";
    Section s;
    s.label = "A";
    s.bars = 4;
    c.sections = {s};
    c.nextId = 2;
    Track t;
    t.id = kLead;
    t.name = "Lead";
    t.role = TrackRole::Lead;
    for (Note n : {note(0, 480, 60), note(960, 480, 62), note(kBar - 2, 700, 67), note(kBar + 960, 480, 64), note(2 * kBar, 480, 65), note(3 * kBar, 480, 60)}) {
        n.id = c.allocateId();
        t.notes.push_back(n);
    }
    c.tracks = {t};
    return c;
}
const Note& early(const Composition& c) { return c.tracks[0].notes[2]; }
bool holds(const Composition& c, const Note& n) {
    const auto& notes = c.tracks[0].notes;
    return std::find(notes.begin(), notes.end(), n) != notes.end();
}
// Whether bars 2 to 4 are note for note those of the song.
bool restIsSame(const Composition& c) {
    const Composition was = song();
    const auto& notes = was.tracks[0].notes;
    return std::all_of(notes.begin() + 2, notes.end(), [&](const Note& n) { return holds(c, n); });
}

// ---------------- the shared question ----------------
int rule() {
    const Composition c = song();
    const OwnedBars one = ownedBars(c, 0, kBar), two = ownedBars(c, kBar, 2 * kBar), last = ownedBars(c, 3 * kBar, 4 * kBar);
    struct Row { Note n; bool inOne, inTwo; };
    for (const Row& r : {Row{note(1918, 482, 60), false, true}, Row{note(1900, 21, 60), false, true}, Row{note(1899, 501, 60), true, false},
                         Row{note(1910, 10, 60), true, false}, Row{note(1920, 480, 60), false, true}, Row{note(3838, 162, 60), false, false}})
        CHECK(one.contains(r.n) == r.inOne && two.contains(r.n) == r.inTwo);
    CHECK(ownedBars(c, 2 * kBar, 3 * kBar).contains(note(3838, 162, 60)));
    // No bar follows the last one, so its late notes stay with it.
    CHECK(!last.endIsLine && last.contains(note(4 * kBar - 5, 100, 60)));
    // An edge between two lines goes by the start tick.
    const OwnedBars part = ownedBars(c, 960, 2400);
    CHECK(!part.beginIsLine && !part.endIsLine && part.contains(note(2395, 100, 60)) && !part.contains(note(955, 100, 60)));
    return 0;
}

int fit() {
    const Composition c = song();
    const OwnedBars one = ownedBars(c, 0, kBar), two = ownedBars(c, kBar, 2 * kBar);
    const std::vector<Note> kept{early(c), note(1440, 480, 62)};
    std::vector<Note> bar1{note(1440, 480, 67), note(1440, 480, 69)};
    fitBesideKept(bar1, kept, one);
    CHECK(bar1[0].start == 1440 && bar1[0].end() == 1918);  // the same pitch: it ends where the kept note starts
    CHECK(bar1[1].end() == 1920);                            // another pitch: unchanged
    std::vector<Note> bar2{note(1915, 485, 62), note(1915, 485, 69)};
    fitBesideKept(bar2, kept, two);
    CHECK(bar2[0].start == 1920 && bar2[0].end() == 2400);  // a kept note of bar 1 sounds up to the line
    CHECK(bar2[1].start == 1915);
    return 0;
}

// ---------------- plan patches ----------------
// The fixture has 384 ticks in a bar. The bass gets an early first note in bar 2 on a pitch of its own.
std::optional<mgl::Project> project(bool melodyOnlyInA = false) {
    std::ifstream in(fixtures + "/mgl/transaction/project.mgl", std::ios::binary);
    std::stringstream text;
    text << in.rdbuf();
    std::string s = text.str();
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    if (melodyOnlyInA) {
        const std::string track = "ROLE lead; THEME T; ";
        const auto at = s.find(track);
        if (at == std::string::npos) return std::nullopt;
        s.insert(at + track.size(), "SECTIONS A; ");
    }
    const auto parsed = mgl::parseText(s);
    if (!parsed.ok()) return std::nullopt;
    mgl::Project p;
    p.plan = *parsed.document;
    mgl::CompileOptions o;
    o.seed = 3;
    auto made = mgl::compile(p.plan, o);
    if (!made.ok()) return std::nullopt;
    p.score = *made.composition;
    return p;
}
Track& bass(mgl::Project& p) { return *std::find_if(p.score.tracks.begin(), p.score.tracks.end(), [](const Track& t) { return t.name == "BASS"; }); }
Note plantEarly(mgl::Project& p) {
    Note n = note(382, 60, 50);
    n.id = p.score.allocateId();
    bass(p).notes.push_back(n);
    bass(p).sortEvents();
    return n;
}
std::string patchText(const mgl::Project& p, int bar, const std::string& more = {}) {
    return R"({"mgl_patch":1,"base_revision":")" + mgl::revisionOf(p) + R"(","ops":[{"op":"regenerate_phrase","track":"BASS","from":)" +
           std::to_string(bar) + R"(,"to":)" + std::to_string(bar) + R"(,"seed":7)" + more + "}]}";
}
bool bassHolds(mgl::Project& p, const Note& n) {
    const auto& notes = bass(p).notes;
    return std::find(notes.begin(), notes.end(), n) != notes.end();
}

int patch() {
    auto base = project();
    CHECK(base);
    const Note n = plantEarly(*base);
    for (int bar = 1; bar <= 4; ++bar) {
        const auto tx = mgl::loadTransactionJson(patchText(*base, bar));
        CHECK(tx.ok());
        mgl::Project p = *base;
        CHECK(mgl::applyTransaction(p, *tx.transaction).ok);
        CHECK(bassHolds(p, n) == (bar != 2));
        const OwnedBars written = ownedBars(base->score, (bar - 1) * 384, bar * 384);
        for (const Note& old : bass(*base).notes)
            if (!written.contains(old)) CHECK(bassHolds(p, old));  // no note of another bar changes
    }
    // A new motif for the melody of section A (bars 1 and 2) keeps the early first note of section B; the old rule removes it.
    for (const int byRule : {1, 0}) {
        auto p = project(true);
        CHECK(p && p->score.tracks[0].name == "MEL");
        Note first = note(766, 60, 50);
        first.id = p->score.allocateId();
        p->score.tracks[0].notes.push_back(first);
        p->score.tracks[0].sortEvents();
        const auto tx = mgl::loadTransactionJson(R"({"mgl_patch":1,"base_revision":")" + mgl::revisionOf(*p) +
                                                 R"(","ops":[{"op":"replace_motif","theme":"T","motif":["D5","E5"],"rhythm":["1/2","1/2"],"early_notes":)" +
                                                 std::to_string(byRule) + "}]}");
        CHECK(tx.ok() && mgl::applyTransaction(*p, *tx.transaction).ok);
        CHECK(holds(p->score, first) == (byRule == 1));
        CHECK(p->score.tracks[0].notes.front().pitch == 74);
    }
    return 0;
}

int stored() {
    auto base = project();
    CHECK(base);
    const Note n = plantEarly(*base);
    const std::string old = patchText(*base, 1);
    const auto applied = [&](const mgl::TxLoadResult& tx) -> std::optional<mgl::Project> {
        mgl::Project p = *base;
        if (!tx.ok() || !mgl::applyTransaction(p, *tx.transaction).ok) return std::nullopt;
        return p;
    };
    const auto record = mgl::loadRecordedTransactionJson(old), request = mgl::loadTransactionJson(old);
    CHECK(record.ok() && request.ok());
    auto byRecord = applied(record), byRequest = applied(request);
    CHECK(byRecord && !bassHolds(*byRecord, n));  // the result it had
    CHECK(byRequest && bassHolds(*byRequest, n));
    // The stored text is written back as it was; a new one names its rule and is then the same for both readers.
    CHECK(mgl::transactionToJson(*record.transaction).dump().find("early_notes") == std::string::npos);
    const std::string now = mgl::transactionToJson(*request.transaction).dump();
    CHECK(now.find("\"early_notes\":1") != std::string::npos);
    auto again = applied(mgl::loadRecordedTransactionJson(now));
    CHECK(again && mgl::revisionOf(*again) == mgl::revisionOf(*byRequest));
    auto named = applied(mgl::loadTransactionJson(patchText(*base, 1, R"(,"early_notes":0)")));
    CHECK(named && mgl::revisionOf(*named) == mgl::revisionOf(*byRecord));
    const auto unknown = mgl::loadRecordedTransactionJson(patchText(*base, 1, R"(,"early_notes":2)"));
    CHECK(!unknown.ok() && unknown.diagnostics.front().code == "mgl.tx.schema.type");
    return 0;
}

// ---------------- region edits ----------------
edit::RegenSpec barSpec(int bar) {
    edit::RegenSpec s;
    s.tracks = {kLead};
    s.startBar = bar - 1;
    s.endBar = bar;
    s.strategy = "contour_arch";
    return s;
}

int region() {
    const Composition was = song();
    Composition one = was, two = was;
    const auto r1 = edit::regenerateRegion(one, barSpec(1));
    CHECK(r1.ok() && r1.value().notesRemoved == 2 && restIsSame(one));
    const auto r2 = edit::regenerateRegion(two, barSpec(2));
    CHECK(r2.ok() && r2.value().notesRemoved == 2 && !holds(two, early(was)));
    CHECK(r2.value().tracks[0].crossingKept.empty());  // it was replaced, so it is not listed as kept
    CHECK(holds(two, was.tracks[0].notes[0]) && holds(two, was.tracks[0].notes[1]));
    return 0;
}

int check() {
    const Composition was = song();
    const edit::RegenScope one{{kLead}, 0, kBar}, two{{kLead}, kBar, 2 * kBar};
    const auto code = [&](const Composition& after, const edit::RegenScope& s) {
        const auto r = edit::checkScopedResult(was, after, s);
        return r.ok() ? std::string("ok") : r.error().code;
    };
    Composition lost = was;
    std::erase_if(lost.tracks[0].notes, [&](const Note& n) { return n == early(was); });
    CHECK(code(lost, one) == "regen.outside_scope");
    CHECK(code(lost, two) == "ok");
    const auto with = [&](Tick start) {
        Composition c = lost;
        Note n = note(start, 500, 71);
        n.id = c.allocateId();
        c.tracks[0].notes.push_back(n);
        c.tracks[0].sortEvents();
        return c;
    };
    CHECK(code(with(kBar - 20), two) == "ok");
    CHECK(code(with(kBar - 21), two) == "regen.outside_scope");
    return 0;
}

int selection() {
    const Composition was = song();
    // The selection ends on a line: the early first note of bar 2 stays.
    const auto line = edit::proposeSelectionRegeneration(was, "t", kLead, 480, kBar, 1);
    CHECK(line.ok() && holds(line.value().proposal.result, early(was)) && holds(line.value().proposal.result, was.tracks[0].notes[0]));
    // It ends after the line, or between two lines: there the start tick decides, and the early note lies inside.
    const auto after = edit::proposeSelectionRegeneration(was, "t", kLead, 480, kBar + 480, 1);
    CHECK(after.ok() && !holds(after.value().proposal.result, early(was)));
    const auto between = edit::proposeSelectionRegeneration(was, "t", kLead, 480, kBar - 1, 1);
    CHECK(between.ok() && !holds(between.value().proposal.result, early(was)));
    return 0;
}

// ---------------- the other ways in: each writes bar 1, bars 2 to 4 stay ----------------
int ways() {
    const Composition was = song();
    const Note fresh = note(480, 480, 72);

    const auto barOne = edit::RegenScope{{kLead}, 0, kBar};
    const auto developed = gen::motif::placeDevelopment(was, "t", kLead, {fresh}, barOne);
    CHECK(developed.ok() && restIsSame(developed.value().result) && developed.value().result.tracks[0].notes.size() == 5);

    Composition piped = was;
    gen::Pipeline p;
    p.bars = 1;
    p.outputs = {{"x", TrackRole::Lead, kLead}};
    gen::PipelineResult made;
    gen::PipelineLayer layer;
    layer.id = "x";
    layer.notes = {fresh};
    made.layers = {layer};
    const auto applied = gen::applyPipeline(piped, p, made);
    CHECK(applied.ok() && applied.value().outputs[0].removed == 2 && restIsSame(piped));

    Composition modelled = was;
    ai::MockProvider model({R"({"notes":[{"start":480,"duration":480,"pitch":72,"velocity":90}]})"});
    const ai::PhraseRequest ask{0, 0, 0, 1, TrackRole::Lead, "phrase"};
    const auto phrase = ai::generatePhraseWithModel(model, modelled, kLead, ask, "contour_arch", 1);
    CHECK(phrase.ok() && phrase.value().usedModel && restIsSame(modelled) && modelled.tracks[0].notes.size() == 5);

    // Paste: bar 3 is copied. Replacing bar 1 keeps bar 2; inserting before bar 2 moves its early first note with it.
    roll::EditScope scope;
    scope.mode = roll::EditMode::MultiTrack;
    scope.tracks = {kLead};
    const auto clip = roll::copyNotes(was, {{was.tracks[0].notes[4].id, kLead}});
    CHECK(clip.ok());
    Composition pasted = was, inserted = was;
    const auto replace = roll::pasteEdit(was, clip.value(), 0, roll::TrackMapping{}, scope, roll::PasteMode::Replace);
    CHECK(replace.ok() && roll::applyEdit(pasted, replace.value(), scope).ok() && restIsSame(pasted));
    const auto insert = roll::pasteEdit(was, clip.value(), 1, roll::TrackMapping{}, scope, roll::PasteMode::Insert);
    CHECK(insert.ok() && roll::applyEdit(inserted, insert.value(), scope).ok());
    Note moved = early(was);
    moved.start += kBar;
    CHECK(holds(inserted, moved) && !holds(inserted, early(was)));

    // A proposal for bar 1, placed on a newer version in which the early first note of bar 2 is louder.
    Composition head = was;
    head.tracks[0].notes[2].velocity = 111;
    const auto placed = ws::placeOnHead(head, developed.value());
    CHECK(placed.ok() && holds(placed.value(), early(head)) && !holds(placed.value(), early(was)));

    // A take: bar 1 of the take without its bar 2, and bar 2 with its early first note.
    ws::MemoryWorkspaceStore store;
    auto service = ws::WorkspaceService::create(store, "song").take();
    auto main = ws::DocumentBridge::attach(service).take();
    CHECK(main.edit(was, "start").ok());
    CHECK(service.createBranch("take", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    Composition other = was;
    for (Note& n : other.tracks[0].notes) n.pitch += 2;
    auto bridge = ws::DocumentBridge::attach(service, "take").take();
    CHECK(bridge.edit(other, "take").ok());
    const auto sounds = [](const Composition& c, Tick start, int pitch) {
        return std::count_if(c.tracks[0].notes.begin(), c.tracks[0].notes.end(), [&](const Note& n) { return n.start == start && n.pitch == pitch; }) == 1;
    };
    auto one = ws::TakeComp::start(service, "main", {"take"});
    CHECK(one.ok() && one->pick(0, kLead, 0, 1).ok());
    CHECK(sounds(one->comp(), 0, 62) && sounds(one->comp(), kBar - 2, 67) && !sounds(one->comp(), kBar - 2, 69));
    auto two = ws::TakeComp::start(service, "main", {"take"});
    CHECK(two.ok() && two->pick(0, kLead, 1, 1).ok());
    CHECK(sounds(two->comp(), 0, 60) && sounds(two->comp(), kBar - 2, 69) && !sounds(two->comp(), kBar - 2, 67));
    return 0;
}

// ---------------- locks ----------------
int locks() {
    RegionLock barOne;
    barOne.id = "rl1";
    barOne.end = kBar;
    barOne.reason = "approved";
    // Bar 1 is locked, bar 2 is written: the early first note sounds in the locked bar, so it stays and is named.
    Composition c = song();
    CHECK(setRegionLocks(c, {barOne}).ok());
    const auto r = edit::regenerateRegion(c, barSpec(2));
    CHECK(r.ok() && holds(c, early(song())) && r.value().tracks[0].crossingKept == std::vector<StableId>{early(song()).id});
    Composition single = song();
    single.tracks[0].notes[2].locked = true;
    const Note locked = early(single);
    const auto s = edit::regenerateRegion(single, barSpec(2));
    CHECK(s.ok() && holds(single, locked) && s.value().tracks[0].crossingKept == std::vector<StableId>{locked.id});

    // The same by a patch.
    auto p = project();
    CHECK(p);
    const Note n = plantEarly(*p);
    barOne.end = 384;
    CHECK(setRegionLocks(p->score, {barOne}).ok());
    const Composition was = p->score;
    const auto tx = mgl::loadTransactionJson(patchText(*p, 2));
    CHECK(tx.ok() && mgl::applyTransaction(*p, *tx.transaction).ok);
    CHECK(bassHolds(*p, n) && regionLockViolations(was, p->score).empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(owned_bars_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    fixtures = argc > 2 ? argv[2] : "";
    const std::vector<std::pair<std::string, int (*)()>> cases{{"rule", rule},           {"fit", fit},   {"patch", patch}, {"region", region}, {"check", check},
                                                               {"selection", selection}, {"ways", ways}, {"locks", locks}, {"stored", stored}};
    for (const auto& [id, run] : cases) {
        if (id != name) continue;
        if (run()) return 1;
        std::printf("owned_bars_check %s: OK\n", name.c_str());
        return 0;
    }
    std::fprintf(stderr, "owned_bars_check: unknown case '%s'\n", name.c_str());
    return 2;
}
