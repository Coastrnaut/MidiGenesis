// Qt-free MG-1384 fair A/B pair check (memory store, offline only): the two stored job records hold the same seed as
// the request, the same track, bars and starting version; the same request in a fresh song gives the same notes for
// both sides; a pair with another seed, another track or a candidate without a job record is called not fair with the
// reason, and so is every pair of methods that does not differ in exactly one setting; refused requests store nothing; the branch head never changes.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <utility>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/fair_ab.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define FA_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

constexpr Tick kBar = mgtest::kModeBar;

// The 20-bar mode song (bass) with chords and a lead line.
Composition pairSong() {
    Composition c = mgtest::modeSong();
    Track keys;
    keys.id = c.allocateId();
    keys.name = "Keys";
    keys.role = TrackRole::Chords;
    keys.channel = 1;
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    lead.channel = 2;
    for (int b = 0; b < 20; ++b) {
        for (int p : {60, 64, 67}) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar;
            n.duration = kBar;
            n.pitch = p;
            keys.notes.push_back(n);
        }
        for (int k = 0; k < 4; ++k) {
            Note n;
            n.id = c.allocateId();
            n.start = b * kBar + k * kBar / 4;
            n.duration = kBar / 4;
            n.pitch = 72 + (b + 2 * k) % 5;
            lead.notes.push_back(n);
        }
    }
    c.tracks.push_back(keys);
    c.tracks.push_back(lead);
    return c;
}

struct World {
    MemoryWorkspaceStore store;
    IdGenerator ids;
    std::optional<WorkspaceService> song;
    std::optional<SessionService> sessions;
    std::string error;
    World() {
        song.emplace(WorkspaceService::create(store, "pair", ids).take());
        auto person = DocumentBridge::attach(*song).take();
        if (!person.edit(pairSong(), "seed").ok()) error = "seed edit";
        sessions.emplace(store, ids, mgtest::StepClock{});
    }
    std::string head() { return song->snapshot("main").value().revision.id.str(); }
    std::size_t events() { return store.read().value()->events(100000).value().size(); }
    StableId track(const std::string& name) {
        for (const auto& t : song->snapshot("main").value().envelope.score.tracks)
            if (t.name == name) return t.id;
        return 0;
    }
    Result<FairPair> make(const FairPairRequest& r) { return makeFairPair(*song, *sessions, "main", r, TaskActor::user(), ids, mgtest::StepClock{}); }
    CandidateOrigin origin(const std::string& hash) { return candidateOrigin(*song, *sessions, hash).value(); }
    std::string notes(const std::string& hash) {  // the bytes that matter to the ear, without ids
        std::string out;
        for (const auto& t : loadCandidate(*song, hash).value().envelope.score.tracks) {
            out += t.name + ":";
            for (const auto& n : t.notes)
                out += std::to_string(n.start) + "," + std::to_string(n.duration) + "," + std::to_string(n.pitch) + "," + std::to_string(n.velocity) + ";";
        }
        return out;
    }
};

std::string seedLocked() {
    World w;
    FA_CHECK(w.error.empty());
    const std::string before = w.head();
    FairPairRequest r;
    r.track = w.track("Lead");
    r.fromBar = 5;
    r.toBar = 8;
    r.seed = 7;
    auto p = w.make(r);
    if (!p.ok()) return p.error().code + ": " + p.error().message;
    FA_CHECK(p.value().a != p.value().b);
    FA_CHECK(p.value().seed == 7);
    const auto a = w.origin(p.value().a), b = w.origin(p.value().b);
    FA_CHECK(a.recorded && b.recorded);
    FA_CHECK(a.seed == 7 && b.seed == 7);
    FA_CHECK(a.tracks == std::vector<std::string>{"Lead"} && b.tracks == a.tracks);
    FA_CHECK(!a.wholeSong && a.fromBar == 5 && a.toBar == 8 && b.fromBar == 5 && b.toBar == 8);
    FA_CHECK(a.baseRevision == before && b.baseRevision == before);
    FA_CHECK(a.text("A") == "A: seed 7, track Lead, bars 5-8, plain generation");
    FA_CHECK(b.text("B") == "B: seed 7, track Lead, bars 5-8, fits the other tracks");
    const auto v = judgeFairness(a, b);
    FA_CHECK(v.fair && v.text() == "Fair pair: same seed, track, bars and starting version, and one setting differs.");
    FA_CHECK(w.head() == before);
    // Only the chosen track in the chosen bars may differ from the song.
    const Composition song = w.song->snapshot("main").value().envelope.score;
    for (const auto& hash : {p.value().a, p.value().b}) {
        const Composition c = loadCandidate(*w.song, hash).value().envelope.score;
        for (std::size_t t = 0; t < song.tracks.size(); ++t) {
            if (song.tracks[t].name == "Lead") continue;
            FA_CHECK(c.tracks[t].notes == song.tracks[t].notes);
        }
    }
    // The same request in a fresh song gives the same notes for both sides.
    World again;
    auto q = again.make(FairPairRequest{again.track("Lead"), 5, 8, 7, FairSetting::FitsTracks});
    FA_CHECK(q.ok());
    FA_CHECK(again.notes(q.value().a) == w.notes(p.value().a));
    FA_CHECK(again.notes(q.value().b) == w.notes(p.value().b));
    FA_CHECK(q.value().sameNotes == p.value().sameNotes);
    return {};
}

