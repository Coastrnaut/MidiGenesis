// MG-2700: the voice-leading details (midigenesis/theory/voice_details.h). Planted songs with known answers.
//   details              core.voice_details: split parts, intended parallels, part pairs, leading tones by key
//   nochange SONGS FILE  core.voice_no_change: on the 24 plan item 004 songs, song by song and in one place: the six
//                        voice metrics equal the committed baseline, each rate equals its located findings and counted places, the pair totals
//                        equal the crossing metric, and building the details does not change those reports
//   chords               core.voice_chord_labels: the roman name given to each chord of a song, from its notes and key
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/theory/voice_details.h"

namespace {
using namespace mg;
namespace fs = std::filesystem;
using theory::VoiceStyle;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++failures;
}

constexpr Tick kHalf = 960;

// One part; every inner list is one chord of a half note.
Track part(const std::string& name, TrackRole role, const std::vector<std::vector<int>>& chords) {
    Track t;
    t.name = name;
    t.role = role;
    Tick at = 0;
    for (const std::vector<int>& chord : chords) {
        for (int pitch : chord) {
            Note n;
            n.start = at;
            n.duration = kHalf;
            n.pitch = pitch;
            t.notes.push_back(n);
        }
        at += kHalf;
    }
    return t;
}

Composition song(const std::vector<Track>& tracks, int tonic = 0, const std::string& scale = "major") {
    Composition c;
    c.key = {tonic, scale};
    c.keyDeclared = true;
    c.tracks = tracks;
    return c;
}

theory::VoiceDetails detailsOf(const Composition& c, VoiceStyle style = VoiceStyle::None) {
    auto d = theory::voiceDetails(c, style);
    check(d.ok(), "the details can be built");
    return d.ok() ? std::move(d).take() : theory::VoiceDetails{};
}

std::size_t parallels(const std::vector<theory::Finding>& findings) {
    return static_cast<std::size_t>(std::count_if(findings.begin(), findings.end(), [](const theory::Finding& f) {
        return f.ruleId == "vl.parallel_fifths" || f.ruleId == "vl.parallel_octaves_unisons";
    }));
}

void checkSplitParts() {
    const Composition c = song({part("Keys", TrackRole::Piano, {{60, 64}, {62, 65}, {64, 67}}), part("Bass", TrackRole::Bass, {{36}, {38}, {40}})});
    const auto d = detailsOf(c);
    check(d.splitParts.size() == 1, "one part is read as lines");
    if (d.splitParts.size() == 1) check(d.splitParts[0].name == "Keys" && d.splitParts[0].track == 0 && d.splitParts[0].lines == 2, "Keys has two lines");
    check(d.voice.definitionsVersion == 2, "the details use the version 2 reading");
}

void checkIntendedParallels() {
    const std::vector<std::vector<int>> riff{{40, 47}, {43, 50}, {45, 52}};
    const Composition power = song({part("Guitar", TrackRole::Guitar, riff)}, 4, "minor");
    const auto plain = detailsOf(power);
    const auto styled = detailsOf(power, VoiceStyle::PowerChords);
    check(plain.intended.empty() && parallels(plain.voice.findings) == 2, "without a style the riff has two parallel fifths");
    check(styled.intended.size() == 2 && parallels(styled.voice.findings) == 0, "with the style both are intended");
    if (styled.intended.size() == 2) check(styled.intended[0].bar == 1 && styled.intended[0].beat == 3.0, "an intended parallel keeps its bar and beat");

    for (const std::vector<int>& next : {std::vector<int>{50, 53, 57}, std::vector<int>{50, 54, 57}}) {  // a minor and a major triad
        const Composition triads = song({part("Keys", TrackRole::Piano, {{48, 52, 55}, next})});
        const auto moved = detailsOf(triads, VoiceStyle::PowerChords);
        check(moved.intended.empty() && parallels(moved.voice.findings) == 1, "parallel triads stay a finding");
    }

    const Composition between = song({part("Lead", TrackRole::Lead, {{67}, {69}}), part("Bass", TrackRole::Bass, {{36}, {38}})});
    const auto crossed = detailsOf(between, VoiceStyle::PowerChords);
    check(crossed.intended.empty() && parallels(crossed.voice.findings) == 1, "a parallel between two parts stays a finding");

    check(theory::isPowerChord({40, 47, 52}) && theory::isPowerChord({47, 52}) && theory::isPowerChord({40, 52}), "root, fifth and octave are a power chord");
    check(!theory::isPowerChord({40}) && !theory::isPowerChord({40, 43, 47}) && !theory::isPowerChord({40, 44, 47}) && !theory::isPowerChord({40, 46}), "one note, both triads and a tritone are not");
}

