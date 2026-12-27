// MG-4291: the critique check compares a sentence with the right finding.
//   core    core.critique_right_finding: planted facts and a made-up song. A true sentence for every finding is supported, the
//           same sentence moved to bars without that finding is not; two findings of one measure in one section, one finding
//           over two sections, two tracks over the same bars, section names without bars; the source names the finding's bars;
//           the marks on a scripted model's comment, the claims of a proposed change and the consistency check; a track without
//           bars or a section is not checkable; the answers with labels name the checker's version; a range of bars in
//           every spelling (long dash, minus sign, spaces, "to", "through", "and").
//   mcp     mcp.critique_right_finding: evaluate.critique_support accepts the bars and the track of a fact and labels alike.
//   studio  core.studio_critique_right_finding: `studio critique check --project` through the command, and its printed facts
//           given back with --facts; a critique stored before the checker had a version is shown as it was stored.
// Exit code 0 means every check passed. Qt-free, offline; the scripted model is a stand-in, never a real model.
// Usage: critique_right_finding_check core | mcp | studio <scratch dir>
#include "mg_test_main.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/mcp/server.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/orchestration/critique_check_consistency.h"
#include "midigenesis/orchestration/critique_check_guard.h"
#include "midigenesis/orchestration/critique_evidence.h"
#include "midigenesis/orchestration/independent_critic.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"
#include "midigenesis/workspace/utc_time.h"
#include "studio_core.h"

using namespace mg;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    ++failures;
    std::printf("FAIL %s\n", what.c_str());
}

// ---------------- the song ----------------
// Eight bars in the sections VERSE (1-4) and CHORUS (5-8). LEAD moves by step but leaps in bar 5 and half leaps in bar 7;
// BASS repeats one figure.
Composition song(bool withSections = true) {
    Composition c;
    c.title = "Right finding";
    const auto part = [&c](const char* name, TrackRole role, const std::vector<std::vector<int>>& bars) {
        Track t;
        t.id = c.allocateId();
        t.name = name;
        t.role = role;
        for (std::size_t bar = 0; bar < bars.size(); ++bar) {
            const Tick length = 1920 / static_cast<Tick>(bars[bar].size());
            for (std::size_t i = 0; i < bars[bar].size(); ++i) {
                Note n;
                n.id = c.allocateId();
                n.start = static_cast<Tick>(bar) * 1920 + static_cast<Tick>(i) * length;
                n.duration = length;
                n.pitch = bars[bar][i];
                n.velocity = 80;
                t.notes.push_back(n);
            }
        }
        c.tracks.push_back(t);
    };
    std::vector<std::vector<int>> lead(8, {60, 62, 64, 65, 67, 65, 64, 62});
    lead[4] = {60, 69, 59, 71, 60, 72, 57, 70};
    lead[6] = {60, 62, 64, 72, 60, 62, 71, 60};
    part("LEAD", TrackRole::Lead, lead);
    part("BASS", TrackRole::Bass, std::vector<std::vector<int>>(8, {40, 43, 45, 43}));
    if (withSections) {
        Section verse, chorus;
        verse.label = "Verse";
        verse.type = "verse";
        verse.bars = 4;
        chorus.label = "Chorus";
        chorus.type = "chorus";
        chorus.startBar = 4;
        chorus.bars = 4;
        c.sections = {verse, chorus};
    }
    return c;
}

orch::CriticReport critiqueOf(const Composition& score) {
    orch::CriticInput in;
    in.score = score;
    return orch::critique(in);
}

// ---------------- sentences ----------------
std::string number(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3f", v);
    return b;
}
std::string place(int first, int last, const std::string& join = "-") {
    return first == last ? "bar " + std::to_string(first) : "bars " + std::to_string(first) + join + std::to_string(last);
}
// The other spellings of a range of bars. The dashes are UTF-8: the long dash, the longest dash, the minus sign and two hyphens.
const std::string kLongDash = "\xE2\x80\x93";
const std::vector<std::string> kRangeJoins = {" - ", " -", kLongDash, " " + kLongDash + " ", "\xE2\x80\x94", "\xE2\x88\x92", " \xE2\x88\x92 ",
                                              "\xE2\x80\x90", "\xE2\x80\x91", " to ", " through ", " Through "};
int lastBar(const orch::CriticFinding& f) { return f.bar + std::max(1, f.bars) - 1; }
std::string sentence(const std::string& metric, double value, const std::string& where) { return metric + " is " + number(value) + " in " + where + "."; }
std::string sentence(const orch::CriticFinding& f, const std::string& join = "-") { return sentence(f.metric, f.value, place(f.bar, lastBar(f), join)); }