std::string wholeSong() {
    World w;
    FairPairRequest r;
    r.track = w.track("Bass");
    r.seed = 3;
    auto p = w.make(r);
    if (!p.ok()) return p.error().code + ": " + p.error().message;
    const auto a = w.origin(p.value().a);
    FA_CHECK(a.wholeSong && a.text("A") == "A: seed 3, track Bass, whole song, plain generation");
    FA_CHECK(judgeFairness(a, w.origin(p.value().b)).fair);
    return {};
}

std::string unfair() {
    World w;
    auto one = w.make(FairPairRequest{w.track("Lead"), 5, 8, 7, FairSetting::FitsTracks});
    auto two = w.make(FairPairRequest{w.track("Lead"), 5, 8, 8, FairSetting::FitsTracks});
    auto bass = w.make(FairPairRequest{w.track("Bass"), 5, 8, 7, FairSetting::FitsTracks});
    FA_CHECK(one.ok() && two.ok() && bass.ok());
    const auto v = judgeFairness(w.origin(one.value().a), w.origin(two.value().b));
    FA_CHECK(!v.fair && v.text() == "Not a fair pair: the seeds differ.");
    const auto t = judgeFairness(w.origin(one.value().a), w.origin(bass.value().b));
    FA_CHECK(!t.fair && t.text() == "Not a fair pair: the tracks differ.");
    // A candidate that no job made has no recorded seed.
    auto sid = mgtest::createModeSession(*w.sessions, SessionMode::Guided, "main");
    FA_CHECK(sid.ok());
    auto scripted = mgtest::produceCandidate(*w.song, *w.sessions, sid.value(), "bass@s01", "main");
    FA_CHECK(scripted.ok());
    const auto none = w.origin(scripted.value().recordHash);
    FA_CHECK(!none.recorded && none.text("B") == "B: no seed recorded");
    const auto n = judgeFairness(w.origin(one.value().a), none);
    FA_CHECK(!n.fair && n.text() == "Not a fair pair: no seed is recorded for B.");
    return {};
}

// Every combination of two methods, and one case for each recorded fact that differs.
std::string combinations() {
    using M = SideMethod;
    auto side = [](M made, const char* words) {
        CandidateOrigin o;
        o.recorded = o.wholeSong = true;
        o.seed = 7;
        o.tracks = {"Lead"};
        o.baseRevision = "rev";
        o.made = made;
        o.method = words;
        return o;
    };
    const auto plain = side(M::Plain, "plain generation"), fits = side(M::FitsTracks, "fits the other tracks"),
               motif = side(M::FitsTracksMotif, "fits the other tracks and repeats the song's motif"), other = side(M::Other, "model x");
    FA_CHECK(judgeFairness(plain, fits).fair && judgeFairness(fits, plain).fair);
    FA_CHECK(judgeFairness(fits, motif).fair && judgeFairness(motif, fits).fair);
    const std::string same = "Not a fair pair: both sides were made the same way.";
    FA_CHECK(judgeFairness(plain, plain).text() == same && judgeFairness(fits, fits).text() == same && judgeFairness(motif, motif).text() == same);
    const std::string two = "Not a fair pair: two settings differ (fitting the other tracks and repeating the motif).";
    FA_CHECK(judgeFairness(plain, motif).text() == two && judgeFairness(motif, plain).text() == two);
    for (const auto& known : {plain, fits, motif}) {
        FA_CHECK(judgeFairness(other, known).text() == "Not a fair pair: A was made in another way (model x).");
        FA_CHECK(judgeFairness(known, other).text() == "Not a fair pair: B was made in another way (model x).");
    }
    FA_CHECK(judgeFairness(other, other).text() == "Not a fair pair: A was made in another way (model x), B was made in another way (model x).");
    auto wrong = [&](auto change) {
        auto b = fits;
        change(b);
        return judgeFairness(plain, b).text();
    };
    FA_CHECK(wrong([](CandidateOrigin& o) { o.seed = 8; }) == "Not a fair pair: the seeds differ.");
    FA_CHECK(wrong([](CandidateOrigin& o) { o.tracks = {"Bass"}; }) == "Not a fair pair: the tracks differ.");
    FA_CHECK(wrong([](CandidateOrigin& o) { o.wholeSong = false, o.fromBar = 1, o.toBar = 4; }) == "Not a fair pair: the bars differ.");
    FA_CHECK(wrong([](CandidateOrigin& o) { o.baseRevision = "new"; }) == "Not a fair pair: the starting versions differ.");
    FA_CHECK(wrong([](CandidateOrigin& o) { o.recorded = false; }) == "Not a fair pair: no seed is recorded for B.");
    return {};
}

