// MG-5404: bars that are written again keep the early first note of the next bar, and take their own early first note with them, by
// every way in. Stored patches keep the rule they were made with. Offline, no Qt, nothing sent (the model is a scripted answer).
// Cases: rule, fit, patch, region, check, selection, ways, locks, stored, verb, evolve, proposal, candidate, campaign, campaign_new (first argument); the second one is the
// fixture folder, the third one a folder of its own for the campaign.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/ai.h"
#include "midigenesis/ai/verbs.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/owned_bars.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/evolution/campaign.h"
#include "midigenesis/evolution/crossover_catalog.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/evolution/local_refinement.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/evolution/staged_campaign.h"
#include "midigenesis/generators/candidate_record.h"
#include "midigenesis/generators/edit.h"
#include "midigenesis/generators/motif_develop.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/generators/scoped_write.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/candidate_flow.h"
#include "midigenesis/pianoroll/clipboard.h"
#include "midigenesis/workspace/scoped_accept.h"
#include "midigenesis/workspace/stale_edit.h"
#include "midigenesis/workspace/stale_proposal.h"
#include "midigenesis/workspace/take_comp.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;

constexpr Tick kBar = 1920;
constexpr StableId kLead = 1;
std::string fixtures, work;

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
    CHECK(service.createBranch("spare", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());  // a comp needs two takes
    const auto sounds = [](const Composition& c, Tick start, int pitch) {
        return std::count_if(c.tracks[0].notes.begin(), c.tracks[0].notes.end(), [&](const Note& n) { return n.start == start && n.pitch == pitch; }) == 1;
    };
    auto one = ws::TakeComp::start(service, "main", {"take", "spare"});
    CHECK(one.ok() && one->pick(0, kLead, 0, 1).ok());
    CHECK(sounds(one->comp(), 0, 62) && sounds(one->comp(), kBar - 2, 67) && !sounds(one->comp(), kBar - 2, 69));
    auto two = ws::TakeComp::start(service, "main", {"take", "spare"});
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

// ---------------- a verb answer ----------------
// The check of a verb answer refuses every answer for which this count is not 0.
int verb() {
    const Composition was = song();
    edit::RegenScope one;
    one.tracks = {kLead};
    one.begin = 0;
    one.end = kBar;
    edit::RegenScope two = one;
    two.begin = kBar;
    two.end = 2 * kBar;
    Composition without = was;
    without.tracks[0].notes.erase(without.tracks[0].notes.begin() + 2);
    CHECK(ai::verbs::wholeScoreEventDiff(was, without, one) == 1);  // an answer for bar 1 took the early first note of bar 2 away
    CHECK(ai::verbs::wholeScoreEventDiff(was, without, two) == 0);
    Composition other = was;
    other.tracks[0].notes[0].pitch = 72;
    CHECK(ai::verbs::wholeScoreEventDiff(was, other, one) == 0);
    return 0;
}

// ---------------- the evolution lab ----------------
// The song in two sections: A is bar 1, B is bars 2 to 4. The early first note of bar 2 is the first note of B.
Composition twoSections() {
    Composition c = song();
    Section b = c.sections[0];
    c.sections[0].bars = 1;
    b.label = "B";
    b.startBar = 1;
    b.bars = 3;
    c.sections.push_back(b);
    return c;
}

int evolve() {
    const Composition was = twoSections();
    const Note first = early(was);
    const auto& old = was.tracks[0].notes;
    const auto changed = [&](const Composition& c, std::size_t from, std::size_t to) {
        return std::any_of(old.begin() + static_cast<std::ptrdiff_t>(from), old.begin() + static_cast<std::ptrdiff_t>(to), [&](const Note& n) { return !holds(c, n); });
    };
    // A mutation writes in one section. Under rule 1 the early first note goes with B, under rule 0 with A.
    int withA[2] = {0, 0}, withB[2] = {0, 0};
    for (const int byRule : {0, 1})
        for (const auto m : {evo::Mutation::Rhythm, evo::Mutation::Octave, evo::Mutation::Arrangement, evo::Mutation::Phrase})
            for (std::uint64_t seed = 1; seed <= 40; ++seed) {
                Composition c = was;
                RandomStream rng(seed);
                if (!evo::mutate(c, m, rng, byRule).applied || holds(c, first)) continue;
                withA[byRule] += changed(c, 0, 2);
                withB[byRule] += changed(c, 3, 6);
            }
    CHECK(withA[1] == 0 && withB[1] > 0);
    CHECK(withA[0] > 0 && withB[0] == 0);

    // A crossover takes the early first note from the parent that gives B.
    Composition other = was;
    for (Note& n : other.tracks[0].notes) n.pitch += 2;
    const auto count = [](const Composition& c, Tick start, int pitch) {
        return std::count_if(c.tracks[0].notes.begin(), c.tracks[0].notes.end(), [&](const Note& n) { return n.start == start && n.pitch == pitch; });
    };
    int mixed = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        for (const int byRule : {1, 0}) {
            RandomStream rng(seed);
            const auto x = evo::crossover(was, other, rng, byRule);
            CHECK(x.ok() && x.value().fromB.size() == 2);
            const bool fromOther = x.value().fromB[byRule == 1 ? 1 : 0];
            CHECK(count(x.value().child, kBar - 2, 67) == (fromOther ? 0 : 1) && count(x.value().child, kBar - 2, 69) == (fromOther ? 1 : 0));
            const auto& notes = x.value().child.tracks[0].notes;
            const auto n = std::find_if(notes.begin(), notes.end(), [](const Note& k) { return k.start == kBar - 2; });
            CHECK(n != notes.end() && n->duration == (byRule == 1 ? 700 : 2));  // before, the note was cut at the line
            mixed += x.value().fromB[0] != x.value().fromB[1];
        }
        RandomStream rng(seed);
        const auto x = evo::crossoverWithProvenance(was, "a", other, "b", evo::CrossoverKind::Section, rng);
        CHECK(x.ok() && x.value().spans.size() == 1);  // one of the two sections
        const bool fromOther = x.value().spans[0].startBar == 1;
        CHECK(count(x.value().child, kBar - 2, 67) == (fromOther ? 0 : 1) && count(x.value().child, kBar - 2, 69) == (fromOther ? 1 : 0));
    }
    CHECK(mixed > 0);

    // One operator of the catalogue on bar 1, on bar 2, and on bar 1 by the old rule.
    evo::MutationTarget target;
    target.track = 0;
    target.bars = 1;
    const auto octave = [&](const evo::MutationTarget& t) {
        Composition c = was;
        RandomStream rng(1);
        return evo::applyMutation(c, "motif.octave_region", t, rng).ok() ? c : Composition{};
    };
    Composition c = octave(target);
    CHECK(!c.tracks.empty() && holds(c, first) && changed(c, 0, 1) && !changed(c, 2, 6));
    target.startBar = 1;
    c = octave(target);
    CHECK(!c.tracks.empty() && !holds(c, first) && !changed(c, 0, 2) && !changed(c, 4, 6));
    CHECK(count(c, kBar - 2, 79) + count(c, kBar - 2, 55) == 1);  // it keeps its lead
    target.startBar = 0;
    target.earlyNotes = 0;
    c = octave(target);
    CHECK(!c.tracks.empty() && !holds(c, first) && !changed(c, 3, 6));
    {  // quantizing bar 2 puts it on the line
        Composition q = was;
        RandomStream rng(1);
        evo::MutationTarget bar2;
        bar2.track = 0;
        bar2.startBar = 1;
        bar2.bars = 1;
        CHECK(evo::applyMutation(q, "rhythm.quantize_sixteenth", bar2, rng).ok());
        CHECK(count(q, kBar, 67) == 1 && count(q, kBar - 2, 67) == 0);
    }

    // A refinement of bar 1 that may only take notes away.
    for (const int byRule : {1, 0}) {
        evo::RefinementConfig cfg;
        cfg.region.track = 0;
        cfg.region.bars = 1;
        cfg.region.earlyNotes = byRule;
        cfg.ops = {"arrangement.dropout"};
        cfg.iterations = 3;
        const auto r = evo::refine(was, cfg, [](const Composition& x) { return -static_cast<double>(x.tracks[0].notes.size()); });
        CHECK(r.ok() && r.value().accepted == 1);
        CHECK(holds(r.value().best, first) == (byRule == 1) && r.value().best.tracks[0].notes.size() == (byRule == 1 ? 4u : 3u));
    }
    return 0;
}

