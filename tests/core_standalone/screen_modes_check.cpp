// Screen modes check (MG-1241..MG-1245): Qt-free checks of the originality screen report builder
// (midigenesis/analysis/originality_screen.h) on synthetic, project-owned material built here. One case per feature:
//   all_voice - MG-1241: a reference melody planted by MG-675 inner_voice and placed as the middle voice of a pad is
//               clear in top mode (the planted failure) and a hit in all_voice mode; an MG-675 re_rhythm level-4 copy
//               hits in the rhythm-invariant contour representation, which the report names; an unrelated reference
//               is clear in every representation; reports are byte-identical on rerun.
//   weighted  - MG-1242: with a declared synthetic background corpus of scale runs, a song quoting only the scale run
//               of a reference gets weighted_overlap < overlap (planted failure: weights all 1 gives equality) and a
//               song quoting only its distinctive phrase gets weighted_overlap > overlap (planted failure: inverted
//               weights); without a corpus no match carries a weighted value and the report says why; the outcome and
//               match order do not change; bad background provenance and duplicate labels are refused.
//   shared_run - MG-1243: two exact bars (transposed) of a synthetic 64-bar reference have an overlap far below the
//               threshold (the planted failure: a share-only rule leaves them clear) but a shared run of at least 8
//               notes and 8 beats, so run_hit and the outcome are hit; a one-beat overlap, a run one beat short, a run
//               one note short and an 8-note run of 4 beats (it shares an n-gram: the planted failure "flag any shared
//               n-gram") are all clear; a song stored at 960 per quarter measures the same run; reruns are identical.
//   passage   - MG-1244: reference bars 9-10 quoted at song bars 17-18 are located in both songs (the planted failure
//               "track-level overlap only" has no passage); two sources with equal overlaps (the second the pitch
//               mirror of the first) each get their own spans, also with their labels swapped (the planted failure:
//               the span of the first source copied to the second); a near-literal copy with no exact step in common
//               (every length tripled) is matched but not located; reruns are identical.
//   qd_reference - MG-1245: a diversity search from the dev song with the song itself as its one approved reference
//               flags at least one final-set candidate (the planted failure: an empty reference list flags nothing);
//               an unrelated reference flags none; the exclude policy keeps no flagged candidate and counts the
//               excluded; without references the report has no reference_screen and the final set equals the flag run;
//               a refused provenance stops the search; reruns are identical.
// Usage: screen_modes_check <case>.
#include "mg_test_main.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/analysis/transform_suite.h"
#include "midigenesis/evolution/diversity_search.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;

constexpr Tick kSixteenth = 120;  // ppq 480

Note makeNote(StableId id, Tick start, Tick duration, int pitch) {
    Note n;
    n.id = id;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = 90;
    return n;
}

// The dev song: an 8-bar sixteenth-note lead of scalar runs (contour mostly up-up-up-down), a three-voice pad of whole
// notes and a bass of whole notes. Written for this check (project-owned material).
Composition devSong() {
    Composition c;
    c.title = "screen dev song";
    Track lead;
    lead.name = "LEAD";
    lead.role = TrackRole::Lead;
    const int steps[] = {2, 2, 1, -3, 2, 1, 2, -2, 2, 2, 1, -5, 3, 2, -1, -2};
    StableId id = 1;
    for (int bar = 0; bar < 8; ++bar) {
        int p = 64 + (bar % 4) * 2;
        for (int i = 0; i < 16; ++i) {
            lead.notes.push_back(makeNote(id++, bar * 1920 + i * kSixteenth, kSixteenth, p));
            p += steps[(i + bar) % 16];
        }
    }
    Track pad;
    pad.name = "PAD";
    pad.role = TrackRole::Pad;
    Track bass;
    bass.name = "BASS";
    bass.role = TrackRole::Bass;
    for (int bar = 0; bar < 8; ++bar) {
        for (int k : {55, 59, 62}) pad.notes.push_back(makeNote(id++, bar * 1920, 1920, k + (bar % 2) * 2));
        bass.notes.push_back(makeNote(id++, bar * 1920, 1920, 36 + (bar % 2) * 2));
    }
    c.tracks = {lead, pad, bass};
    c.nextId = id;
    return c;
}

std::vector<Note> labelNotes(const Json& notes) {
    std::vector<Note> out;
    StableId id = 1;
    for (const auto& n : notes.asArray())
        out.push_back(makeNote(id++, n["start"].asInt(), n["duration"].asInt(), static_cast<int>(n["pitch"].asInt())));
    return out;
}

Composition oneTrack(const std::string& name, const std::vector<Note>& notes) {
    Composition c;
    Track t;
    t.name = name;
    t.role = TrackRole::Lead;
    t.notes = notes;
    c.tracks.push_back(std::move(t));
    return c;
}

analysis::ScreenSource sourceOf(const std::string& label, const Composition& song) {
    return {label, "original", Json(), analysis::screenLinesOf(song), song};
}

