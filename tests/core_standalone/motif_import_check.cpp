// Qt-free imported motif check (MG-1071, the refactor plan F16-b): links only mg_core. Argument: a work folder under the build
// tree; with "--write" after it, also writes import.mid and out.mid for MotifImportOracle.cmake.
// US1: a two-voice Lead + Bass SMF written by the test is imported; the default voice of an imported song refuses with
// motif.selection_ambiguous listing both voices (ranges and counts, no pitch list); the highest voice in bars 1-4 is the
// hook; Bass and Drums are regenerated around it and an answer is placed at bar 5 with the hook ids protected; no new
// note outside the scopes; not study-eligible.
// US2: a hard landing on degree 1 under a locked G7 -> motif.conflict naming the chord and tick; unlocked -> no refusal;
// a hard register -> motif.range; cancelling a pending development leaves head hash, note count and locks unchanged.
// US3: the audition pair: listen/A.mid and listen/B.mid of equal length, program 0, source velocities; form.txt with A,
// B, tie and neither; key/key.json with order and seed; a second write is refused with export.audition.exists.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/export/audition_pair.h"
#include "midigenesis/generators/motif_develop.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { if (res_.ok()) std::fprintf(stderr, "unexpected success\n"); else if (res_.error().code != (c)) std::fprintf(stderr, "code %s: %s\n", res_.error().code.c_str(), res_.error().message.c_str()); return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::gen::motif;
constexpr Tick kBar = 1920;

Note mk(Composition& c, Tick s, Tick d, int p, int v) {
    Note n; n.id = c.allocateId(); n.start = s; n.duration = d; n.pitch = p; n.velocity = v;
    return n;
}

// The owned synthetic two-voice source (hook_golden.txt is its top voice).
std::vector<std::uint8_t> sourceSmf() {
    Composition c;
    c.timeMap.setTempo(0, 110.0);
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    Track lead; lead.id = c.allocateId(); lead.name = "Lead"; lead.role = TrackRole::Lead; lead.channel = 0; lead.program = 80;
    Track bass; bass.id = c.allocateId(); bass.name = "Bass"; bass.role = TrackRole::Bass; bass.channel = 1; bass.program = 33;
    const int top[][4] = {{72, 0, 480, 96}, {74, 480, 480, 90}, {76, 960, 960, 100}, {77, 1920, 480, 88}, {76, 2400, 480, 88},
                          {74, 2880, 960, 92}, {72, 3840, 960, 90}, {71, 4800, 960, 90}, {72, 5760, 1920, 96}};
    const int low[][4] = {{64, 0, 480, 70}, {67, 960, 960, 70}, {69, 1920, 480, 70}, {64, 3840, 960, 70}, {64, 5760, 1920, 70}};
    for (const auto& r : top) lead.notes.push_back(mk(c, r[1], r[2], r[0], r[3]));
    for (const auto& r : low) lead.notes.push_back(mk(c, r[1], r[2], r[0], r[3]));
    lead.sortEvents();
    for (int b = 0; b < 4; ++b) bass.notes.push_back(mk(c, b * kBar, 960, 45, 100));
    c.tracks = {lead, bass};
    return midi::writeSmf(midi::compositionToSmf(c));
}

const Track* byName(const Composition& c, const std::string& n) {
    for (const auto& t : c.tracks)
        if (t.name == n) return &t;
    return nullptr;
}

