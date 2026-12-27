// MG-4577: every finding of the song factory judge gives its bars, its chart lines or "whole song", beside today's sentence.
// Every song is made up. Cases: finding_bars (the bars are those where the fault was put), every_rule_has_a_place (no rule
// without a case here, and no place for a pass), old_fields_same (without the new fields the result is what it was).
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/factory_judge.h"

using namespace mg;
namespace fj = mg::analysis::factory;

namespace {

constexpr long long kSix = 120, kBar = 1920;  // PPQ 480, 4/4

int failures = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("mg4577_judge_places_check: FAIL %s\n", what.c_str());
    ++failures;
}

struct Case {
    std::string name, code;
    fj::SongView song;
    fj::JudgeProfile profile;
    std::string where;  // the place in words
    int places = 0;     // 0: no number (whole song)
    fj::ChartFindings findings = {};
};

fj::SongView view(chart::Dialect d, double tempo = 120) {
    fj::SongView s;
    for (const auto& l : chart::dialectInfo(d).lanes) {
        s.laneCodes.push_back(l.code);
        s.expectedNames.push_back(l.trackName);
    }
    s.trackNames = s.expectedNames;
    s.tempos = {{0, tempo}};
    return s;
}
void add(fj::SongView& s, const std::string& lane, long long start, long long dur, int pitch, int vel = 90) {
    auto& ns = s.lanes[lane];
    ns.push_back({start, dur, pitch, vel});
    std::sort(ns.begin(), ns.end(), [](const auto& a, const auto& b) { return a.start < b.start || (a.start == b.start && a.pitch < b.pitch); });
}
// The first tick of a bar of the song (4/4).
long long bar(int n) { return (n - 1) * kBar; }
// Bars first..last of an effects lane, each different and full, so that nothing else is found.
void fill(fj::SongView& s, int first, int last) {
    for (int b = first; b <= last; ++b) add(s, "FX", bar(b), kBar, 20 + b);
}
fj::SongView filled(int bars, double tempo = 120) {
    auto s = view(chart::Dialect::Funk, tempo);
    fill(s, 1, bars);
    return s;
}
// A song in which each letter is a bar of its own kind, "." an empty bar and "?" a bar that no other bar equals.
fj::SongView letters(const std::string& bars) {
    auto s = view(chart::Dialect::Funk);
    for (std::size_t i = 0; i < bars.size(); ++i) {
        const long long at = static_cast<long long>(i) * kBar;
        if (bars[i] == '?') add(s, "FX", at, kSix, 20 + static_cast<int>(i));
        else if (bars[i] != '.') add(s, "FX", at + 4 * kSix, kSix, bars[i]);
    }
    return s;
}

