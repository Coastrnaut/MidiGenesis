// MG-4123 core.mg4123.cli: `studio lyric fit` on in-memory song workspaces (MemoryWorkspaceStore, a test host as in
// tests/cli/studio/edit/studio_edit_core_check.cpp). US1 AC1-AC4: the report texts of the two 4/4 songs, one version, every
// note of every part unchanged, a dry run that writes nothing, words without stress marks; refusals (exit 5
// studio.validation.lyric) for an unknown part, words that cannot be read, a part without notes and a melody of more than
// 4,096 note starts, all writing nothing; a missing or stale base is refused; a locked part gets its words with its notes
// and lock intact; a second fit replaces the words. Planted faults (quickstart.md): the notes replaced as `--lyrics` on
// generate does (gen::applyLyric) is caught by the same notes-unchanged check, run here on a planted copy; dropping the
// left-out names fails the report checks. Offline: no provider, no network. Prints "mg4123_lyric_fit_cli_check: OK".
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/lyric_fit.h"
#include "midigenesis/generators/lyric_prosody.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

using mg::Json;
using namespace mg::ws;
using mg::StableId;
namespace st = mg::studio;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                    \
    do {                                                                                      \
        if (!(cond)) {                                                                        \
            ++g_failures;                                                                     \
            std::printf("FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                     \
    } while (0)

const std::string kWords = "'ev-ery 'night I 'call";

// ---------------- fixtures ----------------
// Lead: quarter notes from bar 1 (8 or 4 of them, or 4,097 sixteenths), Bass: one whole note per bar for 2 bars,
// Pad: no notes. 4/4 at 480 ticks per quarter; one section and one chord, so a change to either would show.
enum class Fixture { Eight, Four, LeadLocked, Many, Fitted };  // Fitted: Eight with kWords fitted already (MG-5347)

mg::Composition song(Fixture f) {
    mg::Composition c;
    mg::Section s;
    s.label = "verse";
    s.type = "verse";
    s.bars = 2;
    c.sections.push_back(s);
    mg::ChordEvent ch;
    ch.duration = 2 * 1920;
    ch.symbol = "C";
    ch.pitchClasses = {0, 4, 7};
    c.chords.push_back(ch);
    mg::Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = mg::TrackRole::Lead;
    lead.locked = f == Fixture::LeadLocked;
    const int count = f == Fixture::Four ? 4 : f == Fixture::Many ? 4097 : 8;
    const mg::Tick step = f == Fixture::Many ? 120 : 480;
    for (int i = 0; i < count; ++i) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = i * step;
        n.duration = step;
        n.pitch = 60 + i % 12;
        n.velocity = 90;
        lead.notes.push_back(n);
    }
    c.tracks.push_back(lead);
    mg::Track bass;
    bass.id = c.allocateId();
    bass.name = "Bass";
    bass.role = mg::TrackRole::Bass;
    bass.channel = 1;
    for (int bar = 0; bar < 2; ++bar) {
        mg::Note n;
        n.id = c.allocateId();
        n.start = bar * 1920;
        n.duration = 1920;
        n.pitch = 36;
        n.velocity = 80;
        bass.notes.push_back(n);
    }
    c.tracks.push_back(bass);
    mg::Track pad;
    pad.id = c.allocateId();
    pad.name = "Pad";
    pad.role = mg::TrackRole::Pad;
    pad.channel = 2;
    c.tracks.push_back(pad);
    if (f == Fixture::Fitted) EXPECT(mg::gen::fitLyricToTrack(c, c.tracks[0].id, kWords).ok(), "fixture: words fitted");
    return c;
}

struct Seeded {
    std::int64_t ms = 1767225600000;
    std::uint64_t state = 0x4123;
};

std::shared_ptr<MemoryWorkspaceStore> build(Fixture f) {
    auto store = std::make_shared<MemoryWorkspaceStore>();
    auto seeded = std::make_shared<Seeded>();
    IdGenerator ids([seeded] { return seeded->ms += 7; },
                    [seeded](std::uint8_t* out, std::size_t n) {
                        for (std::size_t i = 0; i < n; ++i) {
                            seeded->state = seeded->state * 6364136223846793005ull + 1442695040888963407ull;
                            out[i] = static_cast<std::uint8_t>(seeded->state >> 56);
                        }
                        return true;
                    });
    WorkspaceService::Clock clock = [seeded] { return UtcTime{seeded->ms += 11}; };
    auto svc = WorkspaceService::create(*store, "MG-4123 lyric song", ids, clock);
    if (!svc.ok()) return {};
    auto bridge = DocumentBridge::attach(svc.value(), "main");
    if (!bridge.ok()) return {};
    auto c = bridge->edit(song(f), "fixture");
    if (!c.ok()) {
        std::printf("fixture commit refused: %s %s\n", c.error().code.c_str(), c.error().message.c_str());
        return {};
    }
    return store;
}

std::map<std::string, Fixture> g_kinds;
std::map<std::string, std::shared_ptr<MemoryWorkspaceStore>> g_stores;

st::Host testHost() {
    st::Host h;
    h.program = "mg4123_lyric_fit_cli_check";
    h.openProject = [](const std::string& dir, bool, bool dryRun) -> mg::Result<st::ProjectAccess> {
        auto k = g_kinds.find(dir);
        if (k == g_kinds.end()) return mg::Error{"ws.cli.not_found", "no such test project"};
        st::ProjectAccess a;
        a.store = dryRun ? build(k->second) : g_stores[dir];  // a dry run gets a copy, never the project itself
        if (!a.store) return mg::Error{"ws.cli.not_found", "fixture not built"};
        return a;
    };
    return h;
}

void project(const std::string& name, Fixture f) {
    g_kinds[name] = f;
    g_stores[name] = build(f);
    EXPECT(g_stores[name] != nullptr, "fixture built: " + name);
}

struct RunOut {
    int code = -1;
    Json env;
    std::string out, err;
    const Json& result() const { return env["result"]; }
};

RunOut fit(const std::string& proj, std::vector<std::string> opts, bool json = true) {
    std::vector<std::string> args = {"studio", "lyric", "fit"};
    for (auto& o : opts) args.push_back(o);
    args.push_back("--project");
    args.push_back(proj);
    if (json) args.push_back("--json");
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, testHost(), out, err, in);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}

std::string code(const RunOut& r) { return r.env["error"]["code"].asString(); }
std::string why(const RunOut& r) { return " exit " + std::to_string(r.code) + " " + r.out.substr(0, 1200) + " " + r.err.substr(0, 200); }

Snapshot headOf(const std::string& proj) {
    auto svc = WorkspaceService::open(*g_stores[proj]);
    if (!svc.ok()) return {};
    auto s = svc->snapshot("main");
    return s.ok() ? s.value() : Snapshot{};
}

std::string stateOf(const std::string& proj) {
    auto rd = g_stores[proj]->read();
    if (!rd.ok()) return "unreadable";
    std::string out;
    for (const auto& b : rd.value()->branches().value()) out += b.name + "=" + (b.head ? b.head->str() : std::string("-")) + ";";
    return out + "seq=" + std::to_string(rd.value()->maxSequence().value());
}

std::int64_t sequenceOf(const std::string& proj) {
    auto rd = g_stores[proj]->read();
    return rd.ok() ? static_cast<std::int64_t>(rd.value()->maxSequence().value()) : -1;
}

// SC-001: every part equal (its notes one by one, its settings and lock), and the chords and sections equal; only the
// lyric entries of the metadata may differ.
bool musicUnchanged(const mg::Composition& a, const mg::Composition& b) {
    if (a.tracks.size() != b.tracks.size() || !(a.chords == b.chords) || !(a.sections == b.sections))
        return false;
    for (std::size_t i = 0; i < a.tracks.size(); ++i)
        if (!(a.tracks[i] == b.tracks[i])) return false;
    return true;
}

std::string text(const RunOut& r) { return r.result()["text"].asString(); }

StableId leadId(const std::string& proj) { return headOf(proj).envelope.score.tracks[0].id; }

// ---------------- checks ----------------
void ac1EightQuarters() {
    project("eight", Fixture::Eight);
    const Snapshot before = headOf("eight");
    const std::int64_t seq = sequenceOf("eight");
    const std::string id = std::to_string(leadId("eight"));
    auto r = fit("eight", {"--track", id, "--lyrics", kWords, "--base-revision", before.revision.id.str()});
    EXPECT(r.code == 0, "AC1: the fit is stored" + why(r));
    const std::string want = "lyric fit: track " + id + " 'Lead': 5 syllables set, 0 left out\n"
                             "  ev bar 1 notes 1 (stressed)\n"
                             "  ery bar 1 notes 1\n"
                             "  night bar 1 notes 1 (stressed)\n"
                             "  I bar 1 notes 1\n"
                             "  call bar 2 notes 4 (stressed)\n"
                             "stress: 3 of 3 stressed syllables on strong beats\n";
    EXPECT(text(r) == want, "AC1/SC-002: the report text:\n" + text(r));
    EXPECT(r.result()["share"].asDouble() == 1.0 && r.result()["left_out"].asInt() == 0 && r.result()["groups"].size() == 5 &&
               r.result()["revision"].isString(),
           "AC1: the JSON result" + why(r));
    const Snapshot after = headOf("eight");
    EXPECT(sequenceOf("eight") == seq + 1, "AC1: exactly one version");
    EXPECT(musicUnchanged(before.envelope.score, after.envelope.score), "AC1/SC-001: every note of every part unchanged");
    auto entry = mg::midi::lyricEntryOf(after.envelope.score, leadId("eight"));
    EXPECT(entry && entry->words == kWords && entry->events.size() == 5 && entry->events[4].first == 1920 && entry->events[4].second == "call",
           "AC1: the words and their fitting are in the song");
    // Planted fault (AC-1, the note replacement of --lyrics): the same check rejects a copy whose lead notes were set by
    // the generate route.
    mg::Composition planted = before.envelope.score;
    auto applied = mg::gen::applyLyric(planted, kWords);
    EXPECT(applied.ok() && !musicUnchanged(before.envelope.score, planted), "planted: the --lyrics route changes notes and is caught");
    // Text output without --json is the report.
    auto again = fit("eight", {"--track", id, "--lyrics", kWords, "--dry-run"}, false);
    EXPECT(again.code == 0 && again.out.find("stress: 3 of 3 stressed syllables on strong beats") != std::string::npos, "text output" + why(again));
}

void ac2FourQuarters() {
    project("four", Fixture::Four);
    const std::string id = std::to_string(leadId("four"));
    auto r = fit("four", {"--track", id, "--lyrics", kWords, "--base-revision", headOf("four").revision.id.str()});
    EXPECT(r.code == 0, "AC2: stored" + why(r));
    const std::string want = "lyric fit: track " + id + " 'Lead': 4 syllables set, 1 left out\n"
                             "  ev bar 1 notes 1 (stressed)\n"
                             "  ery bar 1 notes 1\n"
                             "  night bar 1 notes 1 (stressed)\n"
                             "  I bar 1 notes 1\n"
                             "stress: 2 of 2 stressed syllables on strong beats\n"
                             "left out: call\n";
    EXPECT(text(r) == want, "AC2/SC-002: the report names the left-out syllable:\n" + text(r));
    EXPECT(r.result()["left_out_text"].size() == 1 && r.result()["left_out_text"].asArray()[0].asString() == "call", "AC2: left_out_text");
}

void ac3DryRun() {
    project("dry", Fixture::Eight);
    const std::string s0 = stateOf("dry");
    auto r = fit("dry", {"--track", std::to_string(leadId("dry")), "--lyrics", kWords, "--dry-run"});
    EXPECT(r.code == 0 && text(r).find("3 of 3") != std::string::npos && !r.result().contains("revision"), "AC3: the dry run reports" + why(r));
    EXPECT(stateOf("dry") == s0 && !mg::midi::lyricEntryOf(headOf("dry").envelope.score, leadId("dry")), "AC3: the dry run stores nothing");
    // MG-5347: the dry run names the hashes that the real run stores, in the result and in the frame, and no version.
    const std::string base = headOf("dry").revision.id.str(), old = headOf("dry").revision.envelopeHash;
    const std::string content = r.result()["content_hash"].asString(), score = r.result()["score_hash"].asString();
    EXPECT(!content.empty() && content != old && r.env["content_hash"].asString() == content, "MG-5347: the dry run names the new content hash" + why(r));
    EXPECT(!r.result().contains("token") && !r.result().contains("sequence"), "MG-5347: a dry run names no version" + why(r));
    auto real = fit("dry", {"--track", std::to_string(leadId("dry")), "--lyrics", kWords, "--base-revision", base});
    const Snapshot stored = headOf("dry");
    EXPECT(real.code == 0 && stored.revision.envelopeHash == content && stored.revision.scoreHash == score && real.result()["content_hash"].asString() == content,
           "MG-5347: the real run stores the version that the dry run named" + why(real));
    EXPECT(text(real) == text(r), "MG-5347: the same report" + why(real));
    // The part has these words already: the dry run is refused as the real run is.
    project("fitted", Fixture::Fitted);
    const std::string id = std::to_string(leadId("fitted")), f0 = stateOf("fitted");
    auto tried = fit("fitted", {"--track", id, "--lyrics", kWords, "--dry-run"});
    auto again = fit("fitted", {"--track", id, "--lyrics", kWords, "--base-revision", headOf("fitted").revision.id.str()});
    EXPECT(code(again) == "ws.service.noop" && code(tried) == code(again) && tried.code == again.code, "MG-5347: the same refusal" + why(tried) + why(again));
    EXPECT(stateOf("fitted") == f0, "MG-5347: the refusals write nothing");
}

void ac4NoMarks() {
    project("nomarks", Fixture::Eight);
    auto r = fit("nomarks", {"--track", std::to_string(leadId("nomarks")), "--lyrics", "ev-ery night", "--dry-run"});
    EXPECT(r.code == 0 && text(r).find("stress: no stress marks were given\n") != std::string::npos && !r.result().contains("share") &&
               !r.result()["stress_marks"].asBool(),
           "AC4: no stress marks, no share" + why(r));
}

void refusals() {
    project("refuse", Fixture::Eight);
    const std::string s0 = stateOf("refuse");
    const std::string base = headOf("refuse").revision.id.str();
    const auto& tracks = headOf("refuse").envelope.score.tracks;
    const std::string pad = std::to_string(tracks[2].id);
    auto unknown = fit("refuse", {"--track", "999", "--lyrics", kWords, "--base-revision", base});
    EXPECT(unknown.code == 5 && code(unknown) == "studio.validation.lyric", "unknown part" + why(unknown));
    auto bad = fit("refuse", {"--track", std::to_string(tracks[0].id), "--lyrics", "a--b", "--base-revision", base});
    EXPECT(bad.code == 5 && code(bad) == "studio.validation.lyric", "words that cannot be read" + why(bad));
    auto empty = fit("refuse", {"--track", pad, "--lyrics", kWords, "--base-revision", base});
    EXPECT(empty.code == 5 && code(empty) == "studio.validation.lyric" &&
               empty.env["error"]["message"].asString().find("no melody to fit") != std::string::npos,
           "a part without notes" + why(empty));
    auto missing = fit("refuse", {"--track", std::to_string(tracks[0].id), "--lyrics", kWords});
    EXPECT(missing.code == 2 && code(missing) == "studio.usage.base_revision", "missing base" + why(missing));
    EXPECT(stateOf("refuse") == s0, "refusals write nothing");
    auto first = fit("refuse", {"--track", std::to_string(tracks[0].id), "--lyrics", kWords, "--base-revision", base});
    EXPECT(first.code == 0, "fit on the head" + why(first));
    const std::string s1 = stateOf("refuse");
    auto stale = fit("refuse", {"--track", std::to_string(tracks[0].id), "--lyrics", "'sun", "--base-revision", base});
    EXPECT(stale.code == 7 && code(stale) == "ws.service.stale", "stale base" + why(stale));
    EXPECT(stateOf("refuse") == s1, "a stale base writes nothing");
    // A new fit on the new head replaces the words of that part.
    auto replace = fit("refuse", {"--track", std::to_string(tracks[0].id), "--lyrics", "'sun", "--base-revision", headOf("refuse").revision.id.str()});
    auto entry = mg::midi::lyricEntryOf(headOf("refuse").envelope.score, tracks[0].id);
    EXPECT(replace.code == 0 && entry && entry->words == "'sun" && entry->events.size() == 1, "a new fit replaces the words" + why(replace));

    project("many", Fixture::Many);
    const std::string m0 = stateOf("many");
    auto many = fit("many", {"--track", std::to_string(leadId("many")), "--lyrics", kWords, "--base-revision", headOf("many").revision.id.str()});
    EXPECT(many.code == 5 && code(many) == "studio.validation.lyric" && many.env["error"]["message"].asString().find("4096") != std::string::npos,
           "more than 4,096 note starts" + why(many));
    EXPECT(stateOf("many") == m0, "the 4,096 refusal writes nothing");
}

void lockedPart() {
    project("locked", Fixture::LeadLocked);
    const Snapshot before = headOf("locked");
    auto r = fit("locked", {"--track", std::to_string(leadId("locked")), "--lyrics", kWords, "--base-revision", before.revision.id.str()});
    EXPECT(r.code == 0, "a locked part gets its words" + why(r));
    const Snapshot after = headOf("locked");
    EXPECT(musicUnchanged(before.envelope.score, after.envelope.score) && after.envelope.score.tracks[0].locked, "the locked part keeps its notes and lock");
}

}  // namespace

MG_TEST_MAIN(mg4123_lyric_fit_cli_check) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    ac1EightQuarters();
    ac2FourQuarters();
    ac3DryRun();
    ac4NoMarks();
    refusals();
    lockedPart();
    if (g_failures) {
        std::printf("mg4123_lyric_fit_cli_check: FAIL %d check(s)\n", g_failures);
        return 1;
    }
    std::printf("mg4123_lyric_fit_cli_check: OK\n");
    return 0;
}
