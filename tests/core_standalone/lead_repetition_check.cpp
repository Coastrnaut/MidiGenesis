// MG-1264 exact bar repetition of leads: planted songs with known numbers, and the advisory finding melody.looping on a
// lead that repeats one bar, with the planted failures of both acceptance rows (an interval figure at a new pitch, and
// ordinary repetition). Qt-free (mg_core only), offline. Prints "lead_repetition_check: OK".
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/lead_repetition.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick Q = 480;
constexpr Tick BAR = 1920;

bool near(double a, double b) { return std::fabs(a - b) <= 1e-12; }

void note(Composition& c, Track& t, Tick start, Tick duration, int pitch, int velocity = 90) {
    Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    n.velocity = velocity;
    t.notes.push_back(n);
}
// One track; each number is one 4/4 bar that starts a three-note figure on that pitch, 0 is a silent bar.
Track& addTrack(Composition& c, const std::string& name, TrackRole role, const std::vector<int>& bars) {
    Track t;
    t.id = c.allocateId();
    t.name = name;
    t.role = role;
    for (std::size_t b = 0; b < bars.size(); ++b) {
        if (bars[b] == 0) continue;
        const Tick at = static_cast<Tick>(b) * BAR;
        note(c, t, at, Q, bars[b]);
        note(c, t, at + Q, Q / 2, bars[b] + 4);
        note(c, t, at + 2 * Q, Q, bars[b] + 2);
    }
    c.tracks.push_back(t);
    return c.tracks.back();
}
Composition leadSong(const std::vector<int>& bars) {
    Composition c;
    addTrack(c, "Lead", TrackRole::Lead, bars);
    return c;
}
struct Want {
    int bars, copies, longest, run;
};
bool matches(const LeadRepetition& r, const Want& w) {
    const bool ok = r.bars == w.bars && r.barCopies == w.copies && r.longestExactRepeatBars == w.longest && r.maxConsecutiveBarCopies == w.run &&
                    near(r.barCopyShare, static_cast<double>(w.copies) / w.bars);
    if (!ok)
        std::fprintf(stderr, "got bars %d copies %d longest %d run %d share %f\n", r.bars, r.barCopies, r.longestExactRepeatBars,
                     r.maxConsecutiveBarCopies, r.barCopyShare);
    return ok;
}

int loopingLead() {
    const Composition c = leadSong({60, 60, 60, 60, 60, 60, 60, 60});
    const auto r = leadRepetition(c);
    CHECK(r.leads.size() == 1 && r.reason.empty());
    CHECK(matches(r.leads[0], {8, 7, 4, 7}));
    CHECK(near(r.leads[0].barCopyShare, 7.0 / 8.0));
    CHECK(r.leads[0].track == 0 && r.leads[0].source == "lead");
    CHECK(r.findings.size() == 1);
    const Finding& f = r.findings[0];
    CHECK(f.code == "melody.looping" && f.severity == FindingSeverity::Advisory && f.status == FindingStatus::Violated);
    CHECK(f.location.track == 0 && f.location.startTick == 0 && f.location.endTick == 8 * BAR);
    CHECK(f.location.noteIds.size() == 24);
    CHECK(f.extra["first_bar"].asInt() == 1 && f.extra["last_bar"].asInt() == 8);
    // Planted failure: the same figure on a new pitch in every bar repeats its intervals, but no bar is a copy.
    const auto moved = leadRepetition(leadSong({60, 61, 62, 63, 64, 65, 66, 67}));
    CHECK(matches(moved.leads[0], {8, 0, 0, 0}));
    CHECK(moved.findings.empty());
    // Same song, same report; the JSON carries the numbers and the limit.
    const std::string json = leadRepetitionJson(r).dump();
    CHECK(json == leadRepetitionJson(leadRepetition(c)).dump());
    CHECK(json.find("mg.lead_repetition/1") != std::string::npos && json.find("two or more different bars is not flagged") != std::string::npos);
    return 0;
}