// The same sentence at the next bars that hold no finding of this measure.
std::string movedSentence(const orch::CriticFinding& f, const std::vector<orch::CriticFinding>& all) {
    int by = 1;
    while (std::any_of(all.begin(), all.end(), [&](const orch::CriticFinding& o) {
        return o.metric == f.metric && o.bar == f.bar + by && lastBar(o) == lastBar(f) + by;
    }))
        ++by;
    return sentence(f.metric, f.value, place(f.bar + by, lastBar(f) + by));
}

// True for bar 2 of LEAD, which moves by step throughout; the critic finds nothing there, and no finding has this value.
const std::string kRightButNotFound = "melody.stepwise_ratio is 1.000 in bar 2.";
bool isNotFound(const std::vector<orch::CriticFinding>& all) {
    return std::none_of(all.begin(), all.end(), [](const orch::CriticFinding& f) {
        return f.metric == "melody.stepwise_ratio" && ((f.bar == 2 && f.bars == 1) || std::abs(f.value - 1.0) < 0.001);
    });
}

// The label of one sentence as "label" or "label:reason", and the fact it was compared with.
struct Verdict {
    std::string label, fact;
};
Verdict verdict(const std::string& text, const orch::CritiqueFactSet& facts) {
    const auto c = orch::checkCritique(text, facts);
    check(c.matches.size() == 1, "one statement in: " + text);
    if (c.matches.empty()) return {};
    const auto& m = c.matches.front();
    return {m.reason.empty() ? m.label : m.label + ":" + m.reason, m.factId};
}
void expect(const std::string& text, const orch::CritiqueFactSet& facts, const std::string& label, const std::string& fact = {}) {
    const auto v = verdict(text, facts);
    check(v.label == label && (fact.empty() || v.fact == fact), text + " -> " + v.label + " (" + v.fact + "), wanted " + label + " " + fact);
}

// Two findings the song must have, so that the cases below are not empty.
struct Pair {
    const orch::CriticFinding* a = nullptr;
    const orch::CriticFinding* b = nullptr;
};
template <class Fits>
Pair findPair(const std::vector<orch::CriticFinding>& all, Fits fits) {
    for (const auto& a : all)
        for (const auto& b : all)
            if (&a != &b && a.metric == b.metric && std::abs(a.value - b.value) > 0.01 && fits(a, b)) return {&a, &b};
    return {};
}

// ---------------- a song's own findings ----------------
void songCases() {
    const Composition score = song();
    const auto report = critiqueOf(score);
    const auto facts = orch::critiqueFactsFromScore(score, report);
    const auto& all = report.findings;

    const Pair sameSection = findPair(all, [](const auto& a, const auto& b) { return a.bar >= 5 && b.bar >= 5 && a.bar < b.bar; });
    const Pair twoTracks = findPair(all, [](const auto& a, const auto& b) {
        return a.bar == b.bar && a.bars == b.bars && a.track == "LEAD" && b.track == "BASS";
    });
    check(sameSection.a != nullptr, "the song has two findings of one measure in the chorus");
    check(twoTracks.a != nullptr && twoTracks.a->bar <= 4 && lastBar(*twoTracks.a) >= 5, "the song has two tracks with one measure over both sections");
    if (!sameSection.a || !twoTracks.a) return;

    // Every finding, in three wordings: supported by the finding itself. Moved: never supported.
    for (std::size_t i = 0; i < all.size(); ++i) {
        const auto& f = all[i];
        const std::string id = "F" + std::to_string(i + 1);
        const std::string where = place(f.bar, lastBar(f));
        expect(sentence(f), facts, "supported", id);
        expect("In " + where + (f.track.empty() ? "" : " on track " + f.track) + ", " + f.metric + " is " + number(f.value) + ".", facts, "supported", id);
        expect(f.text, facts, "supported", id);
        expect(movedSentence(f, all), facts, "contradicted:locator");
        if (f.bars < 2) continue;
        for (const std::string& join : kRangeJoins) {
            expect(sentence(f, join), facts, "supported", id);
            expect("In " + place(f.bar, lastBar(f), join) + ", " + f.metric + " is " + number(f.value) + ".", facts, "supported", id);
        }
    }

    // The value of one bar said for the other: a finding is there, with another value.
    expect(sentence(sameSection.a->metric, sameSection.a->value, place(sameSection.b->bar, lastBar(*sameSection.b))), facts, "contradicted:number");
    // The value of a whole track said for one bar of it, where the measure has no finding.
    expect(sentence(twoTracks.a->metric, twoTracks.a->value, "bar 2"), facts, "contradicted:locator");
    // A right value for a bar without a finding: the check cannot know it, so it is not called wrong. A value moved there is.
    check(isNotFound(all), "bar 2 has no finding of the stepwise ratio, and no finding has its value");
    expect(kRightButNotFound, facts, "unsupported:no_finding_at_place");
    const auto stepwise = std::find_if(all.begin(), all.end(), [](const auto& f) { return f.metric == "melody.stepwise_ratio"; });
    check(stepwise != all.end(), "the song has a finding of the stepwise ratio");
    if (stepwise != all.end()) expect(sentence(stepwise->metric, stepwise->value, "bar 2"), facts, "contradicted:locator");
    // The value of one track said for the other.
    const std::string bars = place(twoTracks.a->bar, lastBar(*twoTracks.a));
    expect(sentence(twoTracks.b->metric, twoTracks.b->value, bars + " on track LEAD"), facts, "contradicted:number");
    // A word after "track" that is no track name rejects nothing.
    expect("The BASS track is at " + number(twoTracks.b->value) + " for " + twoTracks.b->metric + " in " + bars + ".", facts, "supported");
    // The chorus by its name.
    expect(sentence(sameSection.a->metric, sameSection.a->value, "CHORUS"), facts, "supported");
    expect(sentence(sameSection.b->metric, sameSection.b->value, "CHORUS"), facts, "supported");

    // A song without sections: its findings still have bars.
    const Composition plain = song(false);
    const auto plainReport = critiqueOf(plain);
    const auto plainFacts = orch::critiqueFactsFromScore(plain, plainReport);
    check(!plainReport.findings.empty() && plainFacts.sections.empty(), "the song without sections has findings");
    for (const auto& f : plainReport.findings) {
        expect(sentence(f), plainFacts, "supported");
        expect(movedSentence(f, plainReport.findings), plainFacts, "contradicted:locator");
    }

    // The consistency check writes its own sentences about the findings.
    for (const std::string& row : orch::mockStatementMap(score, 1))
        check(row.size() > 10 && row.compare(row.size() - 10, 10, "|supported") == 0, "consistency check: " + row);
}