int us1(const std::string& dir, bool write) {
    const auto bytes = sourceSmf();
    auto smf = midi::readSmf(bytes);
    CHECK(smf.ok());
    midi::ImportReport rep;
    auto imported = midi::smfToComposition(smf.value(), rep);
    CHECK(imported.ok());
    Composition c = std::move(imported).take();
    const Track* lead = byName(c, "Lead");
    CHECK(lead && byName(c, "Bass"));
    const StableId leadId = lead->id;  // `lead` is not used after tracks are added
    for (int b = 0; b < 8; ++b) {  // the person states the harmony over the imported idea
        ChordEvent ch; ch.start = b * kBar; ch.duration = kBar; ch.symbol = "C"; ch.root = 0; ch.pitchClasses = {0, 4, 7};
        c.chords.push_back(ch);
    }
    c.sections = {{"a", "verse", 0, 8, 0.5, 0.5, false}};
    // Default voice on an imported song with shared onsets: ambiguous, both voices listed with ranges and counts.
    auto amb = figureFromNotes(c, {leadId, 0, 4 * kBar});
    CHECK(CODE(amb, "motif.selection_ambiguous"));
    CHECK(amb.error().message.find("highest: 71-77 (9 notes); lowest: 64-76 (9 notes)") != std::string::npos);
    SourceSelection sel{leadId, 0, 4 * kBar};
    sel.voice = Voice::Highest;
    auto f = figureFromNotes(c, sel);
    CHECK(f.ok() && f.value().figure.notes.size() == 9);
    const std::vector<StableId> hookIds = f.value().noteIds;
    // Bass and Drums regenerated around the hook (bars 1-4), the hook ids protected in the check.
    Track drums; drums.id = c.allocateId(); drums.name = "Drums"; drums.role = TrackRole::Drums; drums.channel = 9;
    c.tracks.push_back(drums);
    // Imported tracks record engine "import" (no generator): the person names a strategy per track (MG-1059 FR-009).
    edit::RegenSpec rs;
    rs.tracks = {byName(c, "Bass")->id};
    rs.startBar = 0; rs.endBar = 4; rs.seed = 5; rs.strategy = "bass_root_fifth";
    auto regenBass = edit::proposeRegeneration(c, "t0", rs);
    if (!regenBass) std::fprintf(stderr, "%s: %s\n", regenBass.error().code.c_str(), regenBass.error().message.c_str());
    CHECK(regenBass.ok());
    rs.tracks = {drums.id};
    rs.strategy = "drums_rock";
    auto regen = edit::proposeRegeneration(regenBass.value().result, "t0", rs);
    if (!regen) std::fprintf(stderr, "%s: %s\n", regen.error().code.c_str(), regen.error().message.c_str());
    CHECK(regen.ok());
    std::vector<StableId> accTracks = {byName(c, "Bass")->id, drums.id};
    std::sort(accTracks.begin(), accTracks.end());
    auto checked = edit::makeScopedProposal(c, "t0", regen.value().result, edit::RegenScope{accTracks, 0, 4 * kBar}, hookIds);
    if (!checked) std::fprintf(stderr, "%s: %s\n", checked.error().code.c_str(), checked.error().message.c_str());
    CHECK(checked.ok());
    Composition after = checked.value().result;
    // An answer (real -5) at bar 5 on the Lead track, the hook ids protected.
    AnswerSpec a; a.targetBegin = 4 * kBar; a.semitones = -5; a.low = 48; a.high = 96;
    auto ans = answer(after, f.value(), a);
    CHECK(ans.ok() && ans.value().second.holds);
    auto placed = placeDevelopment(after, "t1", leadId, ans.value().first, edit::RegenScope{{leadId}, 4 * kBar, 8 * kBar}, hookIds);
    if (!placed) std::fprintf(stderr, "%s: %s\n", placed.error().code.c_str(), placed.error().message.c_str());
    CHECK(placed.ok());
    const Composition out = placed.value().result;
    // Hook exact; no new note outside the scopes (Bass/Drums [0, bar 5), Lead [bar 5, bar 9)).
    for (StableId id : hookIds) {
        const auto& bn = byName(c, "Lead")->notes;
        const auto& on = byName(out, "Lead")->notes;
        auto src = std::find_if(bn.begin(), bn.end(), [&](const Note& n) { return n.id == id; });
        CHECK(src != bn.end());
        CHECK(std::find(on.begin(), on.end(), *src) != on.end());
    }
    int outside = 0;
    for (const auto& t : out.tracks) {
        const Track* bt = byName(c, t.name);
        for (const auto& n : t.notes) {
            if (bt && std::find(bt->notes.begin(), bt->notes.end(), n) != bt->notes.end()) continue;
            const bool lead5 = t.name == "Lead" && n.start >= 4 * kBar && n.start < 8 * kBar;
            const bool acc = t.name != "Lead" && n.start < 4 * kBar && n.start + n.duration <= 4 * kBar;
            if (!lead5 && !acc) ++outside;
        }
    }
    CHECK(outside == 0);
    CHECK(!studyEligibility(c).eligible && !studyEligibility(out).eligible);
    // Machine-readable summary of this feature: ids, positions and counts only.
    std::printf("us1: hook ids %zu at [0,%lld), answer %zu notes at [%lld,%lld), regenerated +%d/-%d, outside 0, eligible no\n",
                hookIds.size(), static_cast<long long>(4 * kBar), ans.value().first.size(), static_cast<long long>(4 * kBar),
                static_cast<long long>(8 * kBar), regenBass.value().report.notesAdded + regen.value().report.notesAdded,
                regenBass.value().report.notesRemoved + regen.value().report.notesRemoved);
    if (write) {
        CHECK(midi::writeFileAtomic(dir + "/import.mid", bytes).ok());
        CHECK(midi::writeFileAtomic(dir + "/out.mid", midi::writeSmf(midi::compositionToSmf(out))).ok());
        std::printf("wrote import.mid out.mid\n");
    }
    return 0;
}