// A sixteenth-note zigzag (up 7, down 5) with no step or contour pattern of the dev song: the unrelated reference.
Composition unrelatedRef() {
    std::vector<Note> notes;
    int p = 60;
    for (int i = 0; i < 16; ++i) {
        notes.push_back(makeNote(static_cast<StableId>(i + 1), i * kSixteenth, kSixteenth, p));
        p += (i % 2 == 0) ? 7 : -5;
    }
    return oneTrack("ZIG", notes);
}

const Json* entryOf(const Json& report, const std::string& source, const std::string& repr) {
    for (const auto& e : report["representations"].asArray())
        if (e["source"].asString() == source && e["representation"].asString() == repr) return &e;
    return nullptr;
}

bool clearEverywhere(const Json& report, const std::string& source) {
    int seen = 0;
    for (const auto& e : report["representations"].asArray()) {
        if (e["source"].asString() != source) continue;
        ++seen;
        if (e["hit"].asBool()) return false;
    }
    return seen == 2;
}

int caseAllVoice() {
    using analysis::ScreenMode;
    const Composition dev = devSong();
    analysis::ScreenOptions top, all;
    all.mode = ScreenMode::AllVoice;

    // --- AC-1: MG-675 inner_voice planting; the planted notes become the middle voice of a three-voice pad. ---
    auto inner = analysis::plantTransform(dev, {"dev", "inner_voice", 1, 7});
    CHECK(inner.ok());
    const Json& label = inner.value().label;
    const Composition reference = oneTrack("REF", labelNotes(label["source"]["notes"]));
    const std::vector<Note> planted = labelNotes(label["occurrences"].asArray()[0]["notes"]);
    CHECK(planted.size() >= 7);
    Track pad;
    pad.name = "PAD";
    pad.role = TrackRole::Pad;
    StableId id = 1;
    for (std::size_t i = 0; i < planted.size(); ++i) {
        const Note& m = planted[i];
        pad.notes.push_back(makeNote(id++, m.start, m.duration, 100 + static_cast<int>((i * 5) % 7)));  // unrelated top voice
        pad.notes.push_back(makeNote(id++, m.start, m.duration, m.pitch));                                // the planted line
        pad.notes.push_back(makeNote(id++, m.start, m.duration, 30));                                     // held-pitch bass voice
    }
    Composition padSong;
    padSong.tracks.push_back(pad);
    const std::vector<analysis::ScreenSource> refs = {sourceOf("reference", reference), sourceOf("unrelated", unrelatedRef())};

    auto topReport = analysis::originalityScreenJson(padSong, refs, analysis::kScreenDefaultThreshold, false, top);
    CHECK(topReport.ok());
    CHECK(topReport.value()["mode"].asString() == "top");
    CHECK(topReport.value()["outcome"].asString() == "clear");  // planted failure: the top-line screen misses it
    CHECK(!topReport.value().contains("representations"));

    auto allReport = analysis::originalityScreenJson(padSong, refs, analysis::kScreenDefaultThreshold, false, all);
    CHECK(allReport.ok());
    const Json& a = allReport.value();
    CHECK(a["mode"].asString() == "all_voice");
    CHECK(a["outcome"].asString() == "hit");
    const Json* innerInterval = entryOf(a, "reference", "interval");
    CHECK(innerInterval && (*innerInterval)["hit"].asBool() && (*innerInterval)["containment"].asDouble() == 1.0);
    CHECK(clearEverywhere(a, "unrelated"));  // AC-3
    CHECK(!a["detector"]["all_voice_note"].asString().empty());

    // --- AC-2: MG-675 re_rhythm level 4 (every inter-onset interval changed). ---
    auto rr = analysis::plantTransform(dev, {"dev", "re_rhythm", 4, 11});
    CHECK(rr.ok());
    const Json& rl = rr.value().label;
    const Composition rrRef = oneTrack("REF", labelNotes(rl["source"]["notes"]));
    const Composition rrCand = oneTrack("COPY", labelNotes(rl["occurrences"].asArray()[0]["notes"]));
    const std::vector<analysis::ScreenSource> rrRefs = {sourceOf("reference", rrRef), sourceOf("unrelated", unrelatedRef())};
    auto rrTop = analysis::originalityScreenJson(rrCand, rrRefs, analysis::kScreenDefaultThreshold, false, top);
    CHECK(rrTop.ok() && rrTop.value()["outcome"].asString() == "clear");  // the rhythm-sensitive top-line screen misses it
    auto rrAll = analysis::originalityScreenJson(rrCand, rrRefs, analysis::kScreenDefaultThreshold, false, all);
    CHECK(rrAll.ok());
    const Json& b = rrAll.value();
    CHECK(b["outcome"].asString() == "hit");
    const Json* contour = entryOf(b, "reference", "contour");
    const Json* interval = entryOf(b, "reference", "interval");
    CHECK(contour && interval);
    CHECK((*contour)["hit"].asBool() && (*contour)["containment"].asDouble() == 1.0);
    CHECK((*contour)["rhythm"].asString() == "invariant" && (*interval)["rhythm"].asString() == "sensitive");
    CHECK(!(*interval)["hit"].asBool());  // the two representations are reported apart, not as one combined score
    for (const Json* e : {contour, interval}) {
        CHECK((*e)["transposition"].asString() == "invariant" && (*e)["n"].asInt() == 6);
        CHECK((*e)["voices"].asString() == "all" && (*e)["version"].asString() == "mg-743/1");
    }
    CHECK(b["representation_hits"].size() == 1 && b["representation_hits"].asArray()[0].asString() == "contour");
    CHECK(clearEverywhere(b, "unrelated"));  // AC-3

    // --- determinism ---
    auto again = analysis::originalityScreenJson(rrCand, rrRefs, analysis::kScreenDefaultThreshold, false, all);
    CHECK(again.ok() && again.value().dump() == b.dump());
    // A line too short for one n-gram is unknown and cannot hit.
    const std::vector<analysis::ScreenSource> shortRef = {sourceOf("short", oneTrack("S", std::vector<Note>(planted.begin(), planted.begin() + 3)))};
    auto shortReport = analysis::originalityScreenJson(padSong, shortRef, analysis::kScreenDefaultThreshold, false, all);
    CHECK(shortReport.ok());
    for (const auto& e : shortReport.value()["representations"].asArray()) CHECK(!e["known"].asBool() && !e["hit"].asBool() && !e.contains("containment"));
    return 0;
}


