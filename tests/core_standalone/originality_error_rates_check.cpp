// MG-3807: approved references and measured error rates of the originality screen. Every song here is made up from a
// fixed whole-number sequence; the counts describe the detector on these pairs only, never on real music.
//   measure    - prints the counts per mode and kind (the source of the published counts)
//   provenance - an unapproved reference stops the screen; approved ones carry name, version and approver
//   rates      - a new measurement equals the published counts; both denominators, threshold and rule are reported
//   outputs    - the exported file and the report of every mode carry the detector version and the rates
// Usage: originality_error_rates_check <case> [work folder].
#include "mg_test_main.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#include "midigenesis/analysis/originality_error_rates.h"
#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/export/package.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace {
using namespace mg;
using analysis::ScreenMode;

constexpr std::array kModes = {ScreenMode::Top, ScreenMode::AllVoice, ScreenMode::Combined};
constexpr int kPairsPerKind = 20;

// ---------------- made-up lines ----------------

struct Sequence {
    std::uint32_t state;
    int below(int n) {
        state = state * 1664525u + 1013904223u;
        return static_cast<int>((state >> 16) % static_cast<std::uint32_t>(n));
    }
};

struct Tone {
    int pitch;
    Tick length;
};
using Tones = std::vector<Tone>;

int scalePitch(int degree) {  // a major scale from 48, so degree 7 is one octave up
    constexpr int kMajor[7] = {0, 2, 4, 5, 7, 9, 11};
    return 48 + 12 * (degree / 7) + kMajor[degree % 7];
}

// Quarter notes with some eighths and halves.
Tick someLength(Sequence& s) {
    constexpr Tick kLengths[6] = {240, 480, 480, 480, 480, 960};
    return kLengths[s.below(6)];
}

// A walk of one to three steps in the scale: neighbours of two songs often move alike, as tunes in one key do.
Tones scaleWalk(Sequence& s, int count) {
    Tones out;
    int degree = 7;
    for (int i = 0; i < count; ++i) {
        const int step = 1 + s.below(3);
        const bool up = degree < 3 || (degree < 14 && s.below(2) == 1);
        degree += up ? step : -step;
        out.push_back({scalePitch(degree), someLength(s)});
    }
    return out;
}

Tones chromaticWander(Sequence& s, int count) {
    Tones out;
    for (int i = 0; i < count; ++i) out.push_back({55 + s.below(18), someLength(s)});
    return out;
}

void add(Tones& to, const Tones& from) { to.insert(to.end(), from.begin(), from.end()); }

std::vector<Note> notesOf(const Tones& tones) {
    std::vector<Note> out;
    Tick at = 0;
    for (const Tone& t : tones) {
        Note n;
        n.id = static_cast<StableId>(out.size() + 1);
        n.start = at;
        n.duration = t.length;
        n.pitch = t.pitch;
        out.push_back(n);
        at += t.length;
    }
    return out;
}

void addTrack(Composition& c, const std::string& name, std::vector<Note> notes) {
    Track t;
    t.name = name;
    t.role = TrackRole::Lead;
    t.notes = std::move(notes);
    c.tracks.push_back(std::move(t));
}

Composition songOf(const Tones& tones) {
    Composition c;
    addTrack(c, "LEAD", notesOf(tones));
    return c;
}

// ---------------- planted pairs ----------------

struct Pair {
    std::string kind;
    bool copy = false;
    Composition song, reference;
};

// The song has 24 notes of its own, then `quote`, then 24 more. The notes beside the quote are moved so that they never
// continue it.
Tones around(Sequence& s, const Tones& quote) {
    Tones song = scaleWalk(s, 24);
    song.back().pitch = quote.front().pitch + 13;
    add(song, quote);
    Tones after = scaleWalk(s, 24);
    after.front().pitch = quote.back().pitch + 13;
    add(song, after);
    return song;
}