Composition endingSong(bool lockedG7) {
    Composition c;
    c.sections = {{"a", "verse", 0, 4, 0.5, 0.5, false}};
    for (int b = 0; b < 4; ++b) {
        ChordEvent ch; ch.start = b * kBar; ch.duration = kBar;
        if (b == 3) { ch.symbol = "G7"; ch.root = 7; ch.pitchClasses = {7, 11, 2, 5}; ch.locked = lockedG7; }
        else { ch.symbol = "C"; ch.root = 0; ch.pitchClasses = {0, 4, 7}; }
        c.chords.push_back(ch);
    }
    Track t; t.id = c.allocateId(); t.name = "Lead"; t.role = TrackRole::Lead;
    const int rows[][3] = {{0, 480, 64}, {480, 480, 65}, {960, 960, 67}, {1920, 480, 65}, {2400, 480, 64}, {2880, 480, 62}, {3360, 480, 65}};
    for (Tick base : {Tick{0}, 2 * kBar})
        for (const auto& r : rows) t.notes.push_back(mk(c, base + r[0], r[1], r[2], 90));
    c.tracks = {t};
    return c;
}

int us2() {
    EndingSpec land; land.landing = 1;
    {
        const Composition c = endingSong(true);
        auto f = figureFromNotes(c, {c.tracks[0].id, 2 * kBar, 4 * kBar});
        CHECK(f.ok());
        auto e = alternateEnding(c, f.value(), land);
        CHECK(CODE(e, "motif.conflict"));
        CHECK(e.error().message.find("G7") != std::string::npos && e.error().message.find("tick 7200") != std::string::npos &&
              e.error().message.find("from tick 5760") != std::string::npos);
        CHECK(CODE(checkLandingConflict(c, c.tracks[0].id, 7200, 1, true), "motif.conflict"));
        CHECK(checkLandingConflict(c, c.tracks[0].id, 7200, 5, true).ok());   // G is a G7 tone
        CHECK(checkLandingConflict(c, c.tracks[0].id, 7200, 1, false).ok());  // soft: no refusal
        // A chords-kind region lock over an unlocked chord refuses the same way.
        Composition r = endingSong(false);
        RegionLock rl; rl.id = "rl1"; rl.start = 3 * kBar; rl.end = 4 * kBar; rl.kinds = kRegionChords; rl.reason = "approved cadence";
        CHECK(setRegionLocks(r, {rl}).ok());
        CHECK(CODE(checkLandingConflict(r, r.tracks[0].id, 7200, 1, true), "motif.conflict"));
    }
    {
        const Composition c = endingSong(false);  // unlocked chord: no refusal, the finding reports the landing
        auto f = figureFromNotes(c, {c.tracks[0].id, 2 * kBar, 4 * kBar});
        auto e = alternateEnding(c, f.value(), land);
        CHECK(e.ok() && e.value().second.landing && e.value().second.landing->code == "motif.landing");
        // Hard register: an answer that cannot fit without moving octaves is refused, nothing truncated.
        AnswerSpec a; a.targetBegin = 0; a.semitones = 24; a.low = 55; a.high = 84; a.allowOctave = false;
        CHECK(CODE(answer(c, f.value(), a), "motif.range"));
    }
    // Cancel a pending development: head hash, note count and locks unchanged (3 of 3).
    {
        ws::MemoryWorkspaceStore store;
        auto created = ws::WorkspaceService::create(store, "Cancel");
        CHECK(created.ok());
        auto& s = created.value();
        auto person = ws::DocumentBridge::attach(s).take();
        CHECK(person.edit(endingSong(true), "seed").ok());
        auto h0 = s.snapshot("main").take();
        std::size_t notes0 = 0;
        for (const auto& t : h0.envelope.score.tracks) notes0 += t.notes.size();
        {
            auto f = figureFromNotes(h0.envelope.score, {h0.envelope.score.tracks[0].id, 0, 2 * kBar});
            CHECK(f.ok());
            AnswerSpec a; a.targetBegin = 2 * kBar; a.semitones = 2; a.low = 48; a.high = 96;
            auto ans = answer(h0.envelope.score, f.value(), a);
            CHECK(ans.ok());
            auto pending = placeDevelopment(h0.envelope.score, h0.token.str(), h0.envelope.score.tracks[0].id, ans.value().first,
                                            edit::RegenScope{{h0.envelope.score.tracks[0].id}, 2 * kBar, 4 * kBar});
            (void)pending;  // cancelled: dropped without acceptance
        }
        auto h1 = s.snapshot("main").take();
        std::size_t notes1 = 0;
        for (const auto& t : h1.envelope.score.tracks) notes1 += t.notes.size();
        CHECK(h1.revision.envelopeHash == h0.revision.envelopeHash);
        CHECK(notes1 == notes0);
        CHECK(h1.revision.lockHash == h0.revision.lockHash && h1.envelope.score.metadata == h0.envelope.score.metadata);
    }
    std::printf("us2: conflict refused with chord and tick, soft and unlocked allowed, hard register refused, cancel 3 of 3\n");
    return 0;
}