// A line of equal eighth notes from a start pitch and interval steps.
std::vector<Note> lineOf(int start, const std::vector<int>& steps, Tick at = 0) {
    std::vector<Note> out;
    int p = start;
    StableId id = 1;
    out.push_back(makeNote(id++, at, 240, p));
    for (int s : steps) {
        p += s;
        at += 240;
        out.push_back(makeNote(id++, at, 240, p));
    }
    return out;
}

const std::vector<int> kScaleSteps = {2, 2, 1, 2, 2, 2, 1, 2, 2, 1, 2, 2, 2};       // a major scale run
const std::vector<int> kPhraseSteps = {5, -3, 8, -7, 4, -1, 6, -9, 3, 2, -5, 7, -4};  // a distinctive phrase

double matchValue(const Json& report, const std::string& source, const char* field) {
    for (const auto& m : report["matches"].asArray())
        if (m["source"].asString() == source) return m[field].asDouble(-1.0);
    return -1.0;
}

std::string matchKeys(const Json& report) {
    std::string out = report["outcome"].asString();
    for (const auto& m : report["matches"].asArray())
        out += "|" + m["source"].asString() + "/" + m["track"].asString() + "/" + m["overlap"].dump();
    return out;
}

int caseWeighted() {
    // Reference: the scale run, then (a fifth higher) the distinctive phrase, one line of 28 notes.
    std::vector<int> refSteps = kScaleSteps;
    refSteps.push_back(7);
    refSteps.insert(refSteps.end(), kPhraseSteps.begin(), kPhraseSteps.end());
    const Composition reference = oneTrack("REF", lineOf(60, refSteps));
    // Background: three pieces with the scale run in other keys, each followed by its own material (never the phrase).
    std::vector<analysis::ScreenSource> background;
    const std::vector<std::vector<int>> tails = {{-1, -1, -2, 3}, {0, 4, -4, 0}, {-2, 5, -3, 1}};
    for (int i = 0; i < 3; ++i) {
        std::vector<int> steps = kScaleSteps;
        steps.insert(steps.end(), tails[static_cast<std::size_t>(i)].begin(), tails[static_cast<std::size_t>(i)].end());
        background.push_back(sourceOf("bg-" + std::to_string(i + 1), oneTrack("BG", lineOf(55 + 2 * i, steps))));
    }
    const Composition scaleQuote = oneTrack("A", lineOf(65, kScaleSteps));
    const Composition phraseQuote = oneTrack("B", lineOf(50, kPhraseSteps));
    const std::vector<analysis::ScreenSource> refs = {sourceOf("reference", reference)};
    analysis::ScreenOptions withCorpus;
    withCorpus.background = background;

    // AC-1: the commonplace scale run weighs less.
    auto a = analysis::originalityScreenJson(scaleQuote, refs, analysis::kScreenDefaultThreshold, false, withCorpus);
    CHECK(a.ok());
    CHECK(a.value()["weighting"]["status"].asString() == "weighted" && a.value()["weighting"]["pieces"].asInt() == 3);
    CHECK(a.value()["weighting"]["background"].size() == 3 && !a.value()["weighting"]["rule"].asString().empty());
    const double ua = matchValue(a.value(), "reference", "overlap"), wa = matchValue(a.value(), "reference", "weighted_overlap");
    CHECK(ua > 0.0 && wa >= 0.0);
    CHECK(wa < ua);  // equal under the planted failure "weights all 1"
    // AC-2: the distinctive phrase weighs more.
    auto b = analysis::originalityScreenJson(phraseQuote, refs, analysis::kScreenDefaultThreshold, false, withCorpus);
    CHECK(b.ok());
    const double ub = matchValue(b.value(), "reference", "overlap"), wb = matchValue(b.value(), "reference", "weighted_overlap");
    CHECK(ub > 0.0 && wb > ub);  // below under the planted failure "weights inverted"

    // AC-3: no corpus, no weighted value, and the reason is stated.
    for (const Composition* song : {&scaleQuote, &phraseQuote}) {
        auto plain = analysis::originalityScreenJson(*song, refs, analysis::kScreenDefaultThreshold, false, analysis::ScreenOptions{});
        CHECK(plain.ok());
        CHECK(plain.value()["weighting"]["status"].asString() == "absent");
        CHECK(plain.value()["weighting"]["reason"].asString() == "no background corpus declared");
        CHECK(!plain.value()["matches"].asArray().empty());
        for (const auto& m : plain.value()["matches"].asArray()) CHECK(!m.contains("weighted_overlap"));
        auto weighted = analysis::originalityScreenJson(*song, refs, analysis::kScreenDefaultThreshold, false, withCorpus);
        CHECK(weighted.ok() && matchKeys(weighted.value()) == matchKeys(plain.value()));  // outcome and order unchanged
        CHECK(weighted.value().dump() ==
              analysis::originalityScreenJson(*song, refs, analysis::kScreenDefaultThreshold, false, withCorpus).value().dump());
    }

    // Refusals: background provenance and duplicate background labels.
    analysis::ScreenOptions bad = withCorpus;
    bad.background[1].provenance = "scraped";
    auto badProv = analysis::originalityScreenJson(scaleQuote, refs, analysis::kScreenDefaultThreshold, false, bad);
    CHECK(!badProv.ok() && badProv.error().code == "screen.provenance");
    bad = withCorpus;
    bad.background[1].label = bad.background[0].label;
    auto dup = analysis::originalityScreenJson(scaleQuote, refs, analysis::kScreenDefaultThreshold, false, bad);
    CHECK(!dup.ok() && dup.error().code == "screen.label");
    return 0;
}

