// MG-890 (seam deviation 3) core.r6_theory_cadence_sep1: the realised-notes and chord-map cadence checker with the
// theory definitions version 2 V7 `sep/1` voice separation (contracts/cadence-sep1.md, invariants I1-I6).
//   I4/I6 line assignment written by hand from the V7 text (held note, re-struck, equal pitches, thinning chord,
//         monophonic track untouched, zero-duration notes, percussion never separated), and the MG-877 helper
//         (preprocess_v2.h) gives the same lines;
//   bass and top on separated outer voices (a resting lowest line gives bass none; top = the highest line's last onset);
//   US1 fixture: melody, bass and a chord track overlapping by 120 ticks: scope monophonic_tracks, separated_tracks,
//         line names, finding evidence separation and composition_tracks;
//   I5 plan item 004 census, default engine mode only (compiled with seed 20261203, no humanising), sep/1 + guard V2: no song
//         diagnostic_polyphonic, the 14 census songs list their chord track; per-song scope printed;
//   I1 default options = explicit none, no new field; I3 no overlapping voice track: findings and not-applicable entries
//         byte-identical between none and sep/1 (dev fixtures and the songs without overlap).
// Never run on boundary-aware engine output (no-peek rule). Usage: r6_theory_cadence_sep1_check <dev> <songs> <cadence dir>
#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "cadence_support.h"
#include "midigenesis/theory/preprocess_v2.h"