Pair makePair(const std::string& kind, int index, std::uint32_t kindSeed) {
    Sequence s{kindSeed * 7919u + static_cast<std::uint32_t>(index) * 104729u + 1u};
    Tones line = scaleWalk(s, 32);
    Pair p;
    p.kind = kind;
    p.copy = true;
    const auto finish = [&](const Tones& song) {
        p.song = songOf(song);
        p.reference = songOf(line);
        return p;
    };

    // With a copy.
    if (kind == "exact") return finish(around(s, line));
    if (kind == "transposed") {
        Tones quote = line;
        const int shift = 1 + s.below(6);
        for (Tone& t : quote) t.pitch += shift;
        return finish(around(s, quote));
    }
    if (kind == "changed_notes") {  // one note in six
        Tones quote = line;
        for (std::size_t i = 3; i < quote.size(); i += 6) quote[i].pitch += s.below(2) ? 2 : -2;
        return finish(around(s, quote));
    }
    if (kind == "other_rhythm") {
        Tones quote = line;
        for (Tone& t : quote) t.length = someLength(s);
        return finish(around(s, quote));
    }
    if (kind == "added_notes") {  // one extra note after every fourth: a fifth of the copy
        Tones quote;
        for (std::size_t i = 0; i < line.size(); ++i) {
            quote.push_back(line[i]);
            if (i % 4 != 3) continue;
            quote.back().length /= 2;
            quote.push_back({line[i].pitch + 1, line[i].length / 2});
        }
        return finish(around(s, quote));
    }
    if (kind == "short_passage") {  // eight notes of a quarter or longer
        Tones quote(line.begin() + 8, line.begin() + 16);
        for (std::size_t i = 0; i < quote.size(); ++i) {
            quote[i].length = i % 3 ? 480 : 960;
            line[8 + i].length = quote[i].length;
        }
        return finish(around(s, quote));
    }
    if (kind == "inner_voice") {  // other voices above and below on every note
        p = finish(line);
        std::vector<Note> notes = p.song.tracks[0].notes, chord;
        for (const Note& n : notes) {
            Note above = n, below = n;
            above.pitch = 86 + s.below(12);
            below.pitch = 30 + s.below(12);
            for (const Note& v : {above, n, below}) chord.push_back(v);
        }
        for (std::size_t i = 0; i < chord.size(); ++i) chord[i].id = static_cast<StableId>(i + 1);
        p.song.tracks[0].notes = chord;
        return p;
    }
    if (kind == "two_tracks") {  // note by note in turn
        p = finish(line);
        std::vector<Note> parts[2];
        for (std::size_t i = 0; i < p.song.tracks[0].notes.size(); ++i) parts[i % 2].push_back(p.song.tracks[0].notes[i]);
        p.song.tracks.clear();
        addTrack(p.song, "LEFT", parts[0]);
        addTrack(p.song, "RIGHT", parts[1]);
        return p;
    }

    // Without a copy.
    p.copy = false;
    if (kind == "unrelated") {
        line = chromaticWander(s, 32);
        return finish(chromaticWander(s, 56));
    }
    if (kind == "same_scale") return finish(scaleWalk(s, 56));
    if (kind == "same_rhythm") {
        Tones song = scaleWalk(s, 32);
        for (std::size_t i = 0; i < song.size(); ++i) song[i].length = line[i].length;
        return finish(song);
    }
    if (kind == "below_minimum") {  // seven notes, one fewer than a copy needs
        const Tones quote(line.begin() + 8, line.begin() + 15);
        return finish(around(s, quote));
    }
    if (kind == "common_figure") {  // both songs run up one octave in eighths: eight notes, four beats
        Tones run;
        for (int degree = 7; degree < 15; ++degree) run.push_back({scalePitch(degree), 240});
        line = around(s, run);
        return finish(around(s, run));
    }
    std::fprintf(stderr, "unknown kind %s\n", kind.c_str());
    return p;
}

std::vector<Pair> plantedPairs() {
    const char* const kinds[] = {"exact",       "transposed", "changed_notes", "other_rhythm", "added_notes", "short_passage", "inner_voice",
                                 "two_tracks",  "unrelated",  "same_scale",    "same_rhythm",  "below_minimum", "common_figure"};
    std::vector<Pair> out;
    std::uint32_t kindSeed = 1;
    for (const char* kind : kinds) {
        for (int i = 0; i < kPairsPerKind; ++i) out.push_back(makePair(kind, i, kindSeed));
        ++kindSeed;
    }
    return out;
}

// ---------------- screens ----------------

analysis::ScreenSource sourceOf(const std::string& label, const std::string& provenance, const Composition& song) {
    analysis::ScreenSource s;
    s.label = label;
    s.provenance = provenance;
    s.lines = analysis::screenLinesOf(song);
    s.score = song;
    return s;
}