// A synthetic 64-bar reference: one note per rhythm value, pitches from a fixed linear congruential sequence in 55..79.
// Bars 9-10 (1-based) are {8th, 8th, quarter, quarter, quarter}, bars 20-22 are half notes and bar 30 is eight 8ths.
struct LongRef {
    std::vector<Note> notes;
    std::vector<std::size_t> barFirst;  // index of the first note of each bar
};

LongRef longReference() {
    const std::vector<std::vector<Tick>> patterns = {
        {480, 480, 480, 480}, {240, 240, 480, 480, 480}, {480, 240, 240, 960}, {720, 240, 480, 480}, {240, 240, 240, 240, 960}};
    LongRef out;
    std::uint32_t lcg = 12345;
    auto next = [&lcg]() { return lcg = lcg * 1103515245u + 12345u, (lcg >> 16) & 0x7fff; };
    StableId id = 1;
    for (int bar = 1; bar <= 64; ++bar) {
        std::vector<Tick> rhythm = patterns[next() % patterns.size()];
        if (bar == 9 || bar == 10) rhythm = patterns[1];
        if (bar >= 20 && bar <= 22) rhythm = {960, 960};
        if (bar == 30) rhythm = std::vector<Tick>(8, 240);
        out.barFirst.push_back(out.notes.size());
        Tick at = static_cast<Tick>(bar - 1) * 1920;
        for (Tick d : rhythm) {
            out.notes.push_back(makeNote(id++, at, d, 55 + static_cast<int>(next() % 25)));
            at += d;
        }
    }
    return out;
}

// A song line: low unrelated quarter notes, then the given reference notes moved to start at bar 3 and transposed,
// then low unrelated quarter notes again. The jumps into and out of the copy (over two octaves) never occur in the
// reference, so the shared run is exactly the copy.
Composition songWith(const std::vector<Note>& copied, int transpose, int ppqScale = 1) {
    std::vector<Note> out;
    StableId id = 1;
    Tick at = 0;
    for (int i = 0; i < 8; ++i, at += 480) out.push_back(makeNote(id++, at, 480, 24 + (i * 5) % 4));
    if (!copied.empty()) {
        const Tick shift = at - copied.front().start;
        for (const auto& n : copied) out.push_back(makeNote(id++, n.start + shift, n.duration, n.pitch + transpose));
        at = copied.back().start + shift + copied.back().duration;
    }
    for (int i = 0; i < 8; ++i, at += 480) out.push_back(makeNote(id++, at, 480, 26 + (i * 3) % 4));
    for (auto& n : out) n.start *= ppqScale, n.duration *= ppqScale;
    Composition c = oneTrack("SONG", out);
    if (ppqScale != 1) c.timeMap = TimeMap(480 * ppqScale);
    return c;
}

std::vector<Note> slice(const std::vector<Note>& notes, std::size_t first, std::size_t count) {
    return {notes.begin() + static_cast<std::ptrdiff_t>(first), notes.begin() + static_cast<std::ptrdiff_t>(first + count)};
}

const Json* onlyMatch(const Json& report) {
    const auto& ms = report["matches"].asArray();
    return ms.size() == 1 ? &ms[0] : nullptr;
}