namespace {
using namespace mg;
using namespace mg::theory;
using namespace mg::cadtest;

int failures = 0;
void fail(const std::string& what) {
    if (failures < 80) std::printf("FAIL %s\n", what.c_str());
    ++failures;
}
#define EXPECT(cond, what) do { if (!(cond)) fail(what); } while (0)

Track track(const std::string& name, const std::vector<std::vector<long long>>& notes, int channel = 0) {
    Track t;
    t.name = name;
    t.channel = channel;
    StableId id = 1;
    for (const auto& n : notes) {
        Note x;
        x.id = id++;
        x.start = n[0];
        x.duration = n[1];
        x.pitch = static_cast<int>(n[2]);
        t.notes.push_back(x);
    }
    return t;
}

// Lines as pitch lists with the effective end of each note: "pitch@start-end".
std::vector<std::string> linesOf(const Track& t) {
    std::vector<std::string> out;
    for (const auto& line : sep1Lines(t)) {
        std::string s;
        for (std::size_t q = 0; q < line.size(); ++q) {
            const Note& n = t.notes[line[q]];
            Tick end = n.end();
            if (q + 1 < line.size()) end = std::min(end, t.notes[line[q + 1]].start);
            s += std::to_string(n.pitch) + "@" + std::to_string(n.start) + "-" + std::to_string(end) + " ";
        }
        out.push_back(s);
    }
    return out;
}

std::vector<std::string> helperLines(const Track& t) {
    PassageVoice v;
    v.name = t.name;
    std::vector<Note> ns;
    for (const auto& n : t.notes)
        if (n.duration > 0) ns.push_back(n);
    std::stable_sort(ns.begin(), ns.end(), [](const Note& a, const Note& b) { return a.start < b.start; });
    for (const auto& n : ns) v.notes.push_back({n.start, n.duration, n.pitch});
    std::vector<std::string> out;
    const auto lines = separateSep1(v);
    if (lines.size() == 1 && lines[0].name == t.name) return {};
    for (const auto& l : lines) {
        std::string s;
        for (const auto& n : l.notes) s += std::to_string(n.pitch) + "@" + std::to_string(n.onset) + "-" + std::to_string(n.end()) + " ";
        out.push_back(s);
    }
    return out;
}

void lineCases() {
    // Held C5 whole note + E4, G4 quarters at beat 1 + A5 at beat 3 (hand-derived from V7).
    {
        const Track t = track("PAD", {{0, 1920, 72}, {0, 480, 64}, {0, 480, 67}, {960, 480, 81}});
        const auto l = linesOf(t);
        const std::vector<std::string> want = {"72@0-960 81@960-1440 ", "67@0-480 ", "64@0-480 "};
        EXPECT(l == want, "held C5 + quarters + A5: lines " + (l.empty() ? std::string("none") : l[0]));
        EXPECT(helperLines(t) == want, "MG-877 helper gives the same lines (held case)");
    }
    // Equal pitches struck together: note-list order (R-890-1).
    {
        const Track t = track("K", {{0, 480, 60}, {0, 480, 60}, {0, 480, 64}});
        const auto l = sep1Lines(t);
        EXPECT(l.size() == 3 && l[0] == std::vector<std::size_t>{2} && l[1] == std::vector<std::size_t>{0} &&
                   l[2] == std::vector<std::size_t>{1},
               "equal pitches: the earlier note in the list ranks above");
        EXPECT(helperLines(t) == linesOf(t), "MG-877 helper gives the same lines (equal pitches)");
    }
    // Thinning chord: three notes, then two; line 3 rests.
    {
        const Track t = track("CH", {{0, 960, 67}, {0, 960, 64}, {0, 960, 60}, {960, 960, 65}, {960, 960, 62}});
        const std::vector<std::string> want = {"67@0-960 65@960-1920 ", "64@0-960 62@960-1920 ", "60@0-960 "};
        EXPECT(linesOf(t) == want, "thinning chord: line 3 rests after the first chord");
        EXPECT(helperLines(t) == want, "MG-877 helper gives the same lines (thinning chord)");
    }
    // Re-struck held note on the same line.
    {
        const Track t = track("R", {{0, 960, 72}, {480, 480, 72}, {0, 960, 60}});
        const auto l = linesOf(t);
        EXPECT(l.size() == 2, "re-struck: two lines");
    }
    // Not overlapping: untouched; zero-duration notes are ignored.
    {
        EXPECT(sep1Lines(track("M", {{0, 480, 72}, {480, 480, 74}})).empty(), "a monophonic track is not separated");
        EXPECT(sep1Lines(track("Z", {{0, 480, 72}, {240, 0, 60}, {480, 480, 74}})).empty(), "a zero-duration note is no overlap");
        const auto l = sep1Lines(track("Z2", {{0, 480, 72}, {0, 480, 64}, {100, 0, 90}}));
        EXPECT(l.size() == 2 && l[0] == std::vector<std::size_t>{0} && l[1] == std::vector<std::size_t>{1}, "zero-duration notes are in no line");
    }
    // A rank no note takes: E-flat 5 (75) held from 0 (rank 1), A-flat 5 (80) enters at 480 above it (rank 1), B-flat 4
    // (70) enters at 960 under both (rank 3); V7 names a line by its rank, so the lines are .1 and .3 in both checkers.
    {
        const Track t = track("GAP", {{0, 1920, 75}, {480, 1440, 80}, {960, 480, 70}});
        std::vector<int> ranks;
        const auto l = sep1Lines(t, &ranks);
        const bool gapOk = l.size() == 2 && ranks == std::vector<int>({1, 3}) && l[0] == std::vector<std::size_t>({0, 1}) &&
                           l[1] == std::vector<std::size_t>({2});
        EXPECT(gapOk, "rank gap: lines 1 and 3");
        PassageVoice v;
        v.name = "GAP";
        for (const auto& n : t.notes) v.notes.push_back(VoiceNote{n.start, n.duration, n.pitch});
        const auto sv = separateSep1(v);
        EXPECT(sv.size() == 2 && sv[0].name == "GAP.1" && sv[1].name == "GAP.3", "rank gap: voice checker lines named GAP.1, GAP.3");
    }
}

// Melody, a chord track overlapping by 120 ticks, bass; V7 -> I phrase end at 1920 (C major).
Composition chordTrackSong(bool chordOnTop) {
    Composition c;
    c.timeMap = TimeMap(480);
    c.key = KeySignature{0, "major"};
    c.keyDeclared = true;
    c.title = "sep1_fixture";
    StableId id = 100;
    auto add = [&](const std::string& name, int channel, const std::vector<std::vector<long long>>& ns) {
        Track t = track(name, ns, channel);
        t.id = id++;
        for (auto& n : t.notes) n.id = id++;
        c.tracks.push_back(std::move(t));
    };
    if (!chordOnTop) add("MELODY", 0, {{0, 960, 74}, {960, 960, 71}, {1920, 1920, 72}});
    // Chords G7 (0-1920; the first voicing held 120 ticks into the re-voiced one at 960) and C (1920-3840).
    add("CHORDS", 1, {{0, 1080, chordOnTop ? 77 : 65}, {0, 1080, 62}, {0, 1080, 59},
                      {960, 960, chordOnTop ? 79 : 65}, {960, 960, 62}, {960, 960, 59},
                      {1920, 1920, chordOnTop ? 84 : 64}, {1920, 1920, chordOnTop ? 64 : 60}, {1920, 1920, 55}});
    add("BASS", 2, {{0, 1920, 43}, {1920, 1920, 36}});
    add("DRUMS", 9, {{0, 960, 36}, {0, 960, 42}, {960, 960, 38}});
    ChordEvent g;
    g.start = 0;
    g.duration = 1920;
    g.root = 7;
    g.pitchClasses = {7, 11, 2, 5};
    g.roman = "V7";
    ChordEvent cc;
    cc.start = 1920;
    cc.duration = 1920;
    cc.root = 0;
    cc.pitchClasses = {0, 4, 7};
    cc.roman = "I";
    c.chords = {g, cc};
    return c;
}

void fixtureCases() {
    for (bool top : {false, true}) {
        const Composition c = chordTrackSong(top);
        CadenceOptions o;
        o.phraseEnds = std::vector<Tick>{1920};
        o.quantisationGuard = QuantisationGuard::V2;
        auto none = checkCadences(c, o);
        o.voiceSeparation = VoiceSeparation::Sep1;
        auto sep = checkCadences(c, o);
        EXPECT(none.ok() && sep.ok(), "fixture: checker ran");
        if (!none.ok() || !sep.ok()) continue;
        const std::string tag = top ? "chords on top" : "melody on top";
        EXPECT(none.value().realised.scope == "diagnostic_polyphonic", tag + ": without sep/1 the song is diagnostic_polyphonic");
        for (const CadenceModeReport* r : {&sep.value().realised, &sep.value().chordMap}) {
            EXPECT(r->scope == "monophonic_tracks", tag + " " + r->mode + ": scope " + r->scope);
            EXPECT(r->polyphonicTracks.empty() && std::find(r->scopeFlags.begin(), r->scopeFlags.end(), "diagnostic_polyphonic") == r->scopeFlags.end(),
                   tag + " " + r->mode + ": no diagnostic_polyphonic");
            EXPECT(r->separatedTracks == std::vector<int>{top ? 0 : 1}, tag + " " + r->mode + ": separated_tracks");
            const Json j = toJson(*r);
            EXPECT(j["voice_separation"].asString() == "sep/1", tag + " " + r->mode + ": voice_separation");
            EXPECT(std::find(r->voices.begin(), r->voices.end(), "CHORDS.1") != r->voices.end() &&
                       std::find(r->voices.begin(), r->voices.end(), "CHORDS.3") != r->voices.end() &&
                       std::find(r->voices.begin(), r->voices.end(), "DRUMS") == r->voices.end(),
                   tag + " " + r->mode + ": line names in voices, percussion never a voice");
            EXPECT(r->findings.size() == 1, tag + " " + r->mode + ": one finding at the phrase end, got " + toJson(*r).dump());
            if (r->findings.size() == 1) {
                const auto& ev = r->findings[0].evidence;
                if (top) {
                    EXPECT(ev["separation"].asString() == "sep/1" && ev["composition_tracks"].asArray().size() == 2 &&
                               ev["composition_tracks"].asArray()[0].asInt() == 0,
                           tag + " " + r->mode + ": highest voice is a line: separation and composition_tracks");
                    EXPECT(ev["top"].asInt() == 84, tag + " " + r->mode + ": top is the highest line's last onset (C6)");
                } else {
                    EXPECT(!ev.contains("separation"), tag + " " + r->mode + ": outer voices are not lines, no separation mark");
                    EXPECT(ev["top"].asInt() == 72 && r->findings[0].subtype == "PAC", tag + " " + r->mode + ": PAC with top C5");
                }
            }
        }
    }
    // A resting lowest line: lowest voice is a separated track whose bottom line rests at the final onset.
    {
        Composition c;
        c.timeMap = TimeMap(480);
        c.key = KeySignature{0, "major"};
        c.keyDeclared = true;
        c.tracks.push_back(track("TOP", {{0, 1920, 74}, {1920, 1920, 72}}, 0));
        c.tracks.push_back(track("LOW", {{0, 1920, 55}, {0, 1920, 43}, {1920, 1920, 48}}, 1));
        ChordEvent g;
        g.start = 0; g.duration = 1920; g.root = 7; g.pitchClasses = {7, 11, 2}; g.roman = "V";
        ChordEvent cc;
        cc.start = 1920; cc.duration = 1920; cc.root = 0; cc.pitchClasses = {0, 4, 7}; cc.roman = "I";
        c.chords = {g, cc};
        CadenceOptions o;
        o.phraseEnds = std::vector<Tick>{1920};
        o.voiceSeparation = VoiceSeparation::Sep1;
        const auto r = checkCadencesChordMap(c, o);
        EXPECT(r.voices.size() == 3 && r.voices.back() == "LOW.2", "resting line: LOW split into LOW.1, LOW.2");
        // LOW.2 (G2) rests at 1920 (C3 is the only note there, rank 1 = LOW.1): bass of the final span is none.
        EXPECT(r.findings.size() == 1 && r.findings[0].evidence["bass"].asArray()[1].isNull(),
               "resting lowest line gives bass none (as MG-753 handles a resting lowest voice)");
    }
}

std::string upper(std::string s) {
    for (auto& ch : s) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    return s;
}

bool overlapsAnyVoice(const Composition& c) {
    for (const auto& t : c.tracks) {
        if (t.channel == 9 || t.role == TrackRole::Drums || t.role == TrackRole::Percussion) continue;
        if (!sep1Lines(t).empty()) return true;
    }
    return false;
}

// Findings and not-applicable entries (JSON) of a report.
// The sep/1 report with its two additive fields (voice_separation, separated_tracks) taken out, as JSON bytes: equal to
// the default report's bytes when sep/1 separated nothing (dev-fixture identity, monophonic songs unchanged).
std::string withoutSep1Fields(CadenceResult r) {
    for (auto* m : {&r.realised, &r.chordMap}) {
        m->voiceSeparation = VoiceSeparation::None;
        m->separatedTracks.clear();
    }
    return toJson(r).dump();
}

std::string verdicts(const CadenceModeReport& r) {
    const Json j = toJson(r);
    return j["findings"].dump() + j["not_applicable"].dump();
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_theory_cadence_sep1_check, int argc, char** argv) {
    if (argc < 4) {
        std::fprintf(stderr, "usage: r6_theory_cadence_sep1_check <dev> <songs> <cadence dir>\n");
        return 2;
    }
    lineCases();
    fixtureCases();

    // I1 + I3 on the dev cadence passages.
    std::vector<std::string> errors;
    const auto passages = cadencePassages(argv[1], errors);
    for (const auto& e : errors) fail(e);
    std::size_t devIdentical = 0, monoIdentical = 0;
    for (const auto& p : passages) {
        CadenceOptions o;
        o.phraseEnds = p.phraseEnds;
        o.voiceOrder = p.voiceOrder;
        auto a = checkCadences(p.comp, o);
        CadenceOptions explicitNone = o;
        explicitNone.voiceSeparation = VoiceSeparation::None;
        auto b = checkCadences(p.comp, explicitNone);
        CadenceOptions s = o;
        s.voiceSeparation = VoiceSeparation::Sep1;
        auto c = checkCadences(p.comp, s);
        if (!a.ok() || !b.ok() || !c.ok()) { fail(p.id + ": checker error"); continue; }
        const std::string ja = toJson(a.value()).dump();
        EXPECT(ja == toJson(b.value()).dump(), p.id + ": default differs from explicit none");
        EXPECT(ja.find("voice_separation") == std::string::npos && ja.find("separated_tracks") == std::string::npos,
               p.id + ": default report carries a sep/1 field");
        EXPECT(verdicts(a.value().realised) == verdicts(c.value().realised) && verdicts(a.value().chordMap) == verdicts(c.value().chordMap),
               p.id + ": sep/1 changed findings of a passage without overlap");
        EXPECT(c.value().realised.separatedTracks.empty(), p.id + ": a dev passage has a separated track");
        EXPECT(withoutSep1Fields(c.value()) == ja, p.id + ": sep/1 report differs from the default beyond its two fields");
        ++devIdentical;
    }

    // I5 census + I1/I3 on the 24 plan item 004 songs (default engine mode only).
    const std::map<std::string, std::string> census = {
        {"main-01", "KEYS"},   {"main-02", "KEYS"},   {"main-19", "KEYS"},  {"main-21", "KEYS"},  {"main-04", "GUITAR"},
        {"main-05", "GUITAR"}, {"main-06", "GUITAR"}, {"main-07", "PIANO"}, {"main-09", "PIANO"}, {"main-13", "PAD"},
        {"main-14", "PAD"},    {"main-15", "PAD"},    {"main-17", "CHORDS"}, {"main-18", "CHORDS"}};
    std::vector<std::string> songErrors;
    const auto songs = loadSongs(argv[2], songErrors);
    for (const auto& e : songErrors) fail(e);
    std::size_t polyBefore = 0, polyAfter = 0, separatedSongs = 0;
    for (const auto& s : songs) {
        CadenceOptions o;
        o.quantisationGuard = QuantisationGuard::V2;
        auto none = checkCadences(s.comp, o);
        CadenceOptions sp = o;
        sp.voiceSeparation = VoiceSeparation::Sep1;
        auto sep = checkCadences(s.comp, sp);
        if (!none.ok() || !sep.ok()) { fail(s.name + ": checker error"); continue; }
        const auto& rn = none.value().realised;
        const auto& rs = sep.value().realised;
        if (rn.scope == "diagnostic_polyphonic") ++polyBefore;
        if (rs.scope == "diagnostic_polyphonic") ++polyAfter;
        std::string sepNames;
        for (int i : rs.separatedTracks) sepNames += s.comp.tracks[static_cast<std::size_t>(i)].name + ",";
        std::printf("song %s: scope none=%s sep1=%s separated=[%s]\n", s.name.c_str(), rn.scope.c_str(), rs.scope.c_str(), sepNames.c_str());
        EXPECT(rs.scope != "diagnostic_polyphonic", s.name + ": diagnostic_polyphonic with sep/1");
        EXPECT(rs.separatedTracks == sep.value().chordMap.separatedTracks, s.name + ": both modes separate the same tracks");
        auto it = census.find(s.name);
        if (it != census.end()) {
            ++separatedSongs;
            bool named = false;
            for (int i : rs.separatedTracks) named = named || upper(s.comp.tracks[static_cast<std::size_t>(i)].name).find(it->second) != std::string::npos;
            EXPECT(named, s.name + ": separated_tracks does not name the " + it->second + " track");
        } else {
            EXPECT(rs.separatedTracks.empty(), s.name + ": a song outside the census has a separated track");
            EXPECT(!overlapsAnyVoice(s.comp), s.name + ": overlap outside the census");
            EXPECT(verdicts(rn) == verdicts(rs) && verdicts(none.value().chordMap) == verdicts(sep.value().chordMap),
                   s.name + ": sep/1 changed a song without overlap");
            EXPECT(withoutSep1Fields(sep.value()) == toJson(none.value()).dump(),
                   s.name + ": sep/1 report of a monophonic song differs from the default beyond its two fields");
            ++monoIdentical;
        }
        const std::string jd = toJson(none.value()).dump();
        CadenceOptions en = o;
        en.voiceSeparation = VoiceSeparation::None;
        auto e2 = checkCadences(s.comp, en);
        EXPECT(e2.ok() && jd == toJson(e2.value()).dump() && jd.find("voice_separation") == std::string::npos,
               s.name + ": default differs from explicit none or carries a sep/1 field");
    }
    EXPECT(songs.size() == 24 && separatedSongs == 14, "census: 14 songs expected in the separated list");
    EXPECT(polyAfter == 0, "census: a song is still diagnostic_polyphonic");
    EXPECT(devIdentical == passages.size() && !passages.empty(), "every dev passage byte-identical under sep/1");
    EXPECT(monoIdentical == 10, "the 10 monophonic songs byte-identical under sep/1");

    if (failures) {
        std::printf("r6_theory_cadence_sep1_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_theory_cadence_sep1_check: OK passages=%zu dev_byte_identical=%zu songs=%zu polyphonic_before=%zu "
                "polyphonic_after=%zu separated_songs=%zu monophonic_byte_identical=%zu\n",
                passages.size(), devIdentical, songs.size(), polyBefore, polyAfter, separatedSongs, monoIdentical);
    return 0;
}