Result<Json> screened(const Composition& song, const std::vector<analysis::ScreenSource>& refs, ScreenMode mode,
                      double threshold = analysis::kScreenDefaultThreshold) {
    analysis::ScreenOptions options;
    options.mode = mode;
    return analysis::originalityScreenJson(song, refs, threshold, threshold != analysis::kScreenDefaultThreshold, options);
}

// -1 when a pair could not be screened.
int isHit(const Pair& p, ScreenMode mode) {
    const auto r = screened(p.song, {sourceOf("planted", "original", p.reference)}, mode);
    return r.ok() ? r.value()["outcome"].asString() == "hit" : -1;
}

analysis::ScreenErrorCounts measured(const std::vector<Pair>& pairs, ScreenMode mode, bool print) {
    analysis::ScreenErrorCounts total;
    for (std::size_t first = 0; first < pairs.size(); first += kPairsPerKind) {
        int hits = 0;
        for (std::size_t i = first; i < first + kPairsPerKind; ++i) {
            const int hit = isHit(pairs[i], mode);
            if (hit < 0) return {-1, -1, -1, -1};
            hits += hit;
        }
        const bool copy = pairs[first].copy;
        (copy ? total.copyPairs : total.noCopyPairs) += kPairsPerKind;
        (copy ? total.misses : total.falseHits) += copy ? kPairsPerKind - hits : hits;
        if (print)
            std::printf("%-10s %-14s %-7s %2d hits of %d\n", analysis::screenModeName(mode), pairs[first].kind.c_str(), copy ? "copy" : "no copy",
                        hits, kPairsPerKind);
    }
    return total;
}

int caseMeasure() {
    const auto pairs = plantedPairs();
    for (const ScreenMode mode : kModes) {
        const auto c = measured(pairs, mode, true);
        std::printf("%s: false hits %d of %d, misses %d of %d\n", analysis::screenModeName(mode), c.falseHits, c.noCopyPairs, c.misses, c.copyPairs);
    }
    return 0;
}

int caseProvenance() {
    Sequence s{17};
    const Composition song = songOf(scaleWalk(s, 32)), first = songOf(scaleWalk(s, 32)), second = songOf(scaleWalk(s, 32));
    auto own = sourceOf("own tune", "original", first);
    auto approved = sourceOf("approved tune", "approved:written consent", second);
    approved.version = "2026-05";
    approved.approvedBy = "test approver";
    auto unapproved = sourceOf("found tune", "scraped from somewhere", song);  // an exact copy, so a comparison would be a hit

    for (const ScreenMode mode : kModes) {
        const auto refused = screened(song, {own, approved, unapproved}, mode);
        CHECK(!refused.ok());  // planted failure: the unapproved reference is compared
        CHECK(refused.error().code == "screen.provenance");
        CHECK(refused.error().message.find("found tune") != std::string::npos);

        const auto r = screened(song, {own, approved}, mode);
        CHECK(r.ok());
        const auto& sources = r.value()["sources"].asArray();
        CHECK(sources.size() == 2);
        CHECK(sources[0]["label"].asString() == "own tune");
        CHECK(sources[0]["version"].asString().starts_with("sha256:") && sources[0]["version"].asString().size() == 71);
        CHECK(sources[0]["version_source"].asString() == "content");
        CHECK(sources[0]["approval"].asString() == "own_work");
        CHECK(sources[0]["approved_by"].asString() == "not needed: own work");
        CHECK(sources[1]["label"].asString() == "approved tune");
        CHECK(sources[1]["version"].asString() == "2026-05");
        CHECK(sources[1]["version_source"].asString() == "stated");
        CHECK(sources[1]["approval"].asString() == "approved");
        CHECK(sources[1]["approved_by"].asString() == "test approver");
    }

    // One name, two texts: two versions. No approver stated: the report says so.
    const auto a = screened(song, {sourceOf("tune", "approved:note", first)}, ScreenMode::Top);
    const auto b = screened(song, {sourceOf("tune", "approved:note", second)}, ScreenMode::Top);
    CHECK(a.ok() && b.ok());
    const Json& sa = a.value()["sources"].asArray()[0];
    CHECK(sa["version"].asString() != b.value()["sources"].asArray()[0]["version"].asString());
    CHECK(sa["approved_by"].asString() == "not named");

    // A record must be one line of at most 128 bytes.
    for (const std::string& bad : {std::string("two\nlines"), std::string(129, 'x')}) {
        auto wrong = approved;
        wrong.version = bad;
        CHECK(screened(song, {wrong}, ScreenMode::Top).error().code == "screen.reference_record");
        wrong = approved;
        wrong.approvedBy = bad;
        CHECK(screened(song, {wrong}, ScreenMode::Top).error().code == "screen.reference_record");
    }
    return 0;
}