int caseSharedRun() {
    const LongRef ref = longReference();
    const std::vector<analysis::ScreenSource> refs = {sourceOf("long", oneTrack("REF", ref.notes))};
    auto screen = [&](const Composition& song) {
        return analysis::originalityScreenJson(song, refs, analysis::kScreenDefaultThreshold, false, analysis::ScreenOptions{});
    };
    const std::size_t b9 = ref.barFirst[8], b11 = ref.barFirst[10];
    const std::vector<Note> twoBars = slice(ref.notes, b9, b11 - b9);
    CHECK(twoBars.size() == 10);

    // AC-1: two exact bars, transposed, inside unrelated material.
    auto a = screen(songWith(twoBars, 3));
    CHECK(a.ok());
    const Json& ra = a.value();
    CHECK(ra["run_rule"]["min_notes"].asInt() == 6 && ra["run_rule"]["min_beats"].asInt() == 8);
    CHECK(ra["run_rule"]["version"].asString() == "mg-1243/1" && !ra["run_rule"]["exact"].asString().empty());
    const Json* ma = onlyMatch(ra);
    CHECK(ma != nullptr);
    CHECK((*ma)["overlap"].asDouble() < analysis::kScreenDefaultThreshold && !(*ma)["hit"].asBool());  // share-only: clear
    CHECK((*ma)["shared_run"]["notes"].asInt() == 10 && (*ma)["shared_run"]["beats"].asDouble() == 8.0);
    CHECK((*ma)["run_hit"].asBool());
    CHECK(ra["outcome"].asString() == "hit");
    CHECK(ra.dump() == screen(songWith(twoBars, 3)).value().dump());  // SC-003
    // The same song stored at 960 per quarter measures the same run.
    auto a960 = screen(songWith(twoBars, 3, 2));
    CHECK(a960.ok() && onlyMatch(a960.value()) != nullptr);
    CHECK((*onlyMatch(a960.value()))["shared_run"]["notes"].asInt() == 10 && a960.value()["outcome"].asString() == "hit");

    // AC-2: a one-beat overlap (two 8ths) is clear and gets no row.
    auto b = screen(songWith(slice(ref.notes, b9, 2), 0));
    CHECK(b.ok() && b.value()["outcome"].asString() == "clear");
    for (const auto& m : b.value()["matches"].asArray()) CHECK(!m["run_hit"].asBool());
    // One beat short: bars 9-10 without the last quarter (9 notes, 7 beats).
    auto c = screen(songWith(slice(ref.notes, b9, 9), 0));
    CHECK(c.ok() && c.value()["outcome"].asString() == "clear");
    for (const auto& m : c.value()["matches"].asArray()) {
        CHECK(!m["run_hit"].asBool());
        CHECK(m["shared_run"]["notes"].asInt() <= 9 && m["shared_run"]["beats"].asDouble() <= 7.0);
    }
    // One note short: five half notes of bars 20-22 (10 beats, 5 notes).
    auto d = screen(songWith(slice(ref.notes, ref.barFirst[19], 5), 0));
    CHECK(d.ok() && d.value()["outcome"].asString() == "clear");
    for (const auto& m : d.value()["matches"].asArray()) CHECK(!m["run_hit"].asBool());
    // Eight 8ths of bar 30: a shared n-gram (overlap > 0, the row exists) but only 4 beats, so no run hit.
    auto e = screen(songWith(slice(ref.notes, ref.barFirst[29], 8), 0));
    CHECK(e.ok() && e.value()["outcome"].asString() == "clear");
    const Json* me = onlyMatch(e.value());
    CHECK(me != nullptr && (*me)["overlap"].asDouble() > 0.0);
    CHECK((*me)["shared_run"]["notes"].asInt() == 8 && (*me)["shared_run"]["beats"].asDouble() == 4.0);
    CHECK(!(*me)["run_hit"].asBool());
    return 0;
}

// A 64-bar reference like longReference() with its own bar patterns: `forced` bars use {8th, 8th, quarter x3}; with
// `mirror` every pitch p becomes 134 - p (same rhythm, same number of distinct n-grams, other notes).
std::vector<Note> patternedReference(const std::vector<int>& forced, bool mirror) {
    const std::vector<std::vector<Tick>> patterns = {
        {480, 480, 480, 480}, {240, 240, 480, 480, 480}, {480, 240, 240, 960}, {720, 240, 480, 480}, {240, 240, 240, 240, 960}};
    std::vector<Note> out;
    std::uint32_t lcg = 777;
    auto next = [&lcg]() { return lcg = lcg * 1103515245u + 12345u, (lcg >> 16) & 0x7fff; };
    StableId id = 1;
    for (int bar = 1; bar <= 64; ++bar) {
        std::vector<Tick> rhythm = patterns[next() % patterns.size()];
        for (int f : forced)
            if (bar == f) rhythm = patterns[1];
        Tick at = static_cast<Tick>(bar - 1) * 1920;
        for (Tick d : rhythm) {
            const int p = 55 + static_cast<int>(next() % 25);
            out.push_back(makeNote(id++, at, d, mirror ? 134 - p : p));
            at += d;
        }
    }
    return out;
}

std::vector<Note> barsOf(const std::vector<Note>& notes, int firstBar, int lastBar) {
    std::vector<Note> out;
    for (const auto& n : notes)
        if (n.start >= static_cast<Tick>(firstBar - 1) * 1920 && n.start < static_cast<Tick>(lastBar) * 1920) out.push_back(n);
    return out;
}

