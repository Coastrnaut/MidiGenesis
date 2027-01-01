// Qt-free MG-1384 fair A/B pair check (memory store, offline only): the two stored job records hold the same seed as
// the request, the same track, bars and starting version; the same request in a fresh song gives the same notes for
// both sides; a pair with another seed, another track or a candidate without a job record is called not fair with the
// reason, and so is every pair of methods that does not differ in exactly one setting; refused requests store nothing; the branch head never changes.
// Amendment 001: a setting that has nothing to work with is refused before anything is stored; records with the old names
// open, show the new ones and hold the same notes.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>
#include <utility>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/contextual_actions.h"
#include "midigenesis/orchestration/fair_ab.h"
#include "session_mode_fixture.h"

using namespace mg;
using namespace mg::orch;
using namespace mg::ws;

#define FA_CHECK(x) do { if (!(x)) return std::string("check failed: ") + #x + " (line " + std::to_string(__LINE__) + ")"; } while (0)

namespace {

constexpr Tick kBar = mgtest::kModeBar;

// The 20-bar mode song (bass) with a chord in every bar and a lead line whose last note in bars 4 and 16 is held into the
// next bar. Without these two "joins the bars around it" finds nothing to change.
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
    for (auto& n : lead.notes) {
        for (const int bar : {4, 16}) {
            if (n.start == bar * kBar - kBar / 4) n.duration = kBar / 2;
            if (n.start == bar * kBar) n.start += kBar / 4, n.duration = kBar / 8;  // room for the held note
        }
    }
    c.chords.clear();
    const char* names[] = {"C", "F", "G", "Am"};
    const std::vector<int> tones[] = {{0, 4, 7}, {5, 9, 0}, {7, 11, 2}, {9, 0, 4}};
    for (int b = 0; b < 20; ++b) {
        ChordEvent ch;
        ch.start = b * kBar;
        ch.duration = kBar;
        ch.symbol = names[b % 4];
        ch.root = tones[b % 4][0];
        ch.pitchClasses = tones[b % 4];
        c.chords.push_back(ch);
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
    FA_CHECK(!p.value().sameNotes);
    FA_CHECK(p.value().seed == 7);
    const auto a = w.origin(p.value().a), b = w.origin(p.value().b);
    FA_CHECK(a.recorded && b.recorded);
    FA_CHECK(a.seed == 7 && b.seed == 7);
    FA_CHECK(a.tracks == std::vector<std::string>{"Lead"} && b.tracks == a.tracks);
    FA_CHECK(!a.wholeSong && a.fromBar == 5 && a.toBar == 8 && b.fromBar == 5 && b.toBar == 8);
    FA_CHECK(a.baseRevision == before && b.baseRevision == before);
    FA_CHECK(a.text("A") == "A: seed 7, track Lead, bars 5-8, plain generation");
    FA_CHECK(b.text("B") == "B: seed 7, track Lead, bars 5-8, joins the bars around it");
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
    auto q = again.make(FairPairRequest{again.track("Lead"), 5, 8, 7, FairSetting::JoinsBars});
    FA_CHECK(q.ok());
    FA_CHECK(again.notes(q.value().a) == w.notes(p.value().a));
    FA_CHECK(again.notes(q.value().b) == w.notes(p.value().b));
    FA_CHECK(q.value().sameNotes == p.value().sameNotes);
    return {};
}

// One side as the version before amendment 001 stored it: the plain action, then a job with the old label on the same task.
struct OldSides {
    std::string plain, set, error;
};
OldSides oldRecord(World& w, const std::string& track, int from, int to, std::uint64_t seed, bool motif) {
    OldSides out;
    const bool whole = from == 0 && to == 0;
    ContextActionRequest q;
    q.action = ContextActionKind::Regenerate;
    q.target = whole ? ContextTargetKind::Track : ContextTargetKind::Section;
    q.context.surface = ContextSurface::Timeline;
    q.context.tracks = {w.track(track)};
    q.context.activeTrack = w.track(track);
    q.context.fromBar = from;
    q.context.toBar = to;
    q.seed = seed;
    ContextActionService actions(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    auto preview = actions.preview("main", q, false);
    if (!preview.ok()) return out.error = preview.error().message, out;
    auto made = actions.create("main", q, preview.value().digest, TaskActor::user());
    if (!made.ok() || made.value().candidates.empty()) return out.error = "the plain side", out;
    out.plain = made.value().candidates.front();
    VariantJobService jobs(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    VariantJobSpec spec;
    spec.task = made.value().task;
    spec.count = 1;
    spec.baseSeed = seed;
    spec.tracks = {track};
    spec.model = motif ? "native, fits the other tracks and repeats the song's motif" : "native, fits the other tracks";
    auto job = jobs.request(spec, TaskActor::user());
    if (!job.ok()) return out.error = job.error().message, out;
    NativeVariantOptions options;
    options.contextAware = true;
    options.motif = motif;
    auto ran = jobs.run(job.value().id, nativeVariantGenerator(options), TaskActor::user());
    if (!ran.ok() || !ran.value().rows.front().result || ran.value().rows.front().result->outcome != VariantOutcome::Stored) return out.error = "the job", out;
    out.set = ran.value().rows.front().result->candidate;
    return out;
}

// Records with the old names open, show the new ones, are judged as before and hold the notes that the new request makes.
std::string oldRecords() {
    for (const bool motif : {false, true}) {
        World before, now;
        const OldSides old = oldRecord(before, "Lead", 5, 8, 7, motif);
        FA_CHECK(old.error.empty());
        const auto set = before.origin(old.set);
        FA_CHECK(set.made == (motif ? SideMethod::JoinsBarsMotif : SideMethod::JoinsBars));
        FA_CHECK(set.text("B") == std::string("B: seed 7, track Lead, bars 5-8, joins the bars around it") + (motif ? " and repeats the motif of the bar before" : ""));
        FA_CHECK(judgeFairness(before.origin(old.plain), set).fair == !motif);
        auto p = now.make(FairPairRequest{now.track("Lead"), 5, 8, 7, motif ? FairSetting::JoinsBarsMotif : FairSetting::JoinsBars});
        FA_CHECK(p.ok());
        FA_CHECK(now.notes(p.value().b) == before.notes(old.set));
        FA_CHECK(now.notes(motif ? p.value().plain : p.value().a) == before.notes(old.plain));
    }
    // A whole song with the setting can't be asked for any more, but an old one is shown as what it was.
    for (const bool motif : {false, true}) {
        World w;
        const OldSides old = oldRecord(w, "Bass", 0, 0, 3, motif);
        FA_CHECK(old.error.empty());
        auto both = pairOrigins(*w.song, *w.sessions, old.plain, old.set);
        FA_CHECK(both.ok());
        const auto& [a, b] = both.value();
        FA_CHECK(a.wholeSong && a.text("A") == "A: seed 3, track Bass, whole song, plain generation");
        FA_CHECK(b.wholeSong && b.seed == 3);
        // The setting changed nothing, so both sides are one candidate; the job with the setting is read from its own record.
        FA_CHECK(old.plain == old.set);
        if (!motif)
            FA_CHECK(b.text("B") == "B: seed 3, track Bass, whole song, joins the bars around it (this changed nothing: the whole song has no bars around it)" &&
                     judgeFairness(a, b).fair);
    }
    return {};
}

// Nothing to work with: refused with what to do, and nothing is stored.
std::string nothingToJoin() {
    World w;
    const std::size_t events = w.events();
    const std::string head = w.head();
    auto refused = [&](const std::string& track, int from, int to, FairSetting setting, const std::string& code, const std::string& words) {
        const FairPairRequest r{w.track(track), from, to, 3, setting};
        const auto p = w.make(r);
        const auto can = checkFairRequest(w.song->snapshot("main").value().envelope.score, r);
        return !p.ok() && p.error().code == code && p.error().message.find(words) != std::string::npos && !can.ok() && can.error().message == p.error().message;
    };
    const std::string wholeWords = "the whole song has no bars around it to join; choose bars with a bar before or after them, or make the track again without this setting";
    for (const FairSetting s : {FairSetting::JoinsBars, FairSetting::JoinsBarsMotif}) {
        FA_CHECK(refused("Bass", 0, 0, s, "fair_ab.no_bars_around", wholeWords));
        FA_CHECK(refused("Bass", 1, 20, s, "fair_ab.no_bars_around", wholeWords));
    }
    FA_CHECK(refused("Lead", 1, 4, FairSetting::JoinsBarsMotif, "fair_ab.no_motif", "start at a later bar or choose 'joins the bars around it'"));
    FA_CHECK(refused("Bass", 5, 8, FairSetting::JoinsBarsMotif, "fair_ab.no_motif", "bar 4 has fewer than two notes of the track 'Bass'"));
    FA_CHECK(w.events() == events && w.head() == head);
    // One neighbour is enough to join: the bar after at the start of the song, the bar before at its end.
    for (const auto& [from, to] : {std::pair{1, 4}, std::pair{17, 20}}) FA_CHECK(w.make(FairPairRequest{w.track("Keys"), from, to, 3, FairSetting::JoinsBars}).ok());
    // Empty neighbours: no note begins and no chord stands in bars 4 and 9.
    Composition gap = w.song->snapshot("main").value().envelope.score;
    std::erase_if(gap.chords, [](const ChordEvent& ch) { return ch.start / kBar == 3 || ch.start / kBar == 8; });
    for (auto& t : gap.tracks) std::erase_if(t.notes, [](const Note& n) { return n.start / kBar == 3 || n.start / kBar == 8; });
    const auto can = checkFairRequest(gap, FairPairRequest{gap.tracks.back().id, 5, 8, 3, FairSetting::JoinsBars});
    FA_CHECK(!can.ok() && can.error().code == "fair_ab.no_bars_around" && can.error().message.find("hold no notes and no chords") != std::string::npos);
    return {};
}

std::string unfair() {
    World w;
    auto one = w.make(FairPairRequest{w.track("Lead"), 5, 8, 7, FairSetting::JoinsBars});
    auto two = w.make(FairPairRequest{w.track("Lead"), 5, 8, 8, FairSetting::JoinsBars});
    auto keys = w.make(FairPairRequest{w.track("Keys"), 5, 8, 7, FairSetting::JoinsBars});
    FA_CHECK(one.ok() && two.ok() && keys.ok() && keys.value().a != keys.value().b);
    const auto v = judgeFairness(w.origin(one.value().a), w.origin(two.value().b));
    FA_CHECK(!v.fair && v.text() == "Not a fair pair: the seeds differ.");
    const auto t = judgeFairness(w.origin(one.value().a), w.origin(keys.value().b));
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
    const auto plain = side(M::Plain, "plain generation"), fits = side(M::JoinsBars, "joins the bars around it"),
               motif = side(M::JoinsBarsMotif, "joins the bars around it and repeats the motif of the bar before"), other = side(M::Other, "model x");
    FA_CHECK(judgeFairness(plain, fits).fair && judgeFairness(fits, plain).fair);
    FA_CHECK(judgeFairness(fits, motif).fair && judgeFairness(motif, fits).fair);
    const std::string same = "Not a fair pair: both sides were made the same way.";
    FA_CHECK(judgeFairness(plain, plain).text() == same && judgeFairness(fits, fits).text() == same && judgeFairness(motif, motif).text() == same);
    const std::string two = "Not a fair pair: two settings differ (joining the bars around it and repeating the motif).";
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

// The motif setting is compared with "joins the bars around it"; the plain version is kept and is not a side.
std::string motifOnly() {
    World w;
    const std::string head = w.head();
    auto p = w.make(FairPairRequest{w.track("Lead"), 5, 8, 7, FairSetting::JoinsBarsMotif});
    if (!p.ok()) return p.error().code + ": " + p.error().message;
    const auto a = w.origin(p.value().a), b = w.origin(p.value().b), plain = w.origin(p.value().plain);
    FA_CHECK(a.made == SideMethod::JoinsBars && b.made == SideMethod::JoinsBarsMotif && plain.made == SideMethod::Plain);
    FA_CHECK(a.seed == 7 && b.seed == 7 && judgeFairness(a, b).fair && !judgeFairness(plain, b).fair);
    FA_CHECK(w.head() == head);
    FA_CHECK(p.value().motifReport.starts_with("Motif of the bar before: ") && p.value().motifReport.find("placed") != std::string::npos);  // MG-1062 FR-007
    auto q = w.make(FairPairRequest{w.track("Lead"), 5, 8, 7, FairSetting::JoinsBars});
    FA_CHECK(q.ok() && q.value().motifReport.empty() && q.value().plain.empty() && w.notes(q.value().b) == w.notes(p.value().a));
    return {};
}

// The store keeps equal notes once. A candidate that is the result of two jobs still counts as both sides of a fair pair.
std::string equalNotes() {
    World w;
    auto p = w.make(FairPairRequest{w.track("Lead"), 5, 8, 7, FairSetting::JoinsBars});
    if (!p.ok()) return p.error().code + ": " + p.error().message;
    VariantJobService jobs(*w.song, *w.sessions, w.ids, mgtest::StepClock{});
    VariantJobSpec spec;
    spec.task = p.value().task;
    spec.count = 1;
    spec.baseSeed = 7;
    spec.tracks = {"Lead"};
    spec.model = "native, joins the bars around it and repeats the motif of the bar before";
    auto job = jobs.request(spec, TaskActor::user());
    FA_CHECK(job.ok());
    NativeVariantOptions fits;  // the motif changes nothing here: the generator makes the notes of side B once more
    fits.contextAware = true;
    auto ran = jobs.run(job.value().id, nativeVariantGenerator(fits), TaskActor::user());
    FA_CHECK(ran.ok() && ran.value().rows.front().result && ran.value().rows.front().result->candidate == p.value().b);
    auto both = pairOrigins(*w.song, *w.sessions, p.value().b, p.value().b);
    FA_CHECK(both.ok());
    FA_CHECK(both.value().first.made == SideMethod::JoinsBars && both.value().second.made == SideMethod::JoinsBarsMotif);
    FA_CHECK(judgeFairness(both.value().first, both.value().second).fair);
    FA_CHECK(w.origin(p.value().b).made == SideMethod::JoinsBars);
    return {};
}

std::string refusals() {
    World w;
    const std::size_t events = w.events();
    const std::string head = w.head();
    auto track = w.make(FairPairRequest{999999, 0, 0, 1, FairSetting::JoinsBars});
    FA_CHECK(!track.ok() && track.error().code == "fair_ab.track");
    for (const auto& [from, to] : {std::pair{0, 4}, std::pair{6, 5}, std::pair{18, 99}}) {
        auto bars = w.make(FairPairRequest{w.track("Lead"), from, to, 1, FairSetting::JoinsBars});
        FA_CHECK(!bars.ok() && bars.error().code == "fair_ab.bars");
    }
    auto seed = w.make(FairPairRequest{w.track("Lead"), 5, 8, 1ull << 60, FairSetting::JoinsBars});
    FA_CHECK(!seed.ok() && seed.error().code == "ctx.seed");
    FA_CHECK(w.events() == events && w.head() == head);
    // Two tracks with one name: the records could not tell them apart.
    auto person = DocumentBridge::attach(*w.song).take();
    Composition twice = w.song->snapshot("main").value().envelope.score;
    for (auto& t : twice.tracks)
        if (t.name == "Keys") t.name = "Lead";
    FA_CHECK(person.edit(twice, "same name").ok());
    const std::size_t after = w.events();
    auto name = w.make(FairPairRequest{w.track("Lead"), 5, 8, 1, FairSetting::JoinsBars});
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
    static const Case cases[] = {{"seed locked", seedLocked}, {"old records", oldRecords}, {"nothing to join", nothingToJoin}, {"not fair", unfair},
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