int ordinaryRepetition() {
    // Through-composed.
    const auto through = leadRepetition(leadSong({60, 64, 62, 67, 65, 69, 59, 72}));
    CHECK(matches(through.leads[0], {8, 0, 0, 0}) && through.findings.empty());
    // Planted failure: a four-bar phrase played twice is a repeat and no loop.
    const auto phrase = leadRepetition(leadSong({60, 64, 62, 67, 60, 64, 62, 67}));
    CHECK(matches(phrase.leads[0], {8, 0, 4, 0}) && phrase.findings.empty());
    // Two copies in a row give no finding, three do, and the finding starts at the copied bar.
    const auto two = leadRepetition(leadSong({64, 60, 60, 60, 65}));
    CHECK(matches(two.leads[0], {5, 2, 1, 2}) && two.findings.empty());
    const auto three = leadRepetition(leadSong({64, 60, 60, 60, 60, 65}));
    CHECK(matches(three.leads[0], {6, 3, 2, 3}) && three.findings.size() == 1);
    CHECK(three.findings[0].location.startTick == BAR && three.findings[0].location.endTick == 5 * BAR);
    // A two-bar loop: visible in the longest repeat, no finding.
    const auto pair = leadRepetition(leadSong({60, 64, 60, 64, 60, 64, 60, 64}));
    CHECK(matches(pair.leads[0], {8, 0, 4, 0}) && pair.findings.empty());
    return 0;
}

int barRules() {
    // A silent bar ends a run and is not counted; inside a repeated block it is allowed, at its ends it is not counted.
    const auto silent = leadRepetition(leadSong({60, 60, 0, 60, 60}));
    CHECK(matches(silent.leads[0], {4, 2, 2, 1}) && silent.findings.empty());
    const auto inside = leadRepetition(leadSong({60, 0, 64, 67, 60, 0, 64}));
    CHECK(matches(inside.leads[0], {5, 0, 3, 0}));
    const auto ends = leadRepetition(leadSong({0, 60, 0, 65, 0, 60, 0, 67}));
    CHECK(matches(ends.leads[0], {4, 0, 1, 0}));
    // Loudness does not matter, duration does.
    Composition loud = leadSong({60, 60});
    loud.tracks[0].notes[3].velocity = 30;
    CHECK(leadRepetition(loud).leads[0].barCopies == 1);
    Composition held = leadSong({60, 60});
    held.tracks[0].notes[3].duration = Q / 2;
    CHECK(leadRepetition(held).leads[0].barCopies == 0);
    // Bars of another length are never copies: the same notes in a 4/4 and a 3/4 bar.
    Composition metre = leadSong({60, 60});
    metre.timeMap.setMeter(1, 3, 4);
    CHECK(leadRepetition(metre).leads[0].barCopies == 0);
    return 0;
}

int whichLead() {
    // Two leads give two entries; other tracks are not read while there is a lead.
    Composition c = leadSong({60, 60, 60, 60});
    addTrack(c, "Bass", TrackRole::Bass, {36, 36, 36, 36});
    addTrack(c, "Second", TrackRole::Lead, {72, 74, 76, 77});
    auto r = leadRepetition(c);
    CHECK(r.leads.size() == 2 && r.leads[0].track == 0 && r.leads[1].track == 2 && r.leads[1].name == "Second");
    CHECK(r.findings.size() == 1 && r.findings[0].location.track == 0);
    // No lead: the melody line the melody metrics use, here the highest pitched track, and the entry says so.
    Composition noLead;
    addTrack(noLead, "Bass", TrackRole::Bass, {36, 38, 40, 41});
    addTrack(noLead, "Piano", TrackRole::Piano, {72, 72, 72, 72});
    r = leadRepetition(noLead);
    CHECK(r.leads.size() == 1 && r.leads[0].source == "melody_line" && r.leads[0].track == 1);
    CHECK(r.leads[0].tracks == std::vector<std::string>{"Piano"});
    CHECK(r.findings.size() == 1 && r.findings[0].location.track == 1);
    // No melody at all: an empty list with a reason.
    Composition drums;
    Track& d = addTrack(drums, "Drums", TrackRole::Drums, {36, 36, 36, 36});
    d.channel = 9;
    r = leadRepetition(drums);
    CHECK(r.leads.empty() && r.findings.empty() && !r.reason.empty());
    CHECK(leadRepetitionJson(r)["leads"].asArray().empty() && leadRepetitionJson(r)["reason"].isString());
    CHECK(leadRepetition(Composition{}).leads.empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN(lead_repetition_check) {
    if (loopingLead() || ordinaryRepetition() || barRules() || whichLead()) return 1;
    std::printf("lead_repetition_check: OK\n");
    return 0;
}
