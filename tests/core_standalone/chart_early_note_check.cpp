// MG-4037 (specs/4037-mg-4037-chart-early-note-section-start): chart.early_note. Synthetic funk charts only.
//   later      a late=-20 pattern note on section 2's first step: built, it sounds 24 ticks early (at the end of
//              section 1), belongs to section 2 (table row and bar 1, as its late=0 twin), and the same pitch still
//              sounding in section 1 is trimmed by the writer (no overlap, no zero-length note)
//   first      the same in the song's first section: tick 0, one chart.note.early_start remark naming section and lane
//   outside    a note before its section not by its own late (a LAYER later=-1 copy) is refused, naming lane, pattern,
//              section and tick
//   neighbours bends of the lane, section markers and an extract-and-write round trip of the early section keep the song
// Prints "chart_early_note_check: OK".
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_writer.h"

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
using namespace mg;
using namespace mg::chart;

constexpr int kStep = 120;  // a sixteenth at PPQ 480
constexpr int kBar = 16 * kStep;

std::string replaceAll(std::string s, const std::string& a, const std::string& b) {
    for (std::size_t at = s.find(a); at != std::string::npos; at = s.find(a, at + b.size())) s.replace(at, a.size(), b);
    return s;
}

// Section 1 holds A1 for the whole bar (len=16), section 2 opens with the pushed A1.
std::string laterChart(int late, const std::string& extra = "") {
    return "SONG \"Early later\"\nTEMPO 100\nMETRE 4/4\nKEY A B C# D E F# G\n"
           "PAT hold BASS len=16\nG x... .... .... .... : A1\n"
           "PAT push BASS len=2 late=" + std::to_string(late) + "\nG x... .... x... .... : A1\n" + extra +
           "SECTION \"One\" bars=2\n1-2 hold\nSECTION \"Two\" bars=2\n1-2 push\nEND OF SONG\n";
}

std::string firstChart(int late) {
    return "SONG \"Early first\"\nTEMPO 100\nMETRE 4/4\nKEY A B C# D E F# G\n"
           "PAT push BASS len=2 late=" + std::to_string(late) + "\nG x... .... x... .... : A1\n"
           "SECTION \"Open\" bars=2\n1-2 push\nEND OF SONG\n";
}

const BuiltLane* laneOf(const BuiltSong& s, const std::string& code) {
    for (const auto& l : s.lanes)
        if (l.info.code == code) return &l;
    return nullptr;
}

int countCode(const ChartDocument& d, const std::string& code) {
    return static_cast<int>(std::count_if(d.problems.begin(), d.problems.end(), [&](const Diagnostic& p) { return p.code == code; }));
}

// The bars the empty-bar remark lists for a section ("" when there is none).
std::string emptyBars(const ChartDocument& d, const std::string& section) {
    const std::string mark = "no notes start in bar ";
    for (const auto& p : d.problems)
        if (p.code == "chart.note.empty_bars" && p.message.find("\"" + section + "\"") != std::string::npos) {
            const auto at = p.message.find(mark);
            if (at == std::string::npos) return "?";
            const auto end = p.message.find(" (", at);
            return p.message.substr(at + mark.size(), end == std::string::npos ? std::string::npos : end - at - mark.size());
        }
    return "";
}
bool hasEmptyBarRemark(const ChartDocument& d, const std::string& section) { return !emptyBars(d, section).empty(); }