std::vector<Case> cases() {
    using chart::Dialect;
    const fj::JudgeProfile funk = fj::profileFor(Dialect::Funk), industrial = fj::profileFor(Dialect::Industrial);
    std::vector<Case> out;
    const auto put = [&](const std::string& name, const std::string& code, const fj::SongView& s, const fj::JudgeProfile& p, const std::string& where,
                         int places) { out.push_back({name, code, s, p, where, places}); };

    // ---- silence ----
    const std::string silence = "factory.judge.silence";
    {
        auto s = view(Dialect::Funk, 60);  // a bar lasts 4 seconds
        for (int b = 1; b <= 24; ++b) {
            const bool hole = b == 9 || b == 20;
            add(s, "BASS", bar(b), hole ? 2 * kSix : kBar, 30 + b);
            if (hole) add(s, "BASS", bar(b) + 14 * kSix, 2 * kSix, 30 + b);
        }
        put("two silences of 3 seconds", silence, s, funk, "bars 9, 20", 2);
        s.comments = {"# the band stops"};
        put("two stops on purpose", silence, s, funk, "bars 9, 20", 2);
    }
    {
        auto s = view(Dialect::Funk);
        fill(s, 1, 1);
        fill(s, 4, 4);
        put("notes in bars 1 and 4 only", silence, s, funk, "bars 2 to 3", 1);
        auto early = view(Dialect::Funk);
        fill(early, 1, 1);
        add(early, "FX", bar(4) - 12, kBar, 60);
        put("the note after it is 12 ticks early", silence, early, funk, "bars 2 to 3", 1);
        auto before = view(Dialect::Funk);
        fill(before, 3, 6);
        put("before the first note", silence, before, funk, "bars 1 to 2", 1);
        auto over = view(Dialect::Funk);
        fill(over, 1, 4);
        add(over, "FX", bar(5), 8 * kSix, 60);
        add(over, "FX", bar(6) + 10 * kSix, kBar, 61);
        put("over a bar line", silence, over, funk, "bars 5 to 6", 1);
    }
    {
        auto s = view(Dialect::Funk, 60);
        s.metres = {{0, 4, 4}, {bar(5), 3, 4}};
        fill(s, 1, 4);
        for (int b = 0; b < 6; ++b)
            if (b != 2) add(s, "FX", bar(5) + b * 1440, 1440, 60 + b);
        put("after a change to 3/4", silence, s, funk, "bar 7", 1);
    }
    // ---- copied bars ----
    const std::string copied = "factory.judge.copied_bars";
    auto anyCopy = funk;
    anyCopy.copiedRemark = 0;
    const std::string model = "ABACDBAE", other(16, '?');
    put("the model repeats itself", copied, letters(other + model + other + model + "??"), anyCopy, "bars 41 to 48 equal bars 17 to 24; 11 copied bars in all", 11);
    put("the longer of two runs", copied, letters("ABC?ABC?PQRS?PQRS"), anyCopy, "bars 14 to 17 equal bars 9 to 12; 7 copied bars in all", 7);
    put("the first of two equal runs", copied, letters("ABC?ABC?PQR?PQR"), anyCopy, "bars 5 to 7 equal bars 1 to 3; 6 copied bars in all", 6);
    put("a loop of one bar", copied, letters("AAAAAAAA"), anyCopy, "bars 5 to 8 equal bars 1 to 4; 7 copied bars in all", 7);
    put("ten empty bars", copied, letters("ABC..........ABC?"), anyCopy, "bars 14 to 16 equal bars 1 to 3; 3 copied bars in all", 3);
    put("an empty bar ends a run", copied, letters("AB.CD?AB.CD"), anyCopy, "bars 7 to 8 equal bars 1 to 2; 4 copied bars in all", 4);
    put("one copied bar", copied, letters("AA?"), anyCopy, "bar 2 equals bar 1; 1 copied bar in all", 1);
    // ---- equal chorus bars ----
    {
        auto s = filled(40);
        for (int b = 25; b <= 33; ++b) add(s, "BASS", bar(b) + 4 * kSix, kSix, 30 + b);
        s.sections = {{"Verse", 0, bar(25)}, {"Chorus", bar(25), bar(34)}, {"Outro", bar(34), bar(41)}};
        put("nine equal chorus bars", "factory.judge.equal_chorus", s, funk, "bars 25 to 33", 1);
    }
    // ---- clashes ----
    {
        auto p = funk;
        p.clashRemark = 0;
        auto s = filled(12);
        for (int b = 3; b <= 9; ++b) {
            add(s, "EP", bar(b), 8 * kSix, 60);
            add(s, "ORGAN", bar(b), 8 * kSix, 61);
        }
        add(s, "ORGAN", bar(3) + 8 * kSix, 8 * kSix, 60);  // the same two lanes again in bar 3, the other way round
        add(s, "EP", bar(3) + 8 * kSix, 8 * kSix, 61);
        put("seven bars with clashes", "factory.judge.clashes", s, p,
            "bar 3 EP and ORGAN, bar 4 EP and ORGAN, bar 5 EP and ORGAN, bar 6 EP and ORGAN, bar 7 EP and ORGAN, bar 8 EP and ORGAN, and 1 more", 7);
    }
    // ---- playable ranges, very low notes ----
    {
        auto p = funk;
        p.ranges = {{"BASS", {28, 60}}, {"TPT", {50, 80}}};
        auto s = filled(10);
        add(s, "BASS", bar(5), kSix, 61);
        add(s, "BASS", bar(5) + 4 * kSix, kSix, 27);
        add(s, "BASS", bar(8) - 12, kSix, 61);  // heard with bar 8
        add(s, "TPT", bar(8) - 13, kSix, 81);   // heard in bar 7
        put("notes out of range", "factory.judge.range", s, p, "bar 5 BASS, bar 7 TPT, bar 8 BASS", 3);
        auto low = filled(10);
        add(low, "BASS", bar(6), kSix, 15);
        add(low, "BASS", bar(7), kSix, 16);
        put("a note an octave under the range", "readback.keyswitches", low, p, "bar 6 BASS", 1);
    }
    // ---- stuck notes ----
    {
        auto s = filled(20);
        add(s, "BASS", bar(3), 129 * kSix, 40);
        add(s, "LEAD", bar(5), 65 * kSix, 70);
        put("a note over 8 bars", "factory.judge.stuck_note", s, funk, "bar 3 BASS", 1);
        put("notes over 4 bars", "readback.stuck_notes", s, funk, "bar 3 BASS, bar 5 LEAD", 2);
    }
    // ---- machine parts off the chord ----
    {
        auto s = view(Dialect::Industrial);
        for (int b = 1; b <= 8; ++b) {
            add(s, "PAD", bar(b), kBar, 60);
            add(s, "PAD", bar(b), kBar, 64);
            if (b >= 2 && b <= 5)
                for (int q = 0; q < 8; ++q) add(s, "ARP", bar(b) + q * 2 * kSix, kSix, 61);
        }
        put("an arpeggio off the chord", "factory.judge.machine_off", s, industrial, "bar 2 ARP, bar 3 ARP, bar 4 ARP, bar 5 ARP", 4);
    }
    // ---- three hands ----
    {
        auto s = filled(10);
        for (int b : {2, 4, 6, 8, 10})
            for (int beat : {0, 8}) {
                if (beat && b != 2) continue;
                add(s, "SNARE", bar(b) + beat * kSix, kSix, 38);
                add(s, "HATS", bar(b) + beat * kSix, kSix, 42);
                add(s, "CYM", bar(b) + beat * kSix, kSix, 49);
            }
        put("five bars for three hands", "factory.judge.three_hands", s, funk,
            "bar 2 SNARE, HATS and CYM, bar 4 SNARE, HATS and CYM, bar 6 SNARE, HATS and CYM, bar 8 SNARE, HATS and CYM, bar 10 SNARE, HATS and CYM", 5);
    }
    // ---- kick with bass: at tempo 120 a tick is 1.04 ms ----
    {
        auto s = filled(10);
        for (int b = 1; b <= 10; ++b) {
            add(s, "KICK", bar(b), kSix, 36);
            add(s, "BASS", bar(b) + (b == 4 || b == 7 ? 15 : b == 5 ? 14 : 0), kSix, 40);  // 15.6 ms and 14.6 ms
        }
        put("kick and bass apart", "readback.kick_bass_lock", s, funk, "bar 4 KICK and BASS, bar 7 KICK and BASS", 2);
    }
    // ---- values over the whole song ----
    {
        const auto shorter = filled(10);
        put("too short", "factory.judge.length", shorter, funk, "whole song", 0);
        put("too few lanes", "factory.judge.few_lanes", shorter, funk, "whole song", 0);
        put("a song without notes", "factory.judge.length", view(Dialect::Funk), funk, "whole song", 0);
        auto open = shorter;
        open.finished = false;
        std::swap(open.trackNames[0], open.trackNames[1]);
        put("no end", "factory.judge.no_end", open, funk, "whole song", 0);
        put("track names", "factory.judge.track_layout", open, funk, "whole song", 0);
        put("own parts", "factory.judge.own_parts", view(Dialect::Industrial), industrial, "whole song", 0);
        auto s = filled(20);
        for (int b = 1; b <= 20; ++b) {
            add(s, "SNARE", bar(b) + 4 * kSix, kSix, 38, 82);
            add(s, "SNARE", bar(b) + 6 * kSix, kSix, 38, 55);
            add(s, "HATS", bar(b) + kSix + 40, kSix, 42);
            add(s, "GTL", bar(b), kSix, 60);
            add(s, "GTR", bar(b), kSix, 64);
            add(s, "TPT", bar(b), 2 * kSix, 70);
        }
        put("ghosts", "readback.ghost_gap", s, funk, "whole song, SNARE", 0);
        put("hats", "readback.hat_spread", s, funk, "whole song, HATS", 0);
        put("chops", "readback.chop_lengths", s, funk, "whole song, GTL and GTR", 0);
        put("horns", "readback.horn_stabs", s, funk, "whole song, TPT", 0);
        put("swing", "readback.swing", s, funk, "whole song, HATS", 0);
        put("flat loudness", "factory.judge.flat_loudness", s, funk, "whole song, HATS, GTL and GTR", 0);
    }
    // ---- lines of the chart ----
    {
        Case c{"unreadable lines", "factory.judge.unreadable", filled(10), funk, "chart lines 14, 22", 2, {}};
        c.findings.errors = {"a", "b", "c"};
        c.findings.errorLines = {22, 14, 22};
        out.push_back(c);
        c = {"seven lines", "factory.judge.unreadable", filled(10), funk, "chart lines 1, 2, 3, 4, 5, 6, and 1 more", 7, {}};
        c.findings.errors.assign(7, "a");
        c.findings.errorLines = {1, 2, 3, 4, 5, 6, 7};
        out.push_back(c);
        c = {"a warning without a line", "factory.judge.warnings", filled(10), funk, "whole song", 0, {}};
        c.findings.warnings = {"a"};
        c.findings.warningLines = {0};
        out.push_back(c);
        c = {"one with and one without", "factory.judge.warnings", filled(10), funk, "chart line 9, and the whole song", 1, {}};
        c.findings.warnings = {"a", "b"};
        c.findings.warningLines = {9, 0};
        out.push_back(c);
    }
    return out;
}