int caseRates() {
    const auto pairs = plantedPairs();
    CHECK(pairs.size() == 260);
    for (const auto& p : pairs)
        for (const Composition* c : {&p.song, &p.reference}) {
            std::size_t notes = 0;
            for (const auto& t : c->tracks) notes += t.notes.size();
            CHECK(notes <= 100);  // as the published basis says
        }
    for (const ScreenMode mode : kModes) {
        const auto now = measured(pairs, mode, false);
        const auto published = analysis::publishedErrorCounts(mode);
        if (!(now == published))
            std::fprintf(stderr, "%s: measured false hits %d of %d, misses %d of %d\n", analysis::screenModeName(mode), now.falseHits, now.noCopyPairs,
                         now.misses, now.copyPairs);
        CHECK(now == published);  // planted failure: a count that was not measured
        const auto r = screened(pairs[0].song, {}, mode);
        CHECK(r.ok());
        const Json& rates = r.value()["error_rates"];
        CHECK(rates["false_hits"]["count"].asInt() == now.falseHits && rates["false_hits"]["of"].asInt() == 100);
        CHECK(rates["misses"]["count"].asInt() == now.misses && rates["misses"]["of"].asInt() == 160);
        CHECK(rates["threshold"].asDouble() == analysis::kScreenDefaultThreshold);
        CHECK(rates["adjudication"].asString().find("at least 8 notes") != std::string::npos);
        CHECK(rates["basis"].asString().find("planted synthetic pairs") != std::string::npos);
        CHECK(rates["basis"].asString().find("not error rates for real music") != std::string::npos);
    }
    return 0;
}

bool namesDetectorAndRates(const Json& report, ScreenMode mode) {
    const Json& rates = report["error_rates"];
    return report["matches"].isArray() && rates["mode"].asString() == analysis::screenModeName(mode) &&
           rates["detector"]["name"].asString() == analysis::kScreenDetectorName &&
           rates["detector"]["version"].asString() == analysis::kScreenDetectorVersion && rates["false_hits"]["of"].asInt() == 100 &&
           rates["misses"]["of"].asInt() == 160;
}

int caseOutputs(const std::filesystem::path& work) {
    namespace fs = std::filesystem;
    const Pair p = makePair("exact", 0, 1);
    const std::vector<analysis::ScreenSource> refs = {sourceOf("planted", "original", p.reference)};
    for (const ScreenMode mode : kModes) {
        const auto r = screened(p.song, refs, mode);
        CHECK(r.ok() && r.value()["outcome"].asString() == "hit");
        CHECK(namesDetectorAndRates(r.value(), mode));  // planted failure: only hits
        CHECK(r.value()["error_rates"]["threshold_matches"].asBool());
        const auto other = screened(p.song, refs, mode, 0.5);
        CHECK(other.ok() && !other.value()["error_rates"]["threshold_matches"].asBool());
    }

    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    exporter::BundleOptions opt;
    opt.renderAudio = opt.includeVariations = opt.includeMusicXml = false;
    opt.originalityScreen = true;
    opt.screenSources = refs;
    CHECK(exporter::exportBundle(p.song, nullptr, work.string(), "bundle", opt).ok());
    std::ifstream in(work / "bundle" / "originality_screen.json", std::ios::binary);
    const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    const auto file = Json::parse(text);
    CHECK(file.ok() && namesDetectorAndRates(file.value(), ScreenMode::Top));
    fs::remove_all(work, ec);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(originality_error_rates_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "measure") rc = caseMeasure();
    else if (which == "provenance") rc = caseProvenance();
    else if (which == "rates") rc = caseRates();
    else if (which == "outputs" && argc > 2) rc = caseOutputs(argv[2]);
    else std::fprintf(stderr, "usage: originality_error_rates_check measure|provenance|rates|outputs <work folder>\n");
    if (rc == 0) std::printf("originality_error_rates_check %s: OK\n", which.c_str());
    return rc;
}
