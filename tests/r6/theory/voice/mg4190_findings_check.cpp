// MG-4190: crossed parts and repeated leading tones are counted by the version-1 voice formulas but not reported as
// findings (specs/4190-mg-4190-voice-findings-crossed-and-repeated). Synthetic songs built here, no fixture:
//   crossed      (a) C4 to A4 against G4 to D4: 0 parallel-fifths findings, 1 counted place "crossed_parts" (AC-1);
//   parallels    (b) C4 to D4 against G4 to A4, (c) an octave kept through a crossing, (d) the pitches of (a) in one
//                track: reported as today (AC-3);
//   held         (j) a held G4 against D5 to C4, (k) a held C5 against C4 to C6, (l) a held D5 against G4 to A5: the other
//                part jumps over the held note, so 0 findings and 1 counted place "crossed_parts" each (AC-1);
//   repeated     (e) B4 B4 C5, (f) B4 B4 A4, (g) B4 C5 and B4 A4, (h) B4 B4 B4 C5, (i) B4 B5 in C major (AC-2, AC-3);
//   values       on every song (findings + counted places) / observations equals each version-1 raw value, and a
//                reading without counted places has no "counted" key (AC-4).
//   third        (MG-5031) two parts in true fifths or octaves while a third part crosses them: one finding, marked by_part.
// Argument: ac01 | ac02 | ac03 | ac04 | third (each prints "mg4190_findings_check: OK <part>").
// Planted (spec-handover patches on src/analysis/metric_voice_findings.cpp): planted-4190-cross.patch fails ac01,
// planted-4190-repeat.patch fails ac02, planted-4190-drop.patch fails ac04, planted-4190-held.patch fails ac01 at (j), (k), (l).
#include "mg_test_main.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/core/json.h"
#include "midigenesis/theory/checkers.h"

namespace {
using namespace mg;

constexpr Tick kHalf = 960;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("mg4190_findings_check: FAIL %s\n", what.c_str());
    ++failures;
}

// One track whose onsets are the given pitch groups, a half note each.
Track part(const std::string& name, const std::vector<std::vector<int>>& onsets) {
    Track t;
    t.name = name;
    t.role = TrackRole::Other;
    Tick at = 0;
    for (const auto& group : onsets) {
        for (int pitch : group) {
            Note n;
            n.start = at;
            n.duration = kHalf;
            n.pitch = pitch;
            n.velocity = 90;
            t.notes.push_back(n);
        }
        at += kHalf;
    }
    return t;
}

Composition song(const std::vector<Track>& tracks) {
    Composition c;
    c.key = {0, "major"};
    c.keyDeclared = true;
    c.tracks = tracks;
    return c;
}

std::size_t countRule(const std::vector<theory::MetricFinding>& fs, const std::string& rule) {
    std::size_t n = 0;
    for (const auto& f : fs) n += f.ruleId == rule ? 1 : 0;
    return n;
}

std::vector<std::string> marks(const theory::MetricReport& r, const std::string& rule) {
    std::vector<std::string> out;
    for (const auto& cp : r.counted)
        if (cp.finding.ruleId == rule) out.push_back(cp.mark);
    return out;
}

const char* kFifths = "metric.voice.parallel_fifths";
const char* kOctaves = "metric.voice.parallel_octaves_unisons";
const char* kLeading = "metric.voice.unresolved_leading_tone";

Composition crossed() { return song({part("Rising", {{60}, {69}}), part("Falling", {{67}, {62}})}); }
// One part holds its pitch and the other jumps over it: by rank both voices move, a fifth (an octave) apart. The held note
// is struck again in the first two songs and is one long note in the third.
Composition heldBelowThenAbove() { return song({part("Held", {{67}, {67}}), part("Jumping", {{74}, {60}})}); }
Composition heldOctave() { return song({part("Held", {{72}, {72}}), part("Jumping", {{60}, {84}})}); }
Composition heldAboveThenBelow() {
    Track held = part("Held", {{74}});
    held.notes.front().duration = 2 * kHalf;
    return song({held, part("Jumping", {{67}, {81}})});
}
Composition trueFifths() { return song({part("Low", {{60}, {62}}), part("High", {{67}, {69}})}); }
Composition octaveThroughCrossing() { return song({part("Leaping", {{60}, {85}}), part("Stepping", {{72}, {73}})}); }
Composition oneTrack() { return song({part("Both", {{60, 67}, {69, 62}})}); }
// MG-5031: true fifths (octaves) in two parts while a third part crosses them; the ranks pair other notes.
Composition fifthsCrossedByThird() { return song({part("Low", {{60}, {62}}), part("High", {{67}, {69}}), part("Third", {{64}, {72}})}); }
Composition octavesCrossedByThird() { return song({part("Low", {{48}, {50}}), part("High", {{60}, {62}}), part("Third", {{55}, {64}})}); }
Composition fifthsFallingUnderThird() { return song({part("High", {{69}, {67}}), part("Third", {{72}, {64}}), part("Low", {{62}, {60}})}); }
Composition fifthsThirdStays() { return song({part("Low", {{60}, {62}}), part("High", {{67}, {69}}), part("Third", {{64}, {65}})}); }
Composition fifthsDoubled() { return song({part("Low", {{60}, {62}}), part("High", {{67}, {69}}), part("Double", {{67}, {69}}), part("Third", {{64}, {72}})}); }
Composition contraryCrossedByThird() { return song({part("Low", {{60}, {58}}), part("High", {{67}, {77}}), part("Third", {{64}, {80}})}); }
Composition fifthsUnderChords() { return song({part("Low", {{60}, {62}}), part("Chords", {{67, 76}, {69, 77}}), part("Third", {{64}, {81}})}); }
Composition fifthsThirdStops() { return song({part("Low", {{60}, {62}}), part("High", {{67}, {69}}), part("Third", {{64}, {}})}); }
Composition line(const std::vector<int>& pitches) {
    std::vector<std::vector<int>> on;
    for (int p : pitches) on.push_back({p});
    return song({part("Line", on)});
}