// Every note of the SMF per channel and pitch: (on, off) pairs; checks none overlaps and none has zero length.
bool soundingClean(const std::vector<std::uint8_t>& smf, std::string& why) {
    auto f = midi::readSmf(smf);
    if (!f.ok()) {
        why = "unreadable SMF";
        return false;
    }
    for (const auto& t : f.value().tracks) {
        std::map<std::pair<int, int>, std::vector<std::int64_t>> open;
        for (const auto& e : t.events) {
            if (e.isMeta() || e.isSysEx() || e.data.size() < 2) continue;
            const auto key = std::make_pair(e.channel(), static_cast<int>(e.data[0]));
            const bool on = e.kind() == 0x90 && e.data[1] > 0;
            const bool off = e.kind() == 0x80 || (e.kind() == 0x90 && e.data[1] == 0);
            if (on) {
                if (!open[key].empty()) {
                    why = "pitch " + std::to_string(key.second) + " starts again while sounding at tick " + std::to_string(e.tick);
                    return false;
                }
                open[key].push_back(e.tick);
            } else if (off && !open[key].empty()) {
                if (e.tick <= open[key].back()) {
                    why = "zero-length note at tick " + std::to_string(e.tick);
                    return false;
                }
                open[key].clear();
            }
        }
    }
    return true;
}

void later() {
    auto twin = compileChart(laterChart(0), Dialect::Funk);
    auto early = compileChart(laterChart(-20), Dialect::Funk);
    check(twin.ok(), "later: the late=0 twin builds");
    check(early.ok(), std::string("later: the late=-20 chart builds") + (early.ok() ? "" : ": " + early.error().message));
    if (!twin.ok() || !early.ok()) return;
    const BuiltLane* a = laneOf(twin.value().song, "BASS");
    const BuiltLane* b = laneOf(early.value().song, "BASS");
    check(a && b && a->notes.size() == b->notes.size(), "later: the same notes");
    if (!a || !b || a->notes.size() != b->notes.size()) return;
    // Every pushed note moves 24 ticks (20% of a sixteenth) against its twin, every held note stays; looseness draws the
    // same random numbers in both builds.
    int pushed = 0, kept = 0, beforeSection = 0;
    for (std::size_t i = 0; i < a->notes.size(); ++i) {
        const int delta = a->notes[i].start - b->notes[i].start;
        if (delta == 24) ++pushed;
        else if (delta == 0) ++kept;
        if (delta == 24 && b->notes[i].start < 2 * kBar && a->notes[i].start >= 2 * kBar - 24) ++beforeSection;
    }
    check(pushed == 4 && kept == 2, "later: 4 pushed and 2 held notes (" + std::to_string(pushed) + ", " + std::to_string(kept) + ")");
    check(beforeSection == 1, "later: one note of section 2 sounds in the end of section 1");
    const auto& ta = twin.value().song.table;
    const auto& tb = early.value().song.table;
    check(ta.size() == 2 && tb.size() == 2, "later: two section rows");
    if (ta.size() == 2 && tb.size() == 2)
        for (std::size_t i = 0; i < 2; ++i)
            check(ta[i].events == tb[i].events && ta[i].lanes == tb[i].lanes,
                  "later: section " + ta[i].name + " counts " + std::to_string(tb[i].events) + " notes, its twin " + std::to_string(ta[i].events));
    check(!hasEmptyBarRemark(early.value().doc, "Two"), "later: bar 1 of section 2 is used");
    check(countCode(early.value().doc, "chart.note.early_start") == 0, "later: no first-section remark");
    std::string why;
    check(soundingClean(early.value().smf, why), "later: the writer keeps same-pitch notes apart: " + why);
    // One pushed note per bar: bar 1 of section 2 is used only by the early note.
    const auto single = [](int late) { return replaceAll(laterChart(late), "G x... .... x... .... : A1", "G x... .... .... .... : A1"); };
    auto s0 = compileChart(single(0), Dialect::Funk);
    auto s1 = compileChart(single(-20), Dialect::Funk);
    check(s0.ok() && s1.ok(), "later: the one-note charts build");
    if (s0.ok() && s1.ok()) {
        // Bar 1 is used by the early note alone. Bar 2's own pushed note crosses back into bar 1 inside the section,
        // which keeps today's rule (clarification 3): bar 2 is listed as empty, as before the change.
        check(emptyBars(s1.value().doc, "One").empty() && emptyBars(s1.value().doc, "Two") == "2",
              "later: with one note per bar only bar 2 of section Two is listed empty (got \"" + emptyBars(s1.value().doc, "Two") + "\")");
        const auto& r0 = s0.value().song.table;
        const auto& r1 = s1.value().song.table;
        check(r0.size() == r1.size() && r0.size() == 2 && r0[0].events == r1[0].events && r0[1].events == r1[1].events,
              "later: the one-note chart's sections count as its twin's");
    }
}