// ---------------- planted facts ----------------
const char* kPlanted = R"J({
 "facts": [
  {"id": "F1", "kind": "located", "metric": "song.hook_recurrence", "value": 0.30, "section": "VERSE", "first_bar": 2, "last_bar": 2},
  {"id": "F2", "kind": "located", "metric": "song.hook_recurrence", "value": 0.50, "section": "VERSE", "first_bar": 3, "last_bar": 4},
  {"id": "F3", "kind": "located", "metric": "song.section_contrast", "value": 0.40, "section": "VERSE", "first_bar": 7, "last_bar": 10},
  {"id": "F4", "kind": "located", "metric": "form.self_similarity_mean", "value": 0.60, "section": "CHORUS", "first_bar": 18},
  {"id": "F5", "kind": "located", "metric": "rhythm.syncopation", "value": 0.20, "section": "VERSE"}
 ],
 "sections": [
  {"id": "S1", "name": "VERSE", "start_bar": 1, "end_bar": 8},
  {"id": "S2", "name": "CHORUS", "start_bar": 9, "end_bar": 12},
  {"id": "S3", "name": "CHORUS", "start_bar": 17, "end_bar": 20}
 ]})J";

void plantedCases() {
    const auto facts = orch::critiqueFactSetFromJson(Json::parse(kPlanted).value());
    // Two findings of one measure in one section.
    expect("song.hook_recurrence is 0.30 in bar 2.", facts, "supported", "F1");
    expect("song.hook_recurrence is 0.50 in bars 3-4.", facts, "supported", "F2");
    expect("song.hook_recurrence is 0.30 in bars 3-4.", facts, "contradicted:number", "F2");
    expect("song.hook_recurrence is 0.30 in bar 5.", facts, "contradicted:locator");
    expect("song.hook_recurrence is 0.50 in bar 3.", facts, "contradicted:locator");  // half of the finding's bars
    // A place without a finding: a value found elsewhere is at the wrong place, any other value cannot be compared.
    expect("song.hook_recurrence is 0.90 in bar 5.", facts, "unsupported:no_finding_at_place");
    expect("song.hook_recurrence is 0.90 in CHORUS.", facts, "unsupported:no_finding_at_place");
    expect("song.hook_recurrence peaks in bar 5.", facts, "contradicted:locator");
    // By the section's name: any finding in it; a value of none of them; the wrong section.
    expect("song.hook_recurrence is 0.30 in VERSE.", facts, "supported", "F1");
    expect("song.hook_recurrence is 0.50 in VERSE.", facts, "supported", "F2");
    expect("song.hook_recurrence is 0.90 in VERSE.", facts, "contradicted:number");
    expect("song.hook_recurrence is 0.30 in CHORUS.", facts, "contradicted:locator");
    // Section and bars must both fit.
    expect("song.hook_recurrence is 0.30 in VERSE at bar 2.", facts, "supported", "F1");
    expect("song.hook_recurrence is 0.30 in VERSE at bar 5.", facts, "contradicted:locator");
    expect("song.hook_recurrence is 0.30 in CHORUS at bar 2.", facts, "contradicted:locator");
    // One finding across two sections: found by its bars, not by one of the two names.
    expect("song.section_contrast is 0.40 in bars 7-10.", facts, "supported", "F3");
    expect("song.section_contrast is 0.40 in bars 7-8.", facts, "contradicted:locator");
    expect("song.section_contrast is 0.40 in VERSE.", facts, "contradicted:locator");
    // The second of two sections with one name; a fact without a last bar covers one bar.
    expect("form.self_similarity_mean is 0.60 in CHORUS.", facts, "supported", "F4");
    expect("form.self_similarity_mean is 0.60 in bar 18.", facts, "supported", "F4");
    expect("form.self_similarity_mean is 0.60 in bar 19.", facts, "contradicted:locator");
    // A fact without bars is judged by its section, as before.
    expect("rhythm.syncopation is 0.20 in bar 6.", facts, "supported", "F5");
    expect("rhythm.syncopation is 0.20 in bar 9.", facts, "contradicted:locator");
    expect("rhythm.syncopation is 0.70 in bar 9.", facts, "unsupported:no_finding_at_place");
    // "The chorus" is no section of a song with CHORUS_1 and CHORUS_2: a known limit, so not called wrong.
    auto numbered = facts;
    numbered.sections[1].name = "CHORUS_1";
    numbered.sections[2].name = "CHORUS_2";
    numbered.facts[3].section = "CHORUS_2";
    expect("form.self_similarity_mean is 0.60 in the chorus.", numbered, "unsupported:no_finding_at_place");
    expect("form.self_similarity_mean is 0.60 in CHORUS_2.", numbered, "supported", "F4");
    expect("form.self_similarity_mean is 0.60 in CHORUS_1.", numbered, "contradicted:locator", "F4");

    // The error rates use the same check.
    const auto rates = orch::critiqueErrorRates({{"true", "s", "song.hook_recurrence is 0.50 in bars 3-4.", "supported"},
                                                 {"moved", "s", "song.hook_recurrence is 0.50 in bar 5.", "contradicted"}},
                                                {{"s", facts}});
    check(rates.ok() && rates.value().falseReject.count == 0 && rates.value().falseReject.total == 1 && rates.value().falseAccept.count == 0 &&
              rates.value().falseAccept.total == 1,
          "error rates: no true sentence rejected, no moved one accepted");
    if (rates.ok()) check(orch::critiqueErrorRatesJson(rates.value())["checker_version"].asInt() == 2, "the error rates name checker version 2");
}