int ac01() {
    const Composition c = crossed();
    const auto r = theory::checkVoiceLeadingMetric(c);
    check(countRule(r.findings, kFifths) == 0, "(a) crossed parts are reported as parallel fifths");
    check(marks(r, kFifths) == std::vector<std::string>{"crossed_parts"}, "(a) the crossing is not one counted place marked crossed_parts");
    if (!r.counted.empty()) {
        const auto& f = r.counted.front().finding;
        check(f.tracks == std::vector<int>({0, 1}), "(a) the counted place does not name both parts");
        check(f.witness["crossed"].isBool() && f.witness["crossed"].asBool(), "(a) the witness does not say crossed");
    }
    const Json j = theory::reportToJson(r);
    check(j["counted"].isArray() && j["counted"].asArray().size() == 1 &&
              j["counted"].asArray()[0]["mark"].asString() == "crossed_parts" &&
              j["counted"].asArray()[0]["schema"].asString() == "mg.theory.metric_counted/1",
          "(a) the report JSON does not carry the counted place");
    const auto held = [](const Composition& s, const char* rule, const std::string& name) {
        const auto h = theory::checkVoiceLeadingMetric(s);
        check(countRule(h.findings, kFifths) == 0 && countRule(h.findings, kOctaves) == 0,
              name + " a held note against a jump over it is reported as a parallel");
        check(marks(h, rule) == std::vector<std::string>{"crossed_parts"}, name + " the place is not one counted place marked crossed_parts");
        check(!h.counted.empty() && h.counted.front().finding.tracks == std::vector<int>({0, 1}), name + " the counted place does not name both parts");
    };
    held(heldBelowThenAbove(), kFifths, "(j)");
    held(heldOctave(), kOctaves, "(k)");
    held(heldAboveThenBelow(), kFifths, "(l)");
    return failures;
}

int ac03() {
    const auto b = theory::checkVoiceLeadingMetric(trueFifths());
    check(countRule(b.findings, kFifths) == 1 && b.counted.empty(), "(b) true parallel fifths are not reported as today");
    const auto c = theory::checkVoiceLeadingMetric(octaveThroughCrossing());
    check(countRule(c.findings, kOctaves) == 1 && c.counted.empty(), "(c) an octave kept through a crossing is not reported");
    const auto d = theory::checkVoiceLeadingMetric(oneTrack());
    check(countRule(d.findings, kFifths) == 1 && d.counted.empty(), "(d) one track holding both pitches is not reported as today");
    const auto g1 = theory::checkVoiceLeadingMetric(line({71, 72}));
    check(g1.findings.empty() && g1.counted.empty(), "(g) B4 C5 gives a finding");
    const auto g2 = theory::checkVoiceLeadingMetric(line({71, 69}));
    check(countRule(g2.findings, kLeading) == 1 && g2.counted.empty(), "(g) B4 A4 is not reported as today");
    const auto i = theory::checkVoiceLeadingMetric(line({71, 83}));
    check(countRule(i.findings, kLeading) == 1 && i.counted.empty(), "(i) B4 B5 (another octave) is not judged as today");
    return failures;
}

int ac02() {
    const auto e = theory::checkVoiceLeadingMetric(line({71, 71, 72}));
    check(countRule(e.findings, kLeading) == 0, "(e) B4 B4 C5 is reported as unresolved");
    check(marks(e, kLeading) == std::vector<std::string>{"repeated_then_resolved"}, "(e) the first B4 is not counted as repeated_then_resolved");
    const auto f = theory::checkVoiceLeadingMetric(line({71, 71, 69}));
    check(countRule(f.findings, kLeading) == 1, "(f) B4 B4 A4 does not give one finding");
    check(!f.findings.empty() && f.findings.front().tick == kHalf, "(f) the finding is not at the second B4");
    check(marks(f, kLeading) == std::vector<std::string>{"repeated"}, "(f) the first B4 is not counted as repeated");
    const auto h = theory::checkVoiceLeadingMetric(line({71, 71, 71, 72}));
    check(h.findings.empty() && marks(h, kLeading) == std::vector<std::string>({"repeated_then_resolved", "repeated_then_resolved"}),
          "(h) B4 B4 B4 C5 does not give two counted places and no finding");
    return failures;
}