// A song line of low quarter notes (24..27) over `bars` bars with each copy placed at its 1-based bar and transposed.
struct Placed {
    std::vector<Note> notes;
    int bar;
    int transpose;
};

Composition songPlacing(int bars, const std::vector<Placed>& copies, Tick scale = 1) {
    std::vector<Note> out;
    StableId id = 1;
    Tick at = 0;
    const Tick songEnd = static_cast<Tick>(bars) * 1920;
    int i = 0;
    for (const auto& c : copies) {
        const Tick place = static_cast<Tick>(c.bar - 1) * 1920;
        for (; at < place; at += 480, ++i) out.push_back(makeNote(id++, at, 480, 24 + (i * 5) % 4));
        const Tick origin = c.notes.front().start;
        for (const auto& n : c.notes)
            out.push_back(makeNote(id++, place + (n.start - origin) * scale, n.duration * scale, n.pitch + c.transpose));
        at = out.back().start + out.back().duration;
    }
    for (; at < songEnd; at += 480, ++i) out.push_back(makeNote(id++, at, 480, 24 + (i * 5) % 4));
    return oneTrack("SONG", out);
}

const Json* matchOf(const Json& report, const std::string& source) {
    for (const auto& m : report["matches"].asArray())
        if (m["source"].asString() == source) return &m;
    return nullptr;
}

bool spanIs(const Json& span, const char* track, int firstBar, int lastBar) {
    return span["track"].asString() == track && span["bars"].size() == 2 && span["bars"].asArray()[0].asInt() == firstBar &&
           span["bars"].asArray()[1].asInt() == lastBar &&
           span["start_tick"].asInt() == static_cast<std::int64_t>(firstBar - 1) * 1920 &&
           span["end_tick"].asInt() == static_cast<std::int64_t>(lastBar) * 1920;
}

int casePassage() {
    const std::vector<Note> refA = patternedReference({9, 10, 25, 26}, false);
    const std::vector<Note> refB = patternedReference({9, 10, 25, 26}, true);
    auto screen = [](const Composition& song, const std::vector<analysis::ScreenSource>& refs) {
        return analysis::originalityScreenJson(song, refs, analysis::kScreenDefaultThreshold, false, analysis::ScreenOptions{});
    };

    // AC-1: reference bars 9-10 at song bars 17-18.
    const std::vector<analysis::ScreenSource> one = {sourceOf("A", oneTrack("REF", refA))};
    const Composition song1 = songPlacing(24, {{barsOf(refA, 9, 10), 17, 2}});
    auto a = screen(song1, one);
    CHECK(a.ok());
    const Json* ma = matchOf(a.value(), "A");
    CHECK(ma != nullptr && (*ma)["passage"]["located"].asBool());
    CHECK(spanIs((*ma)["passage"]["song"], "SONG", 17, 18));
    CHECK(spanIs((*ma)["passage"]["reference"], "REF", 9, 10));
    CHECK(a.value().dump() == screen(song1, one).value().dump());  // SC-003

    // AC-2: two sources with equal overlaps, each quoted once; then the same with the labels swapped.
    const Composition song2 = songPlacing(24, {{barsOf(refA, 9, 10), 5, 2}, {barsOf(refB, 25, 26), 17, -2}});
    for (bool swapped : {false, true}) {
        const std::string onA = swapped ? "B" : "A", onB = swapped ? "A" : "B";
        std::vector<analysis::ScreenSource> two = {sourceOf(onA, oneTrack("REF", refA)), sourceOf(onB, oneTrack("REF", refB))};
        if (swapped) std::swap(two[0], two[1]);  // label order differs from note order
        auto b = screen(song2, two);
        CHECK(b.ok() && b.value()["matches"].size() == 2);
        const Json* mA = matchOf(b.value(), onA);
        const Json* mB = matchOf(b.value(), onB);
        CHECK(mA != nullptr && mB != nullptr);
        CHECK((*mA)["overlap"].asDouble() > 0.0 && (*mA)["overlap"].asDouble() == (*mB)["overlap"].asDouble());
        CHECK(spanIs((*mA)["passage"]["song"], "SONG", 5, 6) && spanIs((*mA)["passage"]["reference"], "REF", 9, 10));
        CHECK(spanIs((*mB)["passage"]["song"], "SONG", 17, 18) && spanIs((*mB)["passage"]["reference"], "REF", 25, 26));
    }

    // Near-literal only: every length tripled keeps the n-grams but not the exact steps of the quote, so the quoted
    // ten notes are not located as one run. A chance run of a few notes elsewhere may still exist; when the passage
    // is not located the reason is stated.
    auto c = screen(songPlacing(30, {{barsOf(refA, 9, 10), 9, 0}}, 3), one);
    CHECK(c.ok());
    const Json* mc = matchOf(c.value(), "A");
    CHECK(mc != nullptr && (*mc)["overlap"].asDouble() > 0.0);
    CHECK((*mc)["shared_run"]["notes"].asInt() < analysis::kScreenRunMinNotes && !(*mc)["run_hit"].asBool());
    if (!(*mc)["passage"]["located"].asBool()) {
        CHECK((*mc)["passage"]["reason"].asString() == "no exact shared run");
    } else {
        CHECK(!spanIs((*mc)["passage"]["reference"], "REF", 9, 10));
    }

    // FR-003 deterministically: quarters against the same pitches in dotted halves share every n-gram (equal length
    // ratios) but no exact step (onset distance and length differ), so the match is not located and says why.
    std::vector<Note> quarters, slow;
    const int zig[] = {60, 64, 62, 67, 65, 69, 67, 72, 71, 74, 72, 76};
    for (int i = 0; i < 12; ++i) {
        quarters.push_back(makeNote(static_cast<StableId>(i + 1), i * 480, 480, zig[i]));
        slow.push_back(makeNote(static_cast<StableId>(i + 1), i * 1440, 1440, zig[i]));
    }
    auto d = screen(oneTrack("SONG", slow), {sourceOf("Q", oneTrack("REF", quarters))});
    CHECK(d.ok());
    const Json* md = matchOf(d.value(), "Q");
    CHECK(md != nullptr && (*md)["overlap"].asDouble() > 0.0 && (*md)["shared_run"]["notes"].asInt() < 2);
    CHECK(!(*md)["passage"]["located"].asBool() && (*md)["passage"]["reason"].asString() == "no exact shared run");
    return 0;
}