// ---------------- proposals and candidates that wait ----------------
// Bar 1 written again by the start tick, as before MG-5404: the early first note of bar 2 went with it. The proposal names no rule.
edit::ScopedProposal byStartTick(const Composition& base, const std::string& token) {
    edit::ScopedProposal p;
    p.baseToken = token;
    p.base = base;
    p.result = base;
    p.scope = edit::RegenScope{{kLead}, 0, kBar};
    std::erase_if(p.result.tracks[0].notes, [](const Note& n) { return n.start < kBar; });
    Note fresh = note(480, 480, 72);
    fresh.id = p.result.allocateId();
    p.result.tracks[0].notes.push_back(fresh);
    p.result.tracks[0].sortEvents();
    return p;
}

int proposal() {
    // Bar 2 written again takes its early first note, which starts before the scope. The song accepts that.
    {
        ws::MemoryWorkspaceStore store;
        auto service = ws::WorkspaceService::create(store, "song").take();
        auto bridge = ws::DocumentBridge::attach(service).take();
        CHECK(bridge.edit(song(), "start").ok());
        const auto start = service.snapshot("main").value();
        const auto two = edit::proposeRegeneration(start.envelope.score, start.token.str(), barSpec(2));
        CHECK(two.ok() && !holds(two.value().result, early(start.envelope.score)));
        const auto stored = ws::acceptScopedProposal(service, two.value(), "main", ws::Actor::user());
        if (!stored.ok()) std::fprintf(stderr, "accept: %s\n", stored.error().message.c_str());
        CHECK(stored.ok() && !holds(service.snapshot("main").value().envelope.score, early(start.envelope.score)));
    }
    // A proposal without a rule goes by the start tick to the end: on a newer version it replaces what it replaced on its own.
    ws::MemoryWorkspaceStore store;
    auto service = ws::WorkspaceService::create(store, "song").take();
    auto bridge = ws::DocumentBridge::attach(service).take();
    CHECK(bridge.edit(song(), "start").ok());
    const auto start = service.snapshot("main").value();
    const Composition was = start.envelope.score;
    const auto old = byStartTick(was, start.token.str());
    const auto now = gen::motif::placeDevelopment(was, start.token.str(), kLead, {note(480, 480, 72)}, old.scope);
    CHECK(now.ok());
    Composition louder = was;
    louder.tracks[0].notes[5].velocity = 111;  // bar 4
    const auto placedOld = ws::placeOnHead(louder, old), placedNow = ws::placeOnHead(louder, now.value());
    CHECK(placedOld.ok() && !holds(placedOld.value(), early(was)) && holds(placedOld.value(), louder.tracks[0].notes[5]));
    CHECK(placedNow.ok() && holds(placedNow.value(), early(was)));
    // What it would replace is also what it was made around: a change of that note makes the old proposal stale, not the new one.
    Composition changed = was;
    changed.tracks[0].notes[2].velocity = 99;
    CHECK(!ws::contextFindings(was, changed, ws::contextOf(start, old)).empty());
    CHECK(ws::contextFindings(was, changed, ws::contextOf(start, now.value())).empty());
    // The two ways to take it over: prepared again on the current song, and accepted when nothing it read changed.
    const auto again = ws::prepareReapplication(old, {}, {}, louder, "now");
    if (!again.ok()) std::fprintf(stderr, "prepared again: %s\n", again.error().message.c_str());
    CHECK(again.ok() && again.value().notesRemoved == 3 && !holds(again.value().proposal.result, early(was)));
    const auto two = edit::proposeRegeneration(was, start.token.str(), barSpec(2));
    CHECK(two.ok());
    const auto twoAgain = ws::prepareReapplication(two.value(), {}, {}, louder, "now");
    CHECK(twoAgain.ok() && twoAgain.value().notesRemoved == 2 && !holds(twoAgain.value().proposal.result, early(was)));
    CHECK(bridge.edit(louder, "louder").ok());
    const auto done = ws::acceptIfDisjoint(service, old, ws::contextOf(start, old), "main", ws::Actor::user());
    if (!done.ok()) std::fprintf(stderr, "accepted: %s\n", done.error().message.c_str());
    CHECK(done.ok() && done.value().placed);
    const Composition head = service.snapshot("main").value().envelope.score;
    CHECK(!holds(head, early(was)) && holds(head, louder.tracks[0].notes[5]));
    return 0;
}