// ---------------- the spellings of a range of bars ----------------
void rangeSpellingCases() {
    const auto facts = orch::critiqueFactSetFromJson(Json::parse(kPlanted).value());
    std::vector<std::string> joins = kRangeJoins;
    joins.push_back(" and ");  // two bars that follow each other
    for (const std::string& join : joins) {
        const std::string right = place(3, 4, join);
        expect("song.hook_recurrence is 0.50 in " + right + ".", facts, "supported", "F2");
        expect("In " + right + ", song.hook_recurrence is 0.50.", facts, "supported", "F2");  // the 4 is not the value
        expect("In " + right + ", song.hook_recurrence is 0.90.", facts, "contradicted:number", "F2");
        // Wrong bars are still marked.
        expect("song.hook_recurrence is 0.50 in " + place(4, 5, join) + ".", facts, "contradicted:locator");
        expect("song.hook_recurrence is 0.30 in " + place(2, 3, join) + ".", facts, "contradicted:locator");  // F1 is bar 2 alone
        expect("song.hook_recurrence is 0.70 in " + place(4, 5, join) + ".", facts, "unsupported:no_finding_at_place");
    }
    for (const std::string& join : kRangeJoins) {
        expect("song.section_contrast is 0.40 in " + place(7, 10, join) + ".", facts, "supported", "F3");
        expect("song.section_contrast is 0.40 in " + place(7, 9, join) + ".", facts, "contradicted:locator");
    }
    // A number after a dash that is no bar: bar 2 stays, and the value is read.
    for (const char* text : {"In bar 2 - 0.30 is measured for song.hook_recurrence.", "In bar 2 \xE2\x80\x93 0.30 is measured for song.hook_recurrence.",
                             "In bar 2 to 0.30 rises song.hook_recurrence.", "song.hook_recurrence is 0.30 in bar 2 \xE2\x80\x94 5 notes repeat."})
        expect(text, facts, "supported", "F1");
    // "And" between two bars joins them; between two sentences it still separates.
    const auto two = orch::checkCritique("song.hook_recurrence is 0.50 in bars 3 and 4 and song.section_contrast is 0.40 in bars 7 to 10.", facts);
    check(two.matches.size() == 2 && two.matches[0].label == "supported" && two.matches[0].factId == "F2" && two.matches[1].label == "supported" &&
              two.matches[1].factId == "F3",
          "two sentences joined by \"and\" stay two");
    // Two single bars are no range: read as before, the first bar only (a known limit).
    const auto single = orch::checkCritique("song.hook_recurrence is 0.30 in bars 2 and 7.", facts);
    check(single.matches.size() == 2 && single.matches[0].label == "supported" && single.matches[0].factId == "F1" && single.matches[1].reason == "unknown_metric",
          "bars 2 and 7 are not bars 2 to 7");
}