struct Found {
    std::string verdict;
    fj::FindingPlace place;
};
std::map<std::string, Found> found(const fj::Judgement& j) {
    std::map<std::string, Found> out;
    for (const auto& g : j.guards) out[g.code] = {g.verdict, g.place};
    for (const auto& r : j.readback) out[r.code] = {r.verdict, r.place};
    return out;
}
fj::Judgement judged(const Case& c) { return fj::judgeSong(c.song, c.profile, fj::RuleSet::Strict, c.findings); }
bool isFinding(const std::string& verdict) { return verdict == "hold" || verdict == "remark" || verdict == "inspect"; }

void findingBars() {
    for (const auto& c : cases()) {
        const auto all = found(judged(c));
        const auto it = all.find(c.code);
        check(it != all.end() && isFinding(it->second.verdict), c.name + ": " + c.code + " is a finding");
        if (it == all.end()) continue;
        const auto& p = it->second.place;
        check(p.where == c.where, c.name + ": '" + p.where + "', not '" + c.where + "'");
        check(p.places == c.places, c.name + ": " + std::to_string(p.places) + " places");
        check(p.at.size() <= 6, c.name + ": at most 6 are listed");
        if (p.kind != "bars") continue;
        for (std::size_t i = 0; i < p.at.size(); ++i) {
            const auto& x = p.at[i];
            check(x.songBar >= 1 && x.lastSongBar >= x.songBar && (i == 0 || p.at[i - 1].songBar <= x.songBar), c.name + ": bars in song order");
            check(!x.line, c.name + ": no chart line");
        }
    }
    // The fields of one place, with its section.
    for (const auto& c : cases()) {
        const auto j = judged(c);
        const Json out = fj::judgementJson(j);
        for (const auto& g : out["guards"].asArray()) {
            if (g["code"].asString() != c.code || !g.contains("at")) continue;
            const Json& first = g["at"].asArray().at(0);
            if (c.name == "nine equal chorus bars")
                check(first["section"].asString() == "Chorus" && first["section_bar"].asInt() == 1 && first["song_bar"].asInt() == 25 &&
                          first["last_song_bar"].asInt() == 33 && !first.contains("lane"),
                      c.name + ": " + first.dump());
            if (c.name == "seven bars with clashes")
                check(first["lane"].asString() == "EP" && first["lanes"].size() == 2 && !first.contains("section") && g["places"].asInt() == 7, c.name + ": " + first.dump());
            if (c.name == "notes in bars 1 and 4 only") check(first["lane"].asString() == "ALL" && first["song_bar"].asInt() == 2 && first["last_song_bar"].asInt() == 3, c.name + ": " + first.dump());
            if (c.name == "the model repeats itself") check(first["song_bar"].asInt() == 41 && first["equals_song_bar"].asInt() == 17, c.name + ": " + first.dump());
            if (c.name == "unreadable lines") check(first["line"].asInt() == 14 && first.size() == 1 && g["kind"].asString() == "chart_lines", c.name + ": " + first.dump());
        }
    }
}