void first() {
    auto twin = compileChart(firstChart(0), Dialect::Funk);
    auto early = compileChart(firstChart(-30), Dialect::Funk);
    check(twin.ok(), "first: the late=0 twin builds");
    check(early.ok(), std::string("first: the late=-30 chart builds") + (early.ok() ? "" : ": " + early.error().message));
    if (!twin.ok() || !early.ok()) return;
    const BuiltLane* b = laneOf(early.value().song, "BASS");
    check(b && !b->notes.empty() && b->notes.front().start == 0, "first: the first note starts at tick 0");
    check(countCode(early.value().doc, "chart.note.early_start") == 1, "first: one chart.note.early_start remark");
    for (const auto& p : early.value().doc.problems)
        if (p.code == "chart.note.early_start")
            check(p.message.find("\"Open\"") != std::string::npos && p.message.find("lane BASS") != std::string::npos &&
                      p.message.find("late=-30") != std::string::npos && p.severity == Severity::Note,
                  "first: the remark names section, lane and late: " + p.message);
    check(twin.value().song.table.size() == 1 && early.value().song.table.size() == 1 &&
              twin.value().song.table[0].events == early.value().song.table[0].events,
          "first: the section counts the note");
    check(!hasEmptyBarRemark(early.value().doc, "Open"), "first: bar 1 is used");
    check(countCode(twin.value().doc, "chart.note.early_start") == 0, "first: the twin has no remark");
}

void outside() {
    // A LAYER copy moved one sixteenth earlier lands before the song (section One, tick -120); that is not its own late.
    const std::string layered = replaceAll(laterChart(0), "SECTION \"One\"", "LAYER SYNB from BASS later=-1\nSECTION \"One\"");
    auto r = compileChart(layered, Dialect::Funk);
    check(!r.ok(), "outside: a note moved before its section by a layer is refused");
    if (!r.ok()) {
        const std::string& m = r.error().message;
        check(m.find("lane SYNB") != std::string::npos && m.find("pattern hold") != std::string::npos && m.find("\"One\"") != std::string::npos &&
                  m.find("starts at tick -120") != std::string::npos && m.find("outside its bars 1..2") != std::string::npos,
              "outside: the refusal names lane, pattern, section and tick: " + m);
    }
    // The same layer under an early parent: the copy is earlier than the parent's own late and is refused too.
    const std::string earlyLayered = replaceAll(laterChart(-20), "SECTION \"One\"", "LAYER SYNB from BASS later=-1 in Two\nSECTION \"One\"");
    auto e = compileChart(earlyLayered, Dialect::Funk);
    check(!e.ok(), "outside: an early parent's copy moved a further sixteenth earlier is refused");
    if (!e.ok())
        check(e.error().message.find("lane SYNB") != std::string::npos && e.error().message.find("pattern push") != std::string::npos &&
                  e.error().message.find("\"Two\"") != std::string::npos,
              "outside: the refusal names the copy's lane, its parent's pattern and section Two: " + e.error().message);
    // The same layer one sixteenth later: the copy is inside section 2 and builds.
    const std::string inside = replaceAll(laterChart(-20), "SECTION \"One\"", "LAYER SYNB from BASS later=1 in Two\nSECTION \"One\"");
    auto ok = compileChart(inside, Dialect::Funk);
    check(ok.ok(), std::string("outside: a copy one sixteenth later builds") + (ok.ok() ? "" : ": " + ok.error().message));
}