std::string idsOf(const evo::DiversityResult<Composition>& r) {
    std::string out;
    for (const auto& m : r.finalSet) out += m.id + ",";
    return out;
}

int caseQdReference() {
    const Composition song = devSong();
    evo::DiversityConfig cfg;
    cfg.method = evo::DiversityMethod::QualityDiversity;
    cfg.evaluations = 24;
    cfg.seed = 5;
    cfg.gridLow = {0.0, 0.0};
    cfg.gridHigh = {1.0, 1.0};
    cfg.gridBins = {4, 4};
    const evo::ScoreFn fitness = [](const Composition& c) {
        std::size_t n = 0;
        for (const auto& t : c.tracks) n += t.notes.size();
        return static_cast<double>(n % 97) / 97.0;
    };
    auto search = [&](const std::vector<analysis::ScreenSource>& refs, evo::ReferencePolicy policy) {
        evo::CompositionSearchOptions opt;
        opt.references = refs;
        opt.referencePolicy = policy;
        return evo::diversitySearchCompositions(song, cfg, fitness, opt);
    };
    const std::vector<analysis::ScreenSource> self = {sourceOf("dev-song", song)};
    const std::vector<analysis::ScreenSource> other = {sourceOf("unrelated", unrelatedRef())};

    // AC-2 first: without references the report has no reference_screen.
    auto plain = search({}, evo::ReferencePolicy::Flag);
    CHECK(plain.ok() && !plain.value().finalSet.empty());
    CHECK(!plain.value().report.toJson().contains("reference_screen"));

    // AC-1: the song as its own approved reference flags at least one candidate; the final set is unchanged.
    auto flagged = search(self, evo::ReferencePolicy::Flag);
    CHECK(flagged.ok());
    const Json fj = flagged.value().report.toJson();
    const Json& rs = fj["reference_screen"];
    CHECK(rs["policy"].asString() == "flag" && rs["references"].size() == 1 && rs["references"].asArray()[0].asString() == "dev-song");
    CHECK(rs["threshold"].asDouble() == analysis::kScreenDefaultThreshold && rs["run_rule_version"].asString() == "mg-1243/1");
    CHECK(rs["items"].size() == flagged.value().finalSet.size() && rs["excluded"].asInt() == 0);
    CHECK(rs["flagged"].size() >= 1);  // an empty reference list (today) flags nothing
    for (const auto& item : rs["items"].asArray()) {
        if (item["outcome"].asString() == "hit") {
            CHECK(item["matched"].size() == 1 && item["matched"].asArray()[0].asString() == "dev-song");
        }
    }
    CHECK(idsOf(flagged.value()) == idsOf(plain.value()));
    Json withoutScreen = fj;
    withoutScreen.mutObject().erase("reference_screen");
    CHECK(withoutScreen.dump() == plain.value().report.toJson().dump());  // AC-2: the rest of the report is unchanged
    CHECK(fj.dump() == search(self, evo::ReferencePolicy::Flag).value().report.toJson().dump());  // SC-004

    // An unrelated reference flags nothing.
    auto clean = search(other, evo::ReferencePolicy::Flag);
    CHECK(clean.ok() && clean.value().report.toJson()["reference_screen"]["flagged"].size() == 0);

    // Exclude: no flagged candidate remains and the count is reported.
    auto excluded = search(self, evo::ReferencePolicy::Exclude);
    CHECK(excluded.ok());
    const Json ej = excluded.value().report.toJson();
    const Json& es = ej["reference_screen"];
    CHECK(es["policy"].asString() == "exclude");
    CHECK(es["excluded"].asInt() == static_cast<std::int64_t>(es["flagged"].size()) && es["excluded"].asInt() >= 1);
    CHECK(excluded.value().finalSet.size() + es["flagged"].size() == es["items"].size());
    CHECK(ej["final_set_size"].asDouble() == static_cast<double>(excluded.value().finalSet.size()));
    for (const auto& m : excluded.value().finalSet) {
        for (const auto& id : es["flagged"].asArray()) {
            CHECK(m.id != id.asString());
        }
    }

    // A refused provenance stops the search before it starts.
    std::vector<analysis::ScreenSource> bad = self;
    bad[0].provenance = "scraped";
    auto refused = search(bad, evo::ReferencePolicy::Flag);
    CHECK(!refused.ok() && refused.error().code == "screen.provenance");
    return 0;
}