// ---------------- a track without bars or a section ----------------
// "On track BASS" alone does not say whether the song or one finding of that track is meant, so nothing is compared.
void trackWithoutPlaceCases() {
    auto facts = orch::critiqueFactSetFromJson(Json::parse(kPlanted).value());
    facts.facts.push_back({"M1", "metric", "melody.range_usage", "", "", 0.62, 0.0, "", 0, 0});
    facts.facts.push_back({"D1", "direction", "melody.range_usage", "", "above", 0.62, 0.50, "", 0, 0});
    facts.facts.push_back({"L1", "located", "melody.range_usage", "VERSE", "", 0.40, 0.0, "BASS", 1, 8});
    for (const char* text : {"melody.range_usage is 0.62 on track BASS.",       // the value of the whole song
                             "melody.range_usage is 0.40 on track BASS.",       // the value of the track's finding
                             "melody.range_usage is 0.90 on track BASS.",       // no value of either
                             "melody.range_usage is 0.62 on track LEAD.",       // no finding carries the name
                             "The BASS track's melody.range_usage is 0.62.",    // the name before the word
                             "melody.range_usage of this track is 0.62.",       // the song or a part of it
                             "melody.range_usage is above the median on track BASS.", "melody.range_usage is below the median on track BASS."})
        expect(text, facts, "not_checkable:track_without_place");
    // With a place the track's finding is compared, and without a track the whole song is.
    expect("melody.range_usage is 0.40 in bars 1-8 on track BASS.", facts, "supported", "L1");
    expect("melody.range_usage is 0.40 in VERSE on track BASS.", facts, "supported", "L1");
    expect("song.hook_recurrence is 0.30 in bar 2 on track BASS.", facts, "supported", "F1");  // a finding without a track fits every track
    expect("melody.range_usage is 0.62.", facts, "supported", "M1");
    expect("melody.range_usage is 0.90 across tracks.", facts, "contradicted:number", "M1");
    expect("melody.range_usage is below the median.", facts, "contradicted:direction", "D1");
    // Nothing is marked, and the source says why.
    const std::string text = "melody.range_usage is 0.90 on track BASS.";
    const auto checked = orch::checkCritique(text, facts);
    check(checked.outcome == "all_supported" && orch::markCritique(text, checked) == text, "a track without a place carries no mark");
    const auto sources = orch::critiqueSources(checked, facts);
    check(sources.size() == 1 && sources.front().factId.empty() && !sources.front().measured &&
              sources.front().text == "The statement names a track but no bars or section, so it is not clear which value it means.",
          "the source of a track without a place: " + (sources.empty() ? std::string("none") : sources.front().text));
}

void sourceCases() {
    const auto facts = orch::critiqueFactSetFromJson(Json::parse(kPlanted).value());
    const auto source = [](const std::string& text, const orch::CritiqueFactSet& set) {
        const auto s = orch::critiqueSources(orch::checkCritique(text, set), set);
        return s.empty() ? orch::CritiqueSource{} : s.front();
    };
    const auto one = source("song.hook_recurrence is 0.30 in bar 2.", facts);
    check(one.firstBar == 2 && one.lastBar == 2 && one.text == "Fact F1: song.hook_recurrence measured 0.3, bar 2 (VERSE).", "source of one bar: " + one.text);
    const auto several = source("song.hook_recurrence is 0.50 in bars 3-4.", facts);
    check(several.firstBar == 3 && several.lastBar == 4 && several.text == "Fact F2: song.hook_recurrence measured 0.5, bars 3-4 (VERSE).",
          "source of several bars: " + several.text);
    const auto across = source("song.section_contrast is 0.40 in bars 7-10.", facts);
    check(across.firstBar == 7 && across.lastBar == 10 && across.text == "Fact F3: song.section_contrast measured 0.4, bars 7-10 (from VERSE).",
          "source across two sections: " + across.text);
    const auto differs = source("song.hook_recurrence is 0.50 in bar 2.", facts);
    check(differs.factId == "F1", "a fact at the place is the source, also when its value differs");
    const auto wrongBar = source("song.hook_recurrence is 0.50 in bar 7.", facts);
    check(wrongBar.factId == "F2" && wrongBar.firstBar == 3, "the source of a wrong bar is the finding with that value: " + wrongBar.text);
    const auto unknown = source("song.hook_recurrence is 0.90 in bar 5.", facts);
    check(unknown.factId.empty() && !unknown.measured && unknown.text == "The critic has no finding at this place, so the value could not be compared.",
          "no source for a place without a finding: " + unknown.text);
    auto noSections = facts;
    noSections.sections.clear();
    noSections.facts.front().section.clear();
    const auto bare = source("song.hook_recurrence is 0.30 in bar 2.", noSections);
    check(bare.text == "Fact F1: song.hook_recurrence measured 0.3, bar 2.", "source without a section: " + bare.text);
}