void everyRule() {
    std::set<std::string> known, tested;
    for (const auto& c : cases()) {
        for (const auto& [code, f] : found(judged(c))) {
            known.insert(code);
            if (isFinding(f.verdict))
                check(!f.place.where.empty() && (f.place.kind == "bars" || f.place.kind == "chart_lines" || f.place.kind == "whole_song"),
                      c.name + ": the finding " + code + " has no place");
            else
                check(f.place.kind.empty() && f.place.where.empty() && f.place.at.empty(), c.name + ": " + code + " is " + f.verdict + " and has a place");
        }
        tested.insert(c.code);
    }
    for (const auto& code : known) check(tested.count(code) > 0, code + " has no case in this test");
    // A song without notes: nothing names a bar.
    for (const auto d : {chart::Dialect::Funk, chart::Dialect::Industrial})
        for (const auto& [code, f] : found(fj::judgeSong(view(d), fj::profileFor(d)))) check(f.place.kind.empty() || f.place.kind == "whole_song", "no notes: " + code);
}

Json without(const Json& in, const std::set<std::string>& names) {
    Json out = Json::object();
    for (const auto& [name, value] : in.asObject())
        if (!names.count(name)) out[name] = value;
    return out;
}

void oldFields() {
    const std::set<std::string> added = {"kind", "at", "places", "where"};
    for (const auto& c : cases()) {
        const auto j = judged(c);
        const Json before = fj::judgementJson(j, false), now = fj::judgementJson(j);
        check(now["places_rules"].asString() == fj::kPlacesRules && !before.contains("places_rules"), c.name + ": the mark");
        Json stripped = without(now, {"places_rules", "guards", "readback"});
        for (const char* list : {"guards", "readback"}) {
            Json rows = Json::array();
            for (const auto& e : now[list].asArray()) rows.push(without(e, added));
            stripped[list] = rows;
            for (const auto& e : before[list].asArray())
                for (const auto& name : added) check(!e.contains(name), c.name + ": without places there is no field " + name);
        }
        check(stripped.dump() == before.dump(), c.name + ": a field of today changed");
        for (const auto& g : j.guards) check(g.place.where.empty() || g.message.find(g.place.where) == std::string::npos, c.name + ": the place is in the sentence");
    }
    // The hash of the rules and limits as an older program wrote it into its records.
    check(fj::judgeConstantsSha256(fj::profileFor(chart::Dialect::Funk), fj::RuleSet::Judge400) ==
              "2db1536ef60a443859bd914614cda2c57b3d623765cdd26b99a4a4535e170f3c",
          "the hash of the rules");
    check(std::string(fj::kJudgeRules) == "mg.factory.judge/1", "the name of the rules");
}

}  // namespace

MG_TEST_MAIN_ARGS(mg4577_judge_places_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    const std::map<std::string, std::function<void()>> all = {
        {"finding_bars", findingBars}, {"every_rule_has_a_place", everyRule}, {"old_fields_same", oldFields}};
    const auto it = all.find(wanted);
    if (it == all.end()) return 2;
    failures = 0;
    it->second();
    if (failures == 0) std::printf("mg4577_judge_places_check %s: OK\n", wanted.c_str());
    return failures ? 1 : 0;
}