// MG-2633 AC-1 (backlog.r8_360.ac01): the all_voice report locates the planted inner voice (song track and voice,
// reference track and voice, both spans, run length) and states the tolerance; the unrelated reference is not located
// and its whole-piece entries say why; the top report carries no voice_locations; reruns are identical.
int caseInnerVoiceLocate() {
    const Composition dev = devSong();
    analysis::ScreenOptions top, all;
    all.mode = analysis::ScreenMode::AllVoice;
    auto inner = analysis::plantTransform(dev, {"dev", "inner_voice", 1, 7});
    CHECK(inner.ok());
    const Json& label = inner.value().label;
    const Composition reference = oneTrack("REF", labelNotes(label["source"]["notes"]));
    const std::vector<Note> planted = labelNotes(label["occurrences"].asArray()[0]["notes"]);
    CHECK(planted.size() >= 7);
    Track pad;
    pad.name = "PAD";
    pad.role = TrackRole::Pad;
    StableId id = 1;
    for (std::size_t i = 0; i < planted.size(); ++i) {
        const Note& m = planted[i];
        pad.notes.push_back(makeNote(id++, m.start, m.duration, 100 + static_cast<int>((i * 5) % 7)));
        pad.notes.push_back(makeNote(id++, m.start, m.duration, m.pitch));
        pad.notes.push_back(makeNote(id++, m.start, m.duration, 30));
    }
    Composition padSong;
    padSong.tracks.push_back(pad);
    const std::vector<analysis::ScreenSource> refs = {sourceOf("reference", reference), sourceOf("unrelated", unrelatedRef())};

    auto topReport = analysis::originalityScreenJson(padSong, refs, analysis::kScreenDefaultThreshold, false, top);
    CHECK(topReport.ok() && !topReport.value().contains("voice_locations"));

    auto rep = analysis::originalityScreenJson(padSong, refs, analysis::kScreenDefaultThreshold, false, all);
    CHECK(rep.ok());
    const Json& a = rep.value();
    CHECK(a.contains("voice_locations"));
    const Json& vl = a["voice_locations"];
    CHECK(vl["tolerance"]["min_notes"].asInt() == analysis::kScreenRunMinNotes);
    CHECK(vl["tolerance"]["mismatches"].asInt() == 0);
    CHECK(vl["tolerance"]["rhythm"].asString() == "ignored");
    CHECK(vl["dropped"].asInt() == 0);
    const auto& entries = vl["entries"].asArray();
    CHECK(!entries.empty());
    // The longest location of the planted source: the pad's middle voice against the reference line, whole length.
    const Json& first = entries[0];
    CHECK(first["source"].asString() == "reference");
    CHECK(first["song"]["track"].asString() == "PAD");
    CHECK(first["song"]["voice"].asString() == "top2" || first["song"]["voice"].asString() == "bottom2");
    CHECK(first["reference"]["track"].asString() == "REF");
    CHECK(first["notes"].asInt() == static_cast<std::int64_t>(planted.size()));
    CHECK(first["song"]["start_tick"].asInt() == static_cast<std::int64_t>(planted.front().start));
    CHECK(first["song"]["bars"].asArray().size() == 2);
    CHECK(first["reference"]["bars"].asArray().size() == 2);
    for (const auto& e : entries) CHECK(e["source"].asString() != "unrelated");
    for (const auto& e : a["representations"].asArray()) {
        if (e["source"].asString() == "reference") CHECK(e["located"].asBool());
        if (e["source"].asString() == "unrelated")
            CHECK(!e["located"].asBool() && !e["located_reason"].asString().empty());
    }
    CHECK(a["outcome"].asString() == "hit");  // unchanged outcome rule
    auto again = analysis::originalityScreenJson(padSong, refs, analysis::kScreenDefaultThreshold, false, all);
    CHECK(again.ok() && again.value().dump() == a.dump());
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(screen_modes_check, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: screen_modes_check <case>\n");
        return 2;
    }
    const std::string which = argv[1];
    int rc = 2;
    if (which == "all_voice") rc = caseAllVoice();
    else if (which == "weighted") rc = caseWeighted();
    else if (which == "shared_run") rc = caseSharedRun();
    else if (which == "passage") rc = casePassage();
    else if (which == "qd_reference") rc = caseQdReference();
    else if (which == "inner_voice_locate") rc = caseInnerVoiceLocate();
    else std::fprintf(stderr, "unknown case %s\n", which.c_str());
    if (rc == 0) std::printf("screen_modes_check %s: OK\n", which.c_str());
    return rc;
}