// ---------------- the marks on a model's comment ----------------
// True sentences for as many findings as a comment of at most 600 characters can hold.
std::string trueComment(const std::vector<orch::CriticFinding>& all, const std::string& join = "-") {
    std::string text;
    for (const auto& f : all)
        if (text.size() + sentence(f, join).size() < 500) text += (text.empty() ? "" : " ") + sentence(f, join);
    return text;
}

void commentCases() {
    const Composition score = song();
    const auto all = critiqueOf(score).findings;
    check(all.size() >= 4, "the song has findings to comment on");
    if (all.empty()) return;
    const std::string good = trueComment(all);
    const std::string moved = movedSentence(all.back(), all);
    const auto reportWith = [&score](const std::string& comment) {
        Json reply = Json::object();
        reply["commentary"] = comment;
        auto caps = ai::claudeCapabilities();
        caps.kind = ai::ProviderKind::Mock;
        caps.remote = false;
        ai::StructuredResponse answer;
        answer.ok = true;
        answer.text = reply.dump();
        answer.stopReason = ai::StopReason::EndTurn;
        ai::ScriptedModelProvider model("scripted-critic", caps, {answer});
        orch::RoleContext ctx;
        ctx.provider = &model;
        orch::CriticInput in;
        in.score = score;
        return orch::critique(in, {}, ctx);
    };
    const auto faithful = reportWith(good);
    check(faithful.commentary == good && faithful.commentaryCheck.state == "checked", "the comment is kept and checked");
    check(faithful.commentaryCheck.check.outcome == "all_supported" && faithful.commentaryCheck.marked == good, "no mark on true sentences: " + faithful.commentaryCheck.marked);
    std::vector<orch::CriticFinding> longOnes;
    for (const auto& f : all)
        if (f.bars > 1) longOnes.push_back(f);
    const std::string dashed = trueComment(longOnes, kLongDash);
    check(dashed.find(kLongDash) != std::string::npos, "the comment names a range of bars");
    check(reportWith(dashed).commentaryCheck.marked == dashed, "no mark on true sentences with a long dash");
    const auto wrong = reportWith(good + " " + moved);
    check(wrong.commentaryCheck.marked == good + " " + moved + " [contradicted: locator]", "only the moved sentence is marked: " + wrong.commentaryCheck.marked);
    check(reportWith(kRightButNotFound).commentaryCheck.marked == kRightButNotFound + " [unsupported: no_finding_at_place]", "a value without a finding is marked as unsupported");
    // New marks name the checker that made them; a report without a checked text has no marks and no version.
    check(orch::criticReportToJson(wrong)["checker_version"].asInt() == 2, "a new report with marks names checker version 2");
    check(!orch::criticReportToJson(critiqueOf(score)).asObject().contains("checker_version"), "a report without a comment has no version");

    // A comment that could not be checked has no labels, so no version made them.
    orch::CriticReport unchecked;
    unchecked.commentary = good;
    unchecked.commentaryCheck.state = "unchecked";
    unchecked.commentaryCheck.marked = good;
    check(!orch::criticReportToJson(unchecked).asObject().contains("checker_version"), "a report with an unchecked comment has no version");

    orch::CriticDiffChange change;
    change.op = "replace";
    change.statement = "TRACK LEAD";
    std::vector<orch::CriticDiffChange> changes;
    for (const auto& f : all) {
        change.expected = sentence(f);
        changes.push_back(change);
    }
    change.expected = moved;
    changes.push_back(change);
    const auto claims = orch::checkCriticDiffClaims(changes, orch::critiqueFactsFromScore(score, critiqueOf(score)));
    for (std::size_t i = 0; i < claims.size(); ++i)
        check((claims[i].outcome == "all_supported") == (i + 1 < claims.size()), "claim of a proposed change: " + changes[i].expected);
    orch::CriticReport claimReport;
    claimReport.diffCheck = claims;
    check(orch::criticReportToJson(claimReport)["checker_version"].asInt() == 2, "a report with checked claims names the version too");
}