void checkPairs() {
    // Lead (median 67) and Keys (median 60): distances 7, -5 (crossed), 10; then only Lead sounds.
    const Composition c = song({part("Keys", TrackRole::Piano, {{60}, {72}, {57}}), part("Lead", TrackRole::Lead, {{67}, {67}, {67}, {67}}),
                                part("Drums", TrackRole::Drums, {{36}, {38}})});
    const auto d = detailsOf(c);
    check(d.pairs.size() == 1, "drums are in no pair");
    if (d.pairs.size() == 1) {
        const theory::PartPair& p = d.pairs[0];
        check(p.higher == "Lead" && p.lower == "Keys" && p.ordered, "the pair is ordered by median pitch");
        check(p.moments == 3 && p.crossings == 1, "three shared moments, one crossing");
        check(p.crossingShare && *p.crossingShare == 1.0 / 3.0, "the share is one third");
        check(p.meanDistance && *p.meanDistance == 4.0, "the mean distance is 4 semitones");
    }

    Track late = part("Late", TrackRole::Pad, {{50}});
    for (Note& n : late.notes) n.start = 8 * kHalf;
    const auto apart = detailsOf(song({part("Lead", TrackRole::Lead, {{67}}), late}));
    check(apart.pairs.size() == 1 && apart.pairs[0].moments == 0 && !apart.pairs[0].crossingShare && !apart.pairs[0].meanDistance,
          "parts that never sound together have no share and no distance");
    const Json shown = theory::voiceDetailsJson(apart)["pairs"].asArray().at(0);
    check(shown["crossing_share"].isNull() && shown["mean_distance"].isNull(), "the report shows them as not available");

    const auto even = detailsOf(song({part("One", TrackRole::Lead, {{60}, {64}, {67}}), part("Two", TrackRole::Pad, {{67}, {64}, {60}})}));
    check(even.pairs.size() == 1 && !even.pairs[0].ordered && !even.pairs[0].crossingShare, "equal medians have no order and no share");
    check(even.pairs.size() == 1 && even.pairs[0].meanDistance && *even.pairs[0].meanDistance == 14.0 / 3.0, "their distance is still shown");
}

void checkLeadingTones() {
    // B4 leaps to G4 twice (bars 1 and 3): in C major an unresolved leading tone.
    const std::vector<std::vector<int>> line{{71}, {67}, {60}, {60}, {71}, {67}, {60}, {60}};
    const auto counts = [&](const std::string& scale) { return detailsOf(song({part("Lead", TrackRole::Lead, line)}, 0, scale)).leadingTone; };
    check(counts("major").applies == 2 && counts("major").leftOut == 0, "both apply in major");
    check(counts("harmonic_minor").applies == 2 && counts("minor").applies == 2, "both apply in minor");
    const auto mixolydian = counts("mixolydian");
    check(mixolydian.applies == 0 && mixolydian.leftOut == 2, "none applies in mixolydian");
    check(mixolydian.keysLeftOut == std::vector<std::string>{"C mixolydian"}, "the key left out is named once");

    Composition changing = song({part("Lead", TrackRole::Lead, line)});
    changing.keyChanges.push_back({2, {0, "dorian"}});
    const auto use = detailsOf(changing).leadingTone;
    check(use.applies == 1 && use.leftOut == 1, "each finding is judged by the key at its bar");
    check(use.keysLeftOut == std::vector<std::string>{"C dorian"}, "the later key is the one left out");

    for (const char* with : {"major", "ionian", "lydian", "minor", "harmonic_minor", "melodic_minor"}) check(theory::hasLeadingTone(with), std::string(with) + " has a leading tone");
    for (const char* without : {"dorian", "phrygian", "mixolydian", "aeolian", "locrian", "no such scale"})
        check(!theory::hasLeadingTone(without), std::string(without) + " has none");
}