void neighbours() {
    // Bends of the lane and section markers stay where they are.
    auto twin = compileChart(laterChart(0), Dialect::Funk);
    auto early = compileChart(laterChart(-20), Dialect::Funk);
    if (twin.ok() && early.ok()) {
        std::vector<std::pair<int, int>> ma, mb;
        for (const auto& m : twin.value().song.meta) ma.emplace_back(m.tick, m.kind);
        for (const auto& m : early.value().song.meta) mb.emplace_back(m.tick, m.kind);
        check(ma == mb, "neighbours: tempo, metre and section markers at the same ticks");
        const BuiltLane* a = laneOf(twin.value().song, "BASS");
        const BuiltLane* b = laneOf(early.value().song, "BASS");
        check(a && b && a->events.size() == b->events.size(), "neighbours: the lane's controller and bend events are kept");
    }
    // A mute from bar 1 of section 2 silences the early note too (found by its written time).
    {
        const std::string muted = replaceAll(laterChart(-20), "1-2 push\n", "1-2 push\n1 mute BASS\n");
        auto m = compileChart(muted, Dialect::Funk);
        check(m.ok(), std::string("neighbours: the muted chart builds") + (m.ok() ? "" : ": " + m.error().message));
        if (m.ok()) {
            const BuiltLane* b = laneOf(m.value().song, "BASS");
            check(b && std::none_of(b->notes.begin(), b->notes.end(), [](const BuiltNote& n) { return n.start >= 2 * kBar - 60 && n.start < 3 * kBar - 60; }),
                  "neighbours: a mute of bar 1 silences the early note");
        }
    }
    // Extract and write the early section unchanged: the same MIDI.
    if (early.ok()) {
        const std::string source = laterChart(-20);
        Json q = JsonObject{{"source", source}, {"dialect", "funk"}, {"lane", "BASS"}, {"section", 2}, {"boundary_policy", "preserve"}};
        auto part = extractChart(q);
        check(part.ok(), std::string("neighbours: extract section 2 BASS") + (part.ok() ? "" : ": " + part.error().message));
        if (part.ok()) {
            Json w = part.value()["request"];
            w["source"] = source;
            auto written = writeChart(w);
            check(written.ok(), std::string("neighbours: write it back unchanged") + (written.ok() ? "" : ": " + written.error().message));
            if (written.ok()) {
                auto again = compileChart(written.value()["source"].asString(), Dialect::Funk);
                check(again.ok() && again.value().smf == early.value().smf, "neighbours: the round trip keeps the MIDI bytes");
                if (again.ok()) {
                    const BuiltLane* b = laneOf(again.value().song, "BASS");
                    std::string seen;
                    for (const auto& n : b ? b->notes : std::vector<BuiltNote>{})
                        if (n.start > 2 * kBar - 400 && n.start < 2 * kBar + 400) seen += " " + std::to_string(n.start) + "/" + n.trace.placement;
                    const BuiltLane* e = laneOf(early.value().song, "BASS");
                    std::string want;
                    for (const auto& n : e ? e->notes : std::vector<BuiltNote>{})
                        if (n.start > 2 * kBar - 400 && n.start < 2 * kBar + 400) want += " " + std::to_string(n.start) + "/" + n.trace.placement;
                    check(seen == want, "neighbours: the round trip keeps the notes around section 2's start:" + seen + " | before:" + want);
                }
            }
        }
    }
}
}  // namespace

MG_TEST_MAIN_ARGS(chart_early_note_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "all";
    if (mode == "later" || mode == "all") later();
    if (mode == "first" || mode == "all") first();
    if (mode == "outside" || mode == "all") outside();
    if (mode == "neighbours" || mode == "all") neighbours();
    if (failures) return 1;
    std::printf("chart_early_note_check: OK\n");
    return 0;
}