std::string readText(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

int us3(const std::string& dir) {
    const Composition c = endingSong(false);
    auto f = figureFromNotes(c, {c.tracks[0].id, 0, 2 * kBar});
    CHECK(f.ok());
    RhythmRelation dot; dot.kind = RhythmKind::Dotted;
    auto v = varyRhythm(f.value(), dot);
    CHECK(v.ok());
    auto pair = makeAuditionPair(c, f.value(), v.value().first, 20261210);
    CHECK(pair.ok());
    auto again = makeAuditionPair(c, f.value(), v.value().first, 20261210);
    CHECK(again.ok() && again.value().order == pair.value().order);
    const std::filesystem::path out = std::filesystem::path(dir) / "audition";
    std::error_code ec;
    std::filesystem::remove_all(out, ec);
    CHECK(exporter::writeAuditionPair(pair.value(), out.string()).ok());
    // Both files read back with the product reader: equal length, program 0, the source velocities.
    Tick ends[2] = {0, 0};
    for (int i = 0; i < 2; ++i) {
        auto bytes = midi::readFileBytes((out / "listen" / (i == 0 ? "A.mid" : "B.mid")).string());
        CHECK(bytes.ok());
        auto smf = midi::readSmf(bytes.value());
        CHECK(smf.ok());
        midi::ImportReport rep;
        auto song = midi::smfToComposition(smf.value(), rep);
        CHECK(song.ok());
        ends[i] = song.value().endTick();
        for (const auto& raw : smf.value().tracks)
            for (const auto& e : raw.events) {
                if (e.isMeta() && e.metaType == 0x2F) ends[i] = std::max(ends[i], e.tick);
            }
        CHECK(song.value().tracks.size() == 1 && song.value().tracks[0].program == 0);
        for (const auto& n : song.value().tracks[0].notes) CHECK(n.velocity == 90);
    }
    CHECK(ends[0] == ends[1] && ends[0] == pair.value().lengthTicks);
    const std::string form = readText(out / "listen" / "form.txt");
    CHECK(form.find("A, B, tie, neither") != std::string::npos);
    const std::string key = readText(out / "key" / "key.json");
    CHECK(key.find("\"order\": \"" + pair.value().order + "\"") != std::string::npos && key.find("\"seed\": 20261210") != std::string::npos);
    CHECK(!std::filesystem::exists(out / "listen" / "key.json"));
    const std::string aBefore = readText(out / "listen" / "A.mid");
    CHECK(CODE(exporter::writeAuditionPair(again.value(), out.string()), "export.audition.exists"));
    CHECK(readText(out / "listen" / "A.mid") == aBefore);
    std::printf("us3: audition pair %s, seed 20261210, length %lld ticks; second write refused\n", pair.value().order.c_str(),
                static_cast<long long>(pair.value().lengthTicks));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(motif_import_core_check, int argc, char** argv) {
    if (argc < 2) { std::fprintf(stderr, "usage: motif_import_core_check <work folder> [--write]\n"); return 2; }
    const std::string dir = argv[1];
    std::error_code ec;
    std::filesystem::create_directories(dir, ec);
    const bool write = argc >= 3 && std::string(argv[2]) == "--write";
    if (int rc = us1(dir, write)) return rc;
    if (write) return 0;
    if (int rc = us2()) return rc;
    if (int rc = us3(dir)) return rc;
    std::printf("motif_import_check: OK\n");
    return 0;
}