void checkRefusals() {
    check(!theory::voiceStyleFromName("metal"), "an unknown style is not known");
    for (VoiceStyle s : {VoiceStyle::None, VoiceStyle::PowerChords}) check(theory::voiceStyleFromName(theory::voiceStyleName(s)) == s, "a style name reads back");
}

// ---- no change ----

std::string readText(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string digits17(double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.17g", v);
    return buf;
}

std::map<std::string, analysis::MetricValue> voiceMetrics(const Composition& c) {
    std::map<std::string, analysis::MetricValue> out;
    for (const analysis::MetricValue& v : analysis::computeAllMetrics(c))
        if (v.id.rfind("voice.", 0) == 0) out[v.id] = v;
    return out;
}

// MG-4190: findings plus counted places, which together give each rate. A repeated leading tone or a crossing of two parts is counted but
// not reported.
std::size_t findingsOf(const theory::MetricReport& r, const std::string& metric) {
    // MG-5031: a parallel found by part ("by_part") is reported by the theory check only and counts in no rate.
    return static_cast<std::size_t>(std::count_if(r.findings.begin(), r.findings.end(), [&](const theory::MetricFinding& f) { return f.metric == metric && !f.witness["by_part"].asBool(false); }) +
                                    std::count_if(r.counted.begin(), r.counted.end(), [&](const theory::CountedPlace& p) { return p.finding.metric == metric; }));
}

void checkSong(const std::string& name, const Composition& c, const Json& baseline) {
    const auto metrics = voiceMetrics(c);
    const theory::MetricReport report = theory::checkVoiceLeadingMetric(c);
    const std::string reportBefore = theory::reportToJson(report).dump();

    check(baseline.asObject().size() == 6, name + ": the baseline has six metrics");
    for (const auto& [id, want] : baseline.asObject()) {
        const auto it = metrics.find(id);
        if (it == metrics.end()) { check(false, name + ": " + id + " is missing"); continue; }
        const analysis::MetricValue& got = it->second;
        check(want["raw"].asString() == digits17(got.raw) && want["value"].asString() == digits17(got.value) && want["known"].asBool() == !got.unknown,
              name + ": " + id + " equals the baseline");
    }
    for (const auto& [metric, moments] : report.observations) {
        const auto it = metrics.find(metric);
        if (it == metrics.end() || moments == 0) continue;
        check(!it->second.unknown && it->second.raw == static_cast<double>(findingsOf(report, metric)) / static_cast<double>(moments),
              name + ": " + metric + " equals its findings and counted places");
    }

    const theory::VoiceDetails d = detailsOf(c, VoiceStyle::PowerChords);
    std::size_t moments = 0, crossings = 0;
    for (const theory::PartPair& p : d.pairs)
        if (p.ordered) {
            moments += p.moments;
            crossings += p.crossings;
        }
    const auto crossing = report.observations.find("voice.crossing_rate");
    check(moments == (crossing == report.observations.end() ? 0 : crossing->second), name + ": the pair moments add up to the metric");
    check(crossings == findingsOf(report, "voice.crossing_rate"), name + ": the pair crossings add up to the metric");
    const std::size_t leadingTones = static_cast<std::size_t>(std::count_if(report.findings.begin(), report.findings.end(), [](const theory::MetricFinding& f) {
        return f.ruleId == "metric.voice.unresolved_leading_tone";
    }));
    check(d.leadingTone.applies + d.leadingTone.leftOut == leadingTones, name + ": the leading tones add up");

    check(theory::reportToJson(theory::checkVoiceLeadingMetric(c)).dump() == reportBefore, name + ": the metric report is unchanged");
}

void checkNoChange(const fs::path& songs, const fs::path& baselineFile) {
    const auto baseline = Json::parse(readText(baselineFile));
    check(baseline.ok(), "the baseline can be read");
    if (!baseline.ok()) return;
    const JsonObject& wanted = baseline.value()["songs"].asObject();
    check(wanted.size() == 24, "the baseline has 24 songs");
    for (const auto& [name, values] : wanted) {
        const auto parsed = mgl::parseAny(readText(songs / (name + ".mgl")));
        if (!parsed.ok()) { check(false, name + ": the song can be read"); continue; }
        mgl::CompileOptions options;
        options.seed = static_cast<std::uint64_t>(baseline.value()["compile_seed"].asInt());
        const auto compiled = mgl::compile(*parsed.document, options);
        if (!compiled.ok()) { check(false, name + ": the song compiles"); continue; }
        checkSong(name, *compiled.composition, values);
    }
}

// ---- chord names ----

struct ChordCase {
    int root;
    std::vector<int> pitches;
    std::string stored;  // the name the song carries
    std::string major, minor;  // the expected names in C major and in C minor; "" = no name
};

void checkChordNames() {
    const std::vector<ChordCase> cases{
        {0, {0, 4, 7}, "", "I", ""},        {2, {2, 5, 9}, "", "ii", ""},        {4, {4, 7, 11}, "", "iii", ""},
        {5, {5, 9, 0}, "", "IV", ""},       {7, {7, 11, 2}, "", "V", "V"},       {9, {9, 0, 4}, "", "vi", ""},
        {11, {11, 2, 5}, "", "viio", "viio"}, {7, {7, 11, 2, 5}, "", "V7", "V7"}, {2, {2, 5, 9, 0}, "", "ii7", ""},
        {11, {11, 2, 5, 9}, "", "viih7", ""}, {11, {11, 2, 5, 8}, "", "viio7", "viio7"}, {0, {0, 3, 7}, "", "", "i"},
        {2, {2, 5, 8}, "", "", "iio"},      {3, {3, 7, 10}, "", "", "III"},      {5, {5, 8, 0}, "", "", "iv"},
        {8, {8, 0, 3}, "", "", "VI"},       {2, {2, 5, 8, 0}, "", "", "iih7"},
        {0, {4, 7, 0}, "vi", "I", ""},      // an inversion keeps its name; the notes win over a wrong stored name in major
        {0, {0, 5, 7}, "V", "V", "V"},      // no known chord type: the stored name is used
        {0, {0, 5, 7}, "bII13", "", ""},    // and only when it is a known name
    };
    for (const bool minor : {false, true})
        for (const ChordCase& k : cases) {
            if (minor && k.stored == "vi") continue;
            Composition c = song({part("Keys", TrackRole::Piano, {{60}})}, 0, minor ? "minor" : "major");
            ChordEvent chord;
            chord.duration = kHalf;
            chord.root = k.root;
            chord.pitchClasses = k.pitches;
            chord.roman = k.stored;
            c.chords.push_back(chord);
            const auto passage = theory::voicedPassageFromComposition(c);
            const std::string& want = minor ? k.minor : k.major;
            const bool same = passage.ok() && passage->chords.size() == 1 && passage->chords[0].roman == want;
            check(same, "root " + std::to_string(k.root) + (minor ? " in minor" : " in major") + " is named '" + want + "'");
        }
}

}  // namespace

MG_TEST_MAIN_ARGS(voice_details_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "details") {
        checkSplitParts();
        checkIntendedParallels();
        checkPairs();
        checkLeadingTones();
        checkRefusals();
    } else if (mode == "nochange" && argc > 3) {
        checkNoChange(argv[2], argv[3]);
    } else if (mode == "chords") {
        checkChordNames();
    } else {
        std::printf("usage: voice_details_check details | nochange SONGS BASELINE | chords\n");
        return 2;
    }
    std::printf("voice_details_check %s: %d failure(s)\n", mode.c_str(), failures);
    return failures == 0 ? 0 : 1;
}