// A kept candidate and its edited versions are checked by the rule of the proposal it came from, also after it was stored.
int candidate() {
    const Composition was = song();
    const auto old = byStartTick(was, "t");
    const auto now = gen::motif::placeDevelopment(was, "t", kLead, {note(480, 480, 72)}, old.scope);
    CHECK(now.ok());
    edit::CandidateDetails how;
    how.tool = "generator.apply";
    const auto raised = [](Composition c, bool dropEarly) {
        for (Note& n : c.tracks[0].notes)
            if (n.pitch == 72) n.pitch = 74;
        if (dropEarly) std::erase_if(c.tracks[0].notes, [](const Note& n) { return n.start == kBar - 2; });
        return c;
    };
    const auto afterStoring = [&](const edit::ScopedProposal& p, edit::CandidateStore& back, Json& bytes) {
        edit::CandidateStore first;
        const auto id = first.keep(p, how);
        if (!id.ok()) return std::string();
        orch::FlowCandidate c;
        c.record = *first.find(id.value());
        bytes = orch::flowCandidateToJson(c, p.base, p.result);
        const auto read = orch::flowCandidateFromJson(Json::parse(bytes.dump()).value());
        if (!read.ok() || !back.restore(read.value().candidate.record, read.value().base, read.value().result).ok()) return std::string();
        return id.value();
    };
    edit::CandidateStore oldStore, nowStore;
    Json oldBytes, nowBytes;
    const std::string oldId = afterStoring(old, oldStore, oldBytes), nowId = afterStoring(now.value(), nowStore, nowBytes);
    CHECK(!oldId.empty() && !nowId.empty());
    const auto oldChild = oldStore.edit(oldId, raised(old.result, false), how);
    if (!oldChild.ok()) std::fprintf(stderr, "edited: %s\n", oldChild.error().message.c_str());
    CHECK(oldChild.ok());
    CHECK(nowStore.edit(nowId, raised(now.value().result, false), how).ok());
    const auto outside = nowStore.edit(nowId, raised(now.value().result, true), how);
    CHECK(!outside.ok() && outside.error().code == "regen.outside_scope");
    CHECK(!oldBytes.contains("earlyNotes") && nowBytes["earlyNotes"].asInt(-1) == 1);
    nowBytes["earlyNotes"] = 2;
    const auto unknown = orch::flowCandidateFromJson(nowBytes);
    CHECK(!unknown.ok() && unknown.error().code == "candidate.record");
    return 0;
}