// ---------------- the MCP tool ----------------
Json call(mcp::McpServer& server, Json arguments) {
    Json meta = Json::object();
    meta[mcp::kMetaProtocolVersion] = Json(mcp::kModernRevision);
    meta[mcp::kMetaClientCapabilities] = Json::object();
    Json params = Json::object();
    params["name"] = Json("evaluate.critique_support");
    params["arguments"] = std::move(arguments);
    params["_meta"] = meta;
    Json msg = Json::object();
    msg["jsonrpc"] = Json("2.0");
    msg["id"] = Json(1);
    msg["method"] = Json("tools/call");
    msg["params"] = std::move(params);
    const auto reply = server.handle(msg);
    return reply ? *reply : Json();
}

void toolCases() {
    const Composition score = song();
    const auto report = critiqueOf(score);
    const auto facts = orch::critiqueFactsFromScore(score, report);
    std::string text;
    for (const auto& f : report.findings) text += sentence(f) + "\n" + movedSentence(f, report.findings) + "\n";
    mcp::McpServer server(mcp::builtinRegistry());
    Json args = Json::object();
    args["critique"] = Json(text);
    args["facts"] = orch::critiqueFactSetJson(facts);
    const Json reply = call(server, args);
    const Json& answer = reply["result"];
    check(!answer["isError"].asBool(false), "the tool accepts the facts a song gives: " + answer.dump().substr(0, 400));
    const Json& got = answer["structuredContent"];
    const auto n = static_cast<std::int64_t>(report.findings.size());
    check(n > 0 && got["counts"]["supported"].asInt() == n && got["counts"]["contradicted"].asInt() == n, "every true sentence supported, every moved one not: " + got["counts"].dump());
    check(got["matches"].dump() == orch::critiqueCheckJson(orch::checkCritique(text, facts), text)["matches"].dump(), "the tool labels as the core does");
    check(got["checker_version"].asInt() == 2, "the tool names checker version 2");
    args["critique"] = Json(kRightButNotFound);
    const Json noFinding = call(server, args);
    const Json& match = noFinding["result"]["structuredContent"]["matches"].asArray().at(0);
    check(match["label"].asString() == "unsupported" && match["reason"].asString() == "no_finding_at_place", "the tool shows the reason: " + match.dump());
    // A bar below 1 is refused, not read as "no bars".
    args["facts"]["facts"] = Json::parse(R"J([{"id": "F1", "kind": "located", "metric": "song.hook_recurrence", "value": 0.3, "first_bar": 0}])J").value();
    const Json refused = call(server, args);
    check((refused.contains("error") || refused["result"]["isError"].asBool(false)) && refused.dump().find("first_bar") != std::string::npos,
          "a first bar of 0 is refused by name: " + refused.dump().substr(0, 400));
}

// ---------------- the studio command ----------------
struct Answer {
    int code = -1;
    Json result;
    std::string out;
};