// The motif setting is compared with "fits the other tracks"; the plain version is kept and is not a side.
std::string motifOnly() {
    World w;
    const std::string head = w.head();
    auto p = w.make(FairPairRequest{w.track("Lead"), 5, 8, 7, FairSetting::FitsTracksMotif});
    if (!p.ok()) return p.error().code + ": " + p.error().message;
    const auto a = w.origin(p.value().a), b = w.origin(p.value().b), plain = w.origin(p.value().plain);
    FA_CHECK(a.made == SideMethod::FitsTracks && b.made == SideMethod::FitsTracksMotif && plain.made == SideMethod::Plain);
    FA_CHECK(a.seed == 7 && b.seed == 7 && judgeFairness(a, b).fair && !judgeFairness(plain, b).fair);
    FA_CHECK(w.head() == head);
    auto q = w.make(FairPairRequest{w.track("Lead"), 5, 8, 7, FairSetting::FitsTracks});
    FA_CHECK(q.ok() && q.value().plain.empty() && w.notes(q.value().b) == w.notes(p.value().a));
    return {};
}

// The store keeps equal notes once. A candidate that is the result of two jobs still counts as both sides of a fair pair.
std::string equalNotes() {
    World w;
    auto p = w.make(FairPairRequest{w.track("Lead"), 5, 8, 7, FairSetting::FitsTracks});
    if (!p.ok()) return p.error().code + ": " + p.error().message;
    VariantJobService jobs(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    VariantJobSpec spec;
    spec.task = p.value().task;
    spec.count = 1;
    spec.baseSeed = 7;
    spec.tracks = {"Lead"};
    spec.model = "native, fits the other tracks and repeats the song's motif";
    auto job = jobs.request(spec, TaskActor::user());
    FA_CHECK(job.ok());
    NativeVariantOptions fits;  // the motif changes nothing here: the generator makes the notes of side B once more
    fits.contextAware = true;
    auto ran = jobs.run(job.value().id, nativeVariantGenerator(fits), TaskActor::user());
    FA_CHECK(ran.ok() && ran.value().rows.front().result && ran.value().rows.front().result->candidate == p.value().b);
    auto both = pairOrigins(*w.song, *w.sessions, p.value().b, p.value().b);
    FA_CHECK(both.ok());
    FA_CHECK(both.value().first.made == SideMethod::FitsTracks && both.value().second.made == SideMethod::FitsTracksMotif);
    FA_CHECK(judgeFairness(both.value().first, both.value().second).fair);
    FA_CHECK(w.origin(p.value().b).made == SideMethod::FitsTracks);
    return {};
}

std::string refusals() {
    World w;
    const std::size_t events = w.events();
    const std::string head = w.head();
    auto track = w.make(FairPairRequest{999999, 0, 0, 1, FairSetting::FitsTracks});
    FA_CHECK(!track.ok() && track.error().code == "fair_ab.track");
    for (const auto& [from, to] : {std::pair{0, 4}, std::pair{6, 5}, std::pair{18, 99}}) {
        auto bars = w.make(FairPairRequest{w.track("Lead"), from, to, 1, FairSetting::FitsTracks});
        FA_CHECK(!bars.ok() && bars.error().code == "fair_ab.bars");
    }
    auto seed = w.make(FairPairRequest{w.track("Lead"), 5, 8, 1ull << 60, FairSetting::FitsTracks});
    FA_CHECK(!seed.ok() && seed.error().code == "ctx.seed");
    FA_CHECK(w.events() == events && w.head() == head);
    // Two tracks with one name: the records could not tell them apart.
    auto person = DocumentBridge::attach(*w.song).take();
    Composition twice = w.song->snapshot("main").value().envelope.score;
    for (auto& t : twice.tracks)
        if (t.name == "Keys") t.name = "Lead";
    FA_CHECK(person.edit(twice, "same name").ok());
    const std::size_t after = w.events();
    auto name = w.make(FairPairRequest{w.track("Lead"), 5, 8, 1, FairSetting::FitsTracks});
    FA_CHECK(!name.ok() && name.error().code == "fair_ab.track_name" && name.error().message.find("'Lead'") != std::string::npos);
    FA_CHECK(w.events() == after);
    return {};
}

}  // namespace

MG_TEST_MAIN(fair_ab_check) {
    struct Case {
        const char* name;
        std::string (*run)();
    };
    static const Case cases[] = {{"seed locked", seedLocked}, {"whole song", wholeSong}, {"not fair", unfair},
                                 {"combinations", combinations}, {"motif only", motifOnly}, {"equal notes", equalNotes}, {"refusals", refusals}};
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
        std::printf("fair_ab_check: %d case(s) failed\n", failed);
        return 1;
    }
    std::printf("fair_ab_check: OK\n");
    return 0;
}