// MG-5031 (specs/5031-mg-5031-parallels-behind-a-crossing-part): a true parallel is found when a third part crosses it.
int third() {
    const auto one = [](const Composition& s, const char* rule, const std::vector<int>& tracks, const std::string& name) {
        const auto r = theory::checkVoiceLeadingMetric(s);
        check(countRule(r.findings, kFifths) + countRule(r.findings, kOctaves) == 1 && countRule(r.findings, rule) == 1, name + ": not exactly one parallel");
        for (const auto& f : r.findings)
            if (f.ruleId == rule) {
                check(f.tracks == tracks, name + ": the finding does not name the two parts");
                check(f.tick == kHalf, name + ": the finding is not at the second onset");
                check(f.witness["by_part"].asBool(false), name + ": the finding does not say by_part");
            }
    };
    one(fifthsCrossedByThird(), kFifths, {0, 1}, "60-62 and 67-69 with 64-72");
    one(octavesCrossedByThird(), kOctaves, {0, 1}, "48-50 and 60-62 with 55-64");
    one(fifthsFallingUnderThird(), kFifths, {0, 2}, "69-67 and 62-60 with 72-64");
    const auto stays = theory::checkVoiceLeadingMetric(fifthsThirdStays());
    check(countRule(stays.findings, kFifths) == 1, "a third part that stays between them: not exactly one fifth");
    for (const auto& f : stays.findings) check(!f.witness["by_part"].asBool(false), "a parallel that the ranks show is marked by_part");
    const auto none = [](const Composition& s, const std::string& name) {
        const auto r = theory::checkVoiceLeadingMetric(s);
        for (const auto& f : r.findings) check(!f.witness["by_part"].asBool(false), name + ": a parallel by part is reported");
    };
    none(fifthsDoubled(), "a doubled part (the parts can't be told apart)");
    none(contraryCrossedByThird(), "contrary motion");
    none(fifthsUnderChords(), "a part that plays chords");
    none(fifthsThirdStops(), "a changing number of sounding notes");
    return failures;
}

// (findings without by_part + counted) / observations == raw for each rate metric; observations as the formula counts them.
int ac04() {
    const std::map<std::string, std::vector<std::string>> rateRules = {
        {"voice.parallel_perfect_rate", {kFifths, kOctaves}},
        {"voice.unresolved_tendency", {kLeading, "metric.voice.unresolved_seventh"}}};
    const std::vector<Composition> songs = {crossed(), trueFifths(), octaveThroughCrossing(), oneTrack(), line({71, 71, 72}),
                                            line({71, 71, 69}), line({71, 72}), line({71, 69}), line({71, 71, 71, 72}), line({71, 83}),
                                            heldBelowThenAbove(), heldOctave(), heldAboveThenBelow(), fifthsCrossedByThird(),
                                            octavesCrossedByThird(), fifthsFallingUnderThird(), fifthsThirdStays()};
    int n = 0;
    for (const auto& c : songs) {
        ++n;
        const auto r = theory::checkVoiceLeadingMetric(c);
        std::map<std::string, analysis::MetricValue> vals;
        for (auto& v : analysis::computeAllMetrics(c))
            if (v.id.rfind("voice.", 0) == 0) vals[v.id] = v;
        for (const auto& [metric, rules] : rateRules) {
            std::size_t found = 0;
            for (const auto& rule : rules) found += countRule(r.findings, rule) + marks(r, rule).size();
            for (const auto& f : r.findings) found -= f.metric == metric && f.witness["by_part"].asBool(false) ? 1 : 0;  // MG-5031
            const auto obs = r.observations.count(metric) ? r.observations.at(metric) : 0;
            const auto& v = vals[metric];
            if (obs == 0) check(v.unknown && found == 0, "song " + std::to_string(n) + ": " + metric + " has no observations but a value or a place");
            else check(!v.unknown && double(found) / double(obs) == v.raw,
                       "song " + std::to_string(n) + ": " + metric + " (findings + counted) / observations is not the raw value");
        }
    }
    // the crossed song's places are all kept: dropping them would leave its parallel rate unexplained
    const auto a = theory::checkVoiceLeadingMetric(crossed());
    check(a.counted.size() == 1, "the crossed song's counted place is lost");
    // a reading without counted places has no "counted" key
    check(!theory::reportToJson(theory::checkVoiceLeadingMetric(trueFifths())).asObject().count("counted"),
          "a reading without counted places writes a counted key");
    return failures;
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4190_findings_check, int argc, char** argv) {
    const std::string partName = argc > 1 ? argv[1] : "";
    int r = 1;
    if (partName == "ac01") r = ac01();
    else if (partName == "ac02") r = ac02();
    else if (partName == "ac03") r = ac03();
    else if (partName == "ac04") r = ac04();
    else if (partName == "third") r = third();
    else std::printf("mg4190_findings_check: usage ac01|ac02|ac03|ac04|third\n");
    if (r == 0) std::printf("mg4190_findings_check: OK %s\n", partName.c_str());
    return r;
}