void studioCases(const std::filesystem::path& dir) {
    std::filesystem::create_directories(dir);
    const auto write = [&dir](const char* name, const std::string& text) {
        std::ofstream(dir / name, std::ios::binary) << text;
        return pathToUtf8(dir / name);
    };
    auto store = std::make_shared<ws::MemoryWorkspaceStore>();
    check(ws::WorkspaceService::create(*store, "Right finding").ok(), "a workspace");
    {
        auto service = ws::WorkspaceService::open(*store).value();
        const auto head = service.snapshot("main").value();
        const ws::ChangeRequest request{"main", head.token.str(), ws::envelopeFromScore(song()).value(), ws::ChangeKind::ManualEdit, "the song", "song", {}};
        check(service.commit(request, ws::Actor::user()).ok(), "the song is stored");
    }
    studio::Host host;
    host.program = "critique_right_finding_check";
    host.openProject = [store](const std::string&, bool, bool) -> Result<studio::ProjectAccess> {
        studio::ProjectAccess access;
        access.store = store;
        return access;
    };
    const auto run = [&host](std::vector<std::string> args) {
        args.insert(args.begin(), {"studio", "critique", "check"});
        args.push_back("--json");
        std::ostringstream out, err;
        std::istringstream in;
        Answer a;
        a.code = studio::run(args, host, out, err, in);
        a.out = out.str() + err.str();
        const auto j = Json::parse(out.str());
        if (j.ok()) a.result = j.value()["result"];
        return a;
    };

    const auto all = critiqueOf(song()).findings;
    std::string own, moved, dashed;
    for (const auto& f : all) {
        own += sentence(f) + "\n";
        dashed += sentence(f, kLongDash) + "\n";
        moved += movedSentence(f, all) + "\n";
    }
    const auto n = static_cast<std::int64_t>(all.size());
    const std::string ownFile = write("own.txt", own), movedFile = write("moved.txt", moved);

    const Answer a = run({"--critique", ownFile, "--project", "p"});
    check(a.code == 0 && n > 0 && a.result["counts"]["supported"].asInt() == n && a.result["counts"]["total"].asInt() == n,
          "the critic's own sentences are all supported: " + a.result["counts"].dump() + " " + a.out.substr(0, 300));
    check(a.result["marked"].asString() == own, "nothing is marked");
    check(a.result["checker_version"].asInt() == 2, "the command names checker version 2");
    const Answer d = run({"--critique", write("dashed.txt", dashed), "--project", "p"});
    check(d.code == 0 && dashed != own && d.result["counts"]["supported"].asInt() == n && d.result["marked"].asString() == dashed,
          "the same sentences with a long dash are all supported: " + d.result["counts"].dump());
    const Answer b = run({"--critique", movedFile, "--project", "p"});
    check(b.code == 0 && b.result["counts"]["contradicted"].asInt() == n, "every moved sentence is contradicted: " + b.result["counts"].dump());

    const Answer c = run({"--critique", write("not-found.txt", kRightButNotFound + "\n"), "--project", "p"});
    const Json& match = c.result["matches"].asArray().at(0);
    check(c.code == 0 && match["label"].asString() == "unsupported" && match["reason"].asString() == "no_finding_at_place", "the command shows the reason: " + match.dump());

    // The printed facts say where each finding is; given back, they give the same labels.
    bool bars = false, track = false;
    for (const Json& f : a.result["facts"]["facts"].asArray()) {
        if (f["kind"].asString() != "located") {
            check(!f.contains("first_bar") && !f.contains("track"), "a whole-song fact has no bars");
            continue;
        }
        bars = f["first_bar"].asInt() >= 1 && f["last_bar"].asInt() >= f["first_bar"].asInt();
        check(bars, "a finding is printed with its bars: " + f.dump());
        track = track || f["track"].asString() == "BASS";
    }
    check(track, "a track finding is printed with its track");
    const std::string factsFile = write("facts.json", a.result["facts"].dump());
    check(run({"--critique", ownFile, "--facts", factsFile}).result["matches"].dump() == a.result["matches"].dump(), "the same labels from the printed facts (own)");
    check(run({"--critique", movedFile, "--facts", factsFile}).result["matches"].dump() == b.result["matches"].dump(), "the same labels from the printed facts (moved)");

    // A critique stored before the checker had a version: shown as stored, with its old mark and without a version.
    Json check1 = Json::object();
    check1["state"] = "checked";
    check1["marked"] = sentence(all.front()) + " [contradicted: number]";
    Json oldReport = Json::object();
    oldReport["commentary"] = sentence(all.front());
    oldReport["commentary_check"] = check1;
    ws::IdGenerator ids;
    const auto eventId = ids.next<ws::IdKind::Event>();
    const auto head = ws::WorkspaceService::open(*store).value().snapshot("main").value().revision.id.str();
    {
        auto tx = store->write();
        check(tx.ok() && eventId.ok(), "the store takes a stored critique");
        if (!tx.ok() || !eventId.ok()) return;
        const auto blob = tx.value()->writeBlobs().put(ws::BlobKind::Diagnostic, oldReport.dump());
        check(blob.ok(), "the old report is stored");
        if (!blob.ok()) return;
        Json payload = Json::object();
        payload["schema"] = "mg.studio.critique/1";
        payload["id"] = eventId.value().str();
        payload["critic"] = "role";
        payload["role"] = "independent_critic";
        payload["revision"] = head;
        payload["state"] = "staged";
        payload["findings"] = 1;
        payload["report_hash"] = blob.value().ref.hash;
        const ws::EventRecord event{eventId.value(), "studio.critique.recorded", head, payload.dump(), ws::utcNow()};
        check(tx.value()->appendEvent(event).ok() && tx.value()->commit().ok(), "the old critique is stored");
    }
    std::ostringstream out, err;
    std::istringstream in;
    const int code = studio::run({"studio", "critique", "show", eventId.value().str(), "--project", "p", "--json"}, host, out, err, in);
    const auto shown = Json::parse(out.str());
    check(code == 0 && shown.ok() && shown.value()["result"]["report"].dump() == oldReport.dump(), "the old critique is shown as stored: " + out.str().substr(0, 400));
}

}  // namespace

MG_TEST_MAIN_ARGS(critique_right_finding_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "core") {
        songCases();
        plantedCases();
        rangeSpellingCases();
        trackWithoutPlaceCases();
        sourceCases();
        commentCases();
    } else if (mode == "mcp") {
        toolCases();
    } else if (mode == "studio" && argc > 2) {
        studioCases(std::filesystem::path(argv[2]));
    } else {
        std::printf("usage: critique_right_finding_check core | mcp | studio <scratch dir>\n");
        return 2;
    }
    std::printf("critique_right_finding_check %s: %s\n", mode.c_str(), failures == 0 ? "OK" : "FAILED");
    return failures == 0 ? 0 : 1;
}