// A new campaign stores rule 1. One stored without a number goes on without it, with the old rule and the same files.
int campaign() {
    namespace fs = std::filesystem;
    CHECK(!work.empty());
    const fs::path root = pathFromUtf8(work);
    std::error_code ec;
    fs::remove_all(root, ec);
    const auto parsed = Json::parse(R"({"schema":"midigenesis.campaign","version":1,"name":"rule","timeBudgetSeconds":0,"guard":false,
        "evolution":{"population":6,"generations":3,"survivors":3,"elites":1,"diversityWeight":0.3,"mutationRate":1.0,"crossoverRate":0.8,"stagnationLimit":3},
        "jobs":[{"id":"one","preset":"synthwave","form":"intro:4,verse:4,outro:4","evolutionSeed":5},{"id":"two","preset":"jazz","form":"a1:4,b:4,a2:4","evolutionSeed":6}]})");
    CHECK(parsed.ok());
    const auto file = evo::campaignFromJson(parsed.value());
    CHECK(file.ok() && !file.value().earlyNotes);
    const auto text = [](const fs::path& p) { return readText(pathToUtf8(p)); };
    const auto store = [&](const char* dir) {
        fs::create_directories(root / dir, ec);
        return writeTextAtomic(pathToUtf8(root / dir / "campaign.json"), evo::campaignToJson(file.value()).dump(1), false).ok();
    };
    const auto number = [&](const char* dir) -> int {
        const auto t = text(root / dir / "campaign.json");
        const auto j = t ? Json::parse(t.value()) : Result<Json>(t.error());
        const Json e = j ? j.value()["evolution"] : Json();
        return e.isObject() && e.contains("earlyNotes") ? static_cast<int>(e["earlyNotes"].asInt()) : -1;
    };
    // A new one, stopped after a job; the same file goes on in the same folder.
    evo::CampaignOptions one;
    one.maxJobs = 1;
    CHECK(evo::runCampaign(file.value(), pathToUtf8(root / "new"), one).ok() && number("new") == 1);
    const auto rest = evo::runCampaign(file.value(), pathToUtf8(root / "new"));
    CHECK(rest.ok() && rest.value().status == "complete" && rest.value().resumed);
    // The old rule by its number: what a campaign without a number must give.
    evo::CampaignConfig zero = file.value();
    zero.earlyNotes = 0;
    CHECK(evo::runCampaign(zero, pathToUtf8(root / "zero")).ok() && number("zero") == 0);
    // One without a number, stopped after a job and resumed; and one that was only stored.
    CHECK(store("old") && store("stored"));
    CHECK(evo::runCampaign(file.value(), pathToUtf8(root / "old"), one).ok());
    const auto kept = text(root / "old" / "campaign.json");
    const auto resumed = evo::resumeCampaign(pathToUtf8(root / "old"));
    CHECK(resumed.ok() && resumed.value().status == "complete" && number("old") == -1);
    CHECK(kept.ok() && text(root / "old" / "campaign.json").value() == kept.value());
    CHECK(resumed.value().configSha256 == evo::campaignConfigSha256(file.value()));
    CHECK(evo::resumeCampaign(pathToUtf8(root / "stored")).ok() && number("stored") == -1);
    for (const char* job : {"one", "two"}) {
        const auto want = text(root / "zero" / "jobs" / job / "best.mid");
        CHECK(want.ok());
        for (const char* dir : {"old", "stored"}) CHECK(text(root / dir / "jobs" / job / "best.mid").value() == want.value());
    }
    // A folder whose campaign.json is gone goes on from its checkpoint by the rule it was started with: the old one, or today's.
    for (const bool old : {true, false}) {
        const fs::path gone = root / (old ? "gone-old" : "gone-new");
        CHECK(!old || store("gone-old"));
        CHECK(evo::runCampaign(file.value(), pathToUtf8(gone), one).ok() && fs::remove(gone / "campaign.json", ec));
        const auto on = evo::runCampaign(file.value(), pathToUtf8(gone));
        if (!on.ok()) std::fprintf(stderr, "campaign.json is gone (%s rule): %s\n", old ? "old" : "new", on.error().message.c_str());
        CHECK(on.ok() && on.value().status == "complete" && on.value().resumed);
        for (const char* job : {"one", "two"})
            CHECK(text(gone / "jobs" / job / "best.mid").value() == text(root / (old ? "zero" : "new") / "jobs" / job / "best.mid").value());
    }
    // Another number than the stored one is refused, and so is a number that does not exist.
    zero.earlyNotes = 1;
    const auto mismatch = evo::runCampaign(zero, pathToUtf8(root / "old"));
    CHECK(!mismatch.ok() && mismatch.error().code == "campaign.config_mismatch");
    Json bad = evo::campaignToJson(zero);
    bad["evolution"]["earlyNotes"] = 2;
    const auto unknown = evo::campaignFromJson(bad);
    CHECK(!unknown.ok() && unknown.error().code == "campaign.bad_evolution");
    // A stored campaign that can't be read names no rule: nothing runs, and no file of its folder is new, gone or changed.
    const auto filesOf = [&](const fs::path& dir) {
        std::map<std::string, std::string> all;
        for (auto it = fs::recursive_directory_iterator(dir, ec); it != fs::recursive_directory_iterator(); it.increment(ec)) {
            if (ec) break;
            all[pathToUtf8(it->path())] = it->is_regular_file() ? text(it->path()).value() : "folder";
        }
        return all;
    };
    const auto refusesUnread = [&](const auto& run, const fs::path& at) {
        const auto was = filesOf(at);
        const Status r = run();
        const bool named = !r.ok() && r.error().code == "campaign.config_invalid" && r.error().message.find("campaign.json") != std::string::npos;
        if (!named) std::fprintf(stderr, "unread campaign.json: %s\n", r.ok() ? "it ran" : (r.error().code + ": " + r.error().message).c_str());
        return named && !was.empty() && filesOf(at) == was;
    };
    const auto statusOf = [](const auto& r) { return r.ok() ? okStatus() : Status(r.error()); };
    for (const std::string damaged : {"{\"schema\":", "{\"schema\":\"something else\"}"})
        for (const char* dir : {"broken", "started"}) {
            fs::create_directories(root / dir, ec);
            if (std::string(dir) == "started") {  // it already has a checkpoint of the old rule
                fs::remove_all(root / dir, ec);
                CHECK(store(dir) && evo::runCampaign(file.value(), pathToUtf8(root / dir), one).ok());
            }
            CHECK(writeTextAtomic(pathToUtf8(root / dir / "campaign.json"), damaged, false).ok());
            CHECK(refusesUnread([&] { return statusOf(evo::runCampaign(file.value(), pathToUtf8(root / dir))); }, root / dir));
        }
    // The staged campaign stores and reads the number in the same way.
    evo::StagedCampaignConfig staged;
    staged.jobs.resize(1);
    staged.jobs[0].id = "one";
    staged.jobs[0].request.preset = "synthwave";
    Json s = evo::stagedCampaignToJson(staged);
    CHECK(s["evolution"]["earlyNotes"].asInt(-1) == 1 && evo::stagedCampaignFromJson(s).value().earlyNotes == std::optional<int>(1));
    s["evolution"].mutObject().erase("earlyNotes");
    const auto unnamed = evo::stagedCampaignFromJson(s);
    CHECK(unnamed.ok() && !unnamed.value().earlyNotes && evo::stagedCampaignToJson(unnamed.value()).dump() == s.dump());
    // Its folder names the rule too. A configuration built in the program names its own rule, 1; a folder of the old rule refuses it.
    const fs::path at = root / "staged";
    fs::create_directories(at, ec);
    CHECK(writeTextAtomic(pathToUtf8(at / "campaign.json"), "{", false).ok());
    evo::StagedOptions firstStage;
    firstStage.maxStages = 1;
    CHECK(refusesUnread([&] { return statusOf(evo::runStagedCampaign(unnamed.value(), pathToUtf8(at), firstStage)); }, at));
    const std::string unnumbered = evo::stagedCampaignToJson(unnamed.value()).dump(1);
    CHECK(writeTextAtomic(pathToUtf8(at / "campaign.json"), unnumbered, false).ok());
    const auto other = evo::runStagedCampaign(staged, pathToUtf8(at), firstStage);
    CHECK(!other.ok() && other.error().code == "campaign.config_mismatch" && text(at / "campaign.json").value() == unnumbered);
    CHECK(evo::runStagedCampaign(unnamed.value(), pathToUtf8(at), firstStage).ok() && text(at / "campaign.json").value() == unnumbered);
    // Its campaign.json is gone: it goes on by the old rule from its checkpoint.
    CHECK(fs::remove(at / "campaign.json", ec));
    const auto stagedOn = evo::runStagedCampaign(unnamed.value(), pathToUtf8(at), firstStage);
    if (!stagedOn.ok()) std::fprintf(stderr, "staged, campaign.json is gone: %s\n", stagedOn.error().message.c_str());
    CHECK(stagedOn.ok() && stagedOn.value().resumed);
    s["evolution"]["earlyNotes"] = 2;
    CHECK(!evo::stagedCampaignFromJson(s).ok());
    fs::remove_all(root, ec);
    return 0;
}

