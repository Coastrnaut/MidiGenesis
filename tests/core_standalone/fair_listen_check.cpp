// MG-3560 core.fair_listen: the fair-pair settings that listen to the other tracks (memory store, offline only). One case per
// label that fails before and passes after:
//   "fits the other tracks": on the whole song, side A (the plain version, as before this feature) has a new note that
//   clashes (1 or 11 semitones modulo 12) with Keys or Bass sounding at the same time; side B has none.
//   "repeats the song's motif": on the whole song with four sections, side A (fits the other tracks) opens fewer than four
//   sections with the motif of the Lead's first bar (its rhythm and steps); side B opens all four, still without a clash.
// Also: the records name the methods and the verdict is fair; plain against the motif, and an old setting against a new one,
// are not fair; the refusals (drum track, nothing to listen to, no motif) store nothing; the branch head never changes.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/generators/listen_context.h"
#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/fair_ab.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define FL_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

constexpr Tick kBar = mgtest::kModeBar;
constexpr int kBars = 20;

Note note(Composition& c, Tick start, Tick duration, int pitch) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    return n;
}

// 20 bars of C: Keys hold C, E and G, the bass holds C, four sections of five bars. The Lead's first bar is its motif
// (C E G E in quarters); its other bars walk the scale. Drums play on every beat.
Composition listenSong() {
    Composition c = mgtest::modeSong();
    c.sections = {{"a", "verse", 0, 5, 0.5, 0.5, false}, {"b", "chorus", 5, 5, 0.6, 0.6, false},
                  {"c", "verse", 10, 5, 0.5, 0.5, false}, {"d", "chorus", 15, 5, 0.7, 0.6, false}};
    Track& bass = c.tracks[0];
    bass.notes.clear();
    Track keys, lead, drums;
    keys.id = c.allocateId();
    keys.name = "Keys";
    keys.role = TrackRole::Chords;
    keys.channel = 1;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 2;
    drums.id = c.allocateId();
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = 9;
    const int motif[] = {72, 76, 79, 76};
    const int walk[] = {72, 74, 76, 77, 79, 81, 83};
    for (int b = 0; b < kBars; ++b) {
        bass.notes.push_back(note(c, b * kBar, kBar, 36));
        for (int p : {60, 64, 67}) keys.notes.push_back(note(c, b * kBar, kBar, p));
        for (int k = 0; k < 4; ++k) {
            lead.notes.push_back(note(c, b * kBar + k * kBar / 4, kBar / 4, b == 0 ? motif[k] : walk[(b + 3 * k) % 7]));
            drums.notes.push_back(note(c, b * kBar + k * kBar / 4, kBar / 8, 36));
        }
    }
    c.chords.clear();
    for (int b = 0; b < kBars; ++b) {
        ChordEvent ch;
        ch.start = b * kBar;
        ch.duration = kBar;
        ch.symbol = "C";
        ch.root = 0;
        ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    c.tracks.push_back(keys);
    c.tracks.push_back(lead);
    c.tracks.push_back(drums);
    return c;
}

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::string error;
    explicit World(const Composition& start = listenSong()) {
        song.emplace(WorkspaceService::create(store, "listen", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        if (!person.edit(start, "seed").ok()) error = "seed edit";
        sessions.emplace(store, ids, mgtest::StepClock{});
    }
    std::string head() { return song->snapshot("main").value().revision.id.str(); }
    std::size_t events() { return store.read().value()->events(100000).value().size(); }
    Composition score() { return song->snapshot("main").value().envelope.score; }
    StableId track(const std::string& name) {
        for (const auto& t : score().tracks)
            if (t.name == name) return t.id;
        return 0;
    }
    Result<FairPair> make(const FairPairRequest& r) { return makeFairPair(*song, *sessions, "main", r, TaskActor::user(), ids, mgtest::StepClock{}); }
    Composition candidate(const std::string& hash) { return loadCandidate(*song, hash).value().envelope.score; }
};

const Track* named(const Composition& c, const std::string& name) {
    for (const auto& t : c.tracks)
        if (t.name == name) return &t;
    return nullptr;
}

// Clashes of the Lead's notes with the tracks it listens to, in a candidate (the whole song is new).
int leadClashes(const Composition& c) {
    const Track* lead = named(c, "Lead");
    return lead ? edit::countClashes(lead->notes, edit::listenedTracks(c, lead->id)) : -1;
}

// Section starts whose Lead notes open with the motif's onsets and steps (any shift).
int motifOpenings(const Composition& c) {
    const int offsets[] = {0, 1, 2, 3}, steps[] = {0, 4, 7, 4};
    const Track* lead = named(c, "Lead");
    int found = 0;
    for (const auto& s : c.sections) {
        const Tick at = s.startBar * kBar;
        auto pitchAt = [&](Tick t) {
            int p = -1;
            for (const auto& n : lead->notes)
                if (n.start == t) p = p < 0 ? n.pitch : -2;  // two notes at once is not the motif
            return p;
        };
        const int first = pitchAt(at);
        bool all = first >= 0;
        for (int i = 1; i < 4 && all; ++i) all = pitchAt(at + offsets[i] * kBar / 4) == first + steps[i];
        if (all) ++found;
    }
    return found;
}

// "fits the other tracks": fails before (plain side A clashes), passes after (side B never does).
std::string fitsTheOtherTracks() {
    World w;
    FL_CHECK(w.error.empty());
    const std::string before = w.head();
    // The first seed whose plain version clashes; the claim is about any seed, the case needs one that shows the difference.
    for (std::uint64_t seed = 1; seed <= 40; ++seed) {
        auto p = w.make(FairPairRequest{w.track("Lead"), 0, 0, seed, FairSetting::Listens});
        if (!p.ok()) return p.error().code + ": " + p.error().message;
        const Composition a = w.candidate(p.value().a), b = w.candidate(p.value().b);
        FL_CHECK(leadClashes(b) == 0);  // after: never a clash
        if (leadClashes(a) == 0) continue;
        FL_CHECK(!p.value().sameNotes && p.value().plain.empty());
        const auto origins = pairOrigins(*w.song, *w.sessions, p.value().a, p.value().b);
        FL_CHECK(origins.ok());
        const auto& [oa, ob] = origins.value();
        FL_CHECK(oa.made == SideMethod::Plain && ob.made == SideMethod::Listens);
        FL_CHECK(oa.text("A") == "A: seed " + std::to_string(seed) + ", track Lead, whole song, plain generation");
        FL_CHECK(ob.text("B") == "B: seed " + std::to_string(seed) + ", track Lead, whole song, fits the other tracks");
        FL_CHECK(judgeFairness(oa, ob).fair);
        // Only the Lead may differ from the song.
        const Composition song = w.score();
        for (const auto& t : song.tracks)
            if (t.name != "Lead") FL_CHECK(named(b, t.name)->notes == t.notes);
        // The same request in a fresh song gives the same notes again.
        World again;
        auto q = again.make(FairPairRequest{again.track("Lead"), 0, 0, seed, FairSetting::Listens});
        FL_CHECK(q.ok() && again.candidate(q.value().b).tracks == b.tracks);
        FL_CHECK(w.head() == before);
        return {};
    }
    return "no seed in 1..40 gave a plain version that clashes";
}

// "repeats the song's motif": fails before (side A opens fewer than four sections with it), passes after (B opens all four).
std::string repeatsTheSongsMotif() {
    World w;
    FL_CHECK(w.error.empty());
    const std::string before = w.head();
    auto p = w.make(FairPairRequest{w.track("Lead"), 0, 0, 7, FairSetting::ListensMotif});
    if (!p.ok()) return p.error().code + ": " + p.error().message;
    const Composition a = w.candidate(p.value().a), b = w.candidate(p.value().b);
    FL_CHECK(!p.value().plain.empty() && p.value().plain != p.value().a);
    FL_CHECK(motifOpenings(a) < 4);
    FL_CHECK(motifOpenings(b) == 4);
    FL_CHECK(leadClashes(a) == 0 && leadClashes(b) == 0);
    const auto origins = pairOrigins(*w.song, *w.sessions, p.value().a, p.value().b);
    FL_CHECK(origins.ok());
    const auto& [oa, ob] = origins.value();
    FL_CHECK(oa.made == SideMethod::Listens && ob.made == SideMethod::ListensMotif);
    FL_CHECK(ob.text("B") == "B: seed 7, track Lead, whole song, fits the other tracks and repeats the song's motif");
    FL_CHECK(judgeFairness(oa, ob).fair);
    // On bars 6-14 the sections starting at bars 6 and 11 open with it.
    auto part = w.make(FairPairRequest{w.track("Lead"), 6, 14, 7, FairSetting::ListensMotif});
    FL_CHECK(part.ok());
    const Composition pb = w.candidate(part.value().b);
    FL_CHECK(motifOpenings(pb) >= 2);
    // Only the notes of bars 6-14 are new; the Lead's own notes outside them stay as they were (some of them clash).
    const Track* lead = named(pb, "Lead");
    std::vector<Note> fresh;
    for (const auto& n : lead->notes)
        if (n.start >= 5 * kBar && n.start < 14 * kBar) fresh.push_back(n);
    FL_CHECK(!fresh.empty() && edit::countClashes(fresh, edit::listenedTracks(pb, lead->id)) == 0);
    FL_CHECK(w.head() == before);
    return {};
}

// Verdicts across settings: only one setting may differ.
std::string notFair() {
    CandidateOrigin a, b;
    a.recorded = b.recorded = true;
    a.seed = b.seed = 3;
    a.tracks = b.tracks = {"Lead"};
    a.wholeSong = b.wholeSong = true;
    auto judge = [&](SideMethod x, std::string wx, SideMethod y, std::string wy) {
        a.made = x;
        a.method = std::move(wx);
        b.made = y;
        b.method = std::move(wy);
        return judgeFairness(a, b);
    };
    FL_CHECK(judge(SideMethod::Plain, "plain generation", SideMethod::Listens, "fits the other tracks").fair);
    FL_CHECK(judge(SideMethod::ListensMotif, "x", SideMethod::Listens, "y").fair);
    const auto plainMotif = judge(SideMethod::Plain, "plain generation", SideMethod::ListensMotif, "fits the other tracks and repeats the song's motif");
    FL_CHECK(!plainMotif.fair);
    FL_CHECK(plainMotif.text() ==
             "Not a fair pair: more than one setting differs (plain generation and fits the other tracks and repeats the song's motif).");
    const auto mixed = judge(SideMethod::JoinsBars, "joins the bars around it", SideMethod::Listens, "fits the other tracks");
    FL_CHECK(!mixed.fair && mixed.text() == "Not a fair pair: more than one setting differs (joins the bars around it and fits the other tracks).");
    // The MG-1384 sentence is unchanged.
    FL_CHECK(judge(SideMethod::Plain, "p", SideMethod::JoinsBarsMotif, "m").text() ==
             "Not a fair pair: two settings differ (joining the bars around it and repeating the motif).");
    return {};
}

// Refusals happen before anything is stored.
std::string refusals() {
    World w;
    const std::size_t events = w.events();
    const std::string head = w.head();
    auto refused = [&](const Composition& song, const std::string& track, FairSetting s, const std::string& code, const std::string& words) {
        StableId id = 0;
        for (const auto& t : song.tracks)
            if (t.name == track) id = t.id;
        const auto can = checkFairRequest(song, FairPairRequest{id, 0, 0, 3, s});
        return !can.ok() && can.error().code == code && can.error().message.find(words) != std::string::npos;
    };
    const Composition song = w.score();
    for (const FairSetting s : {FairSetting::Listens, FairSetting::ListensMotif})
        FL_CHECK(refused(song, "Drums", s, "fair_ab.drum_track", "is a drum track"));
    FL_CHECK(!w.make(FairPairRequest{w.track("Drums"), 0, 0, 3, FairSetting::Listens}).ok());
    // Nothing to listen to: every other pitched track muted.
    Composition alone = song;
    for (auto& t : alone.tracks)
        if (t.name != "Lead" && t.name != "Drums") t.muted = true;
    FL_CHECK(refused(alone, "Lead", FairSetting::Listens, "fair_ab.no_other_tracks", "nothing to fit to"));
    // No motif: the Lead has one note per bar.
    Composition thin = song;
    for (auto& t : thin.tracks)
        if (t.name == "Lead") std::erase_if(t.notes, [](const Note& n) { return n.start % kBar != 0; });
    FL_CHECK(refused(thin, "Lead", FairSetting::ListensMotif, "fair_ab.no_motif", "no bar with two notes"));
    FL_CHECK(checkFairRequest(thin, FairPairRequest{named(thin, "Lead")->id, 0, 0, 3, FairSetting::Listens}).ok());
    FL_CHECK(w.events() == events && w.head() == head);
    return {};
}

// The listening steps alone: a clashing note moves to the nearest fitting pitch, lower on a tie; none fits: left out.
std::string steps() {
    Composition c = listenSong();
    const auto listened = edit::listenedTracks(c, named(c, "Lead")->id);
    FL_CHECK(listened.size() == 2);  // Bass and Keys; not the Lead, not the drums
    std::vector<Note> fresh = {note(c, 0, 480, 73), note(c, 480, 480, 72)};  // C# clashes with C; C does not
    auto app = edit::fitToOtherTracks(fresh, listened, 60, 84);
    FL_CHECK(app.moved == 1 && app.leftOut == 0 && fresh[0].pitch == 72 && fresh[1].pitch == 72);
    std::vector<Note> boxed = {note(c, 0, 480, 71)};  // B: only 71 itself in range, and it clashes
    app = edit::fitToOtherTracks(boxed, listened, 71, 71);
    FL_CHECK(app.leftOut == 1 && boxed.empty());
    FL_CHECK(edit::isClash(61, 60) && edit::isClash(71, 60) && edit::isClash(49, 60) && !edit::isClash(67, 60) && !edit::isClash(72, 60));
    FL_CHECK(edit::songMotif(c, named(c, "Lead")->id).size() == 4);
    return {};
}

}  // namespace

MG_TEST_MAIN(fair_listen_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {{"fits the other tracks", fitsTheOtherTracks}, {"repeats the song's motif", repeatsTheSongsMotif},
                                 {"not fair", notFair}, {"refusals", refusals}, {"steps", steps}};
    int failed = 0;
    for (const auto& c : cases) {
        std::string err;
        try {
            err = c.run();
        } catch (const std::exception& e) {
            err = std::string("exception: ") + e.what();
        }
        std::printf("%s: %s\n", c.name, err.empty() ? "ok" : err.c_str());
        if (!err.empty()) ++failed;
    }
    if (failed) {
        std::printf("fair_listen_check: %d case(s) failed\n", failed);
        return 1;
    }
    std::printf("fair_listen_check: OK\n");
    return 0;
}