// A new campaign that names no rule makes the songs of rule 1, job by job, and at least one of them differs from the song of the
// old rule. So the number that it stores is also the rule that it uses.
int campaignNew() {
    namespace fs = std::filesystem;
    CHECK(!work.empty());
    const fs::path root = pathFromUtf8(work + "_new");
    std::error_code ec;
    fs::remove_all(root, ec);
    std::string jobs;
    for (int seed = 1; seed <= 8; ++seed)
        for (const char* preset : {"synthwave", "jazz"})
            jobs += std::string(jobs.empty() ? "" : ",") + R"({"id":")" + preset + std::to_string(seed) + R"(","preset":")" + preset +
                    R"(","form":"a1:4,b:4,a2:4","evolutionSeed":)" + std::to_string(seed) + "}";
    const auto parsed = Json::parse(R"({"schema":"midigenesis.campaign","version":1,"name":"new","timeBudgetSeconds":0,"guard":false,
        "evolution":{"population":6,"generations":4,"survivors":3,"elites":1,"diversityWeight":0.3,"mutationRate":1.0,"crossoverRate":0.8,"stagnationLimit":4},
        "jobs":[)" + jobs + "]}");
    CHECK(parsed.ok());
    const auto file = evo::campaignFromJson(parsed.value());
    CHECK(file.ok() && !file.value().earlyNotes);
    const auto songs = [&](std::optional<int> byRule, const char* dir) {
        evo::CampaignConfig cfg = file.value();
        cfg.earlyNotes = byRule;
        std::vector<std::string> out;
        const auto r = evo::runCampaign(cfg, pathToUtf8(root / dir));
        if (r.ok())
            for (const auto& job : r.value().jobs) out.push_back(job.bestMidiSha256);
        return out;
    };
    const auto unnamed = songs(std::nullopt, "unnamed"), one = songs(1, "one"), zero = songs(0, "zero");
    CHECK(unnamed.size() == 16 && one.size() == 16 && zero.size() == 16);
    CHECK(unnamed == one);
    int differ = 0;
    for (std::size_t i = 0; i < one.size(); ++i) differ += one[i] != zero[i] ? 1 : 0;
    std::printf("campaign_new: %d of 16 songs differ between the two rules\n", differ);
    CHECK(differ > 0);
    fs::remove_all(root, ec);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(owned_bars_check, int argc, char** argv) {
    const std::string name = argc > 1 ? argv[1] : "";
    fixtures = argc > 2 ? argv[2] : "";
    work = argc > 3 ? argv[3] : "";
    const std::vector<std::pair<std::string, int (*)()>> cases{{"rule", rule},           {"fit", fit},   {"patch", patch}, {"region", region}, {"check", check},
                                                               {"selection", selection}, {"ways", ways}, {"locks", locks}, {"stored", stored},
                                                               {"verb", verb},           {"evolve", evolve}, {"proposal", proposal}, {"candidate", candidate},
                                                               {"campaign", campaign}, {"campaign_new", campaignNew}};
    for (const auto& [id, run] : cases) {
        if (id != name) continue;
        if (run()) return 1;
        std::printf("owned_bars_check %s: OK\n", name.c_str());
        return 0;
    }
    std::fprintf(stderr, "owned_bars_check: unknown case '%s'\n", name.c_str());
    return 2;
}
