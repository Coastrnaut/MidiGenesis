// MG-3004: places with bar ranges, transposed and rhythm-changed relatives, a chosen start with a pickup, sections and
// the static flag of the motif report. One case for each CTest entry; the melodies are made up for this test.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/motif_details.h"

using namespace mg;

#define MD_CHECK(x) do { if (!(x)) { std::printf("motif_details_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBeat = 480, kBar = 4 * kBeat;

struct Writer {
    Track t;
    StableId next = 1;
    void note(Tick start, Tick length, int pitch) {
        Note n;
        n.id = next++;
        n.start = start;
        n.duration = length;
        n.pitch = pitch;
        t.notes.push_back(n);
    }
};

Composition songOf(const Track& t, bool sections) {
    Composition c;
    if (sections) {
        c.sections.push_back({"verse", "verse", 0, 2});
        c.sections.push_back({"chorus", "chorus", 2, 2});
    }
    Track x = t;
    x.name = "LEAD";
    x.role = TrackRole::Lead;
    c.tracks = {x};
    return c;
}

// Task T005: bar 1 the figure {60,64,67,65,62} in {240,240,480,240,720}; bar 3 the same; bar 5 the same rhythm at +7;
// bar 7 the same pitches in {360,120,480,240,720}; bar 9 at +5 in the bar-7 rhythm (neither kind).
Composition relativesSong() {
    Writer w;
    const int figure[] = {60, 64, 67, 65, 62};
    const Tick even[] = {240, 240, 480, 240, 720}, changed[] = {360, 120, 480, 240, 720};
    auto put = [&](int bar, const Tick* lengths, int shift) {
        Tick at = bar * kBar;
        for (int k = 0; k < 5; ++k) {
            w.note(at, lengths[k], figure[k] + shift);
            at += lengths[k];
        }
    };
    put(0, even, 0), put(2, even, 0), put(4, even, 7), put(6, changed, 0), put(8, changed, 5);
    return songOf(w.t, false);
}

// Task T011: a pickup eighth at bar 1 beat 4.5, then four notes in bar 2; the same at bar 3 beat 4.5 and bar 4; two
// other notes at beats 1 and 2 of bars 1 and 3 (nothing starts at 1:3).
Composition pickupSong() {
    Writer w;
    const int figure[] = {67, 69, 71, 72, 74};
    for (int bar : {0, 2}) {
        w.note(bar * kBar, kBeat, 48 + bar), w.note(bar * kBar + kBeat, kBeat, 50 + bar);
        w.note(bar * kBar + 3 * kBeat + kBeat / 2, kBeat / 2, figure[0]);
        for (int k = 1; k < 5; ++k) w.note((bar + 1) * kBar + (k - 1) * kBeat, kBeat, figure[k]);
    }
    return songOf(w.t, true);
}

// Task T008: the melodic motif in bars 1 and 5; five 62s in a dotted rhythm in bars 2 and 7 (other notes in bar 6, so
// the two figures never join into one longer repeat); verse bars 1-4, chorus bars 5-8.
Composition occurrencesSong(bool sections) {
    Writer w;
    const int figure[] = {60, 62, 64, 67};
    const Tick dotted[] = {360, 120, 360, 120, 960};
    for (int bar : {0, 4})
        for (int k = 0; k < 4; ++k) w.note(bar * kBar + k * kBeat, kBeat, figure[k]);
    for (int bar : {1, 6}) {
        Tick at = bar * kBar;
        for (Tick len : dotted) {
            w.note(at, len, 62);
            at += len;
        }
    }
    w.note(5 * kBar, 2 * kBeat, 71), w.note(5 * kBar + 2 * kBeat, 2 * kBeat, 69);
    auto c = songOf(w.t, false);
    if (sections) {
        c.sections.push_back({"verse", "verse", 0, 4});
        c.sections.push_back({"chorus", "chorus", 4, 4});
    }
    return c;
}

const analysis::MotifDetail* motifWithPitch(const analysis::MotifDiscovery& d, const analysis::MotifDetails& m, int first) {
    for (std::size_t i = 0; i < d.motifs.size(); ++i)
        if (d.motifs[i].pitches.front() == first) return &m.motifs[i];
    return nullptr;
}

int relatives() {
    const auto c = relativesSong();
    const auto d = analysis::discoverMotifs(c).value();
    const auto m = analysis::motifDetails(c, d).value();
    // The motif counted is MG-1648's own: the details keep its count and its place starts.
    MD_CHECK(m.motifs.size() == d.motifs.size());
    const auto* x = motifWithPitch(d, m, 60);
    MD_CHECK(x && x->places.size() == 2);
    for (std::size_t i = 0; i < d.motifs.size(); ++i)
        for (std::size_t p = 0; p < d.motifs[i].places.size(); ++p) MD_CHECK(m.motifs[i].places[p].start == d.motifs[i].places[p].start);
    MD_CHECK(x->places[0].firstBar == 1 && x->places[0].lastBar == 1 && x->places[0].loopBars == "1-1" && x->places[1].loopBars == "3-3");
    MD_CHECK(x->relatives.size() == 2);  // nothing at bar 9
    MD_CHECK(x->relatives[0].kind == "transposed" && x->relatives[0].semitones == 7 && x->relatives[0].loopBars == "5-5");
    MD_CHECK(x->relatives[1].kind == "rhythm_changed" && x->relatives[1].firstBar == 7 && x->relatives[1].changedOnsets == 1 && x->relatives[1].changedLengths == 2);
    MD_CHECK(!x->relativesTruncated && !x->staticPitch);
    // The JSON keeps every MG-1648 key and adds the details.
    Json j = analysis::motifDiscoveryJson(c, d);
    const Json before = j;
    analysis::addMotifDetailsJson(c, m, j);
    for (std::size_t i = 0; i < before["motifs"].asArray().size(); ++i)
        for (const auto& [k, v] : before["motifs"].asArray()[i].asObject())
            if (k != "places") MD_CHECK(j["motifs"].asArray()[i][k] == v);
    MD_CHECK(j["outcome"] == before["outcome"] && j["ostinatos"].asArray().size() == before["ostinatos"].asArray().size());
    MD_CHECK(!j.contains("chosen"));
    // More than 64 relatives: the first 64 by start, flagged.
    Writer many;
    const int figure[] = {60, 64, 67, 65};
    for (int bar = 0; bar < 70; ++bar)
        for (int k = 0; k < 4; ++k) many.note(bar * kBar + k * kBeat, kBeat, figure[k] + (bar < 2 ? 0 : 1 + bar % 5));
    const auto mc = songOf(many.t, false);
    const auto md = analysis::discoverMotifs(mc).value();
    const auto mm = analysis::motifDetails(mc, md).value();
    const auto* y = motifWithPitch(md, mm, 60);
    MD_CHECK(y && y->relatives.size() == 64 && y->relativesTruncated && y->relatives.back().firstBar == 66);
    return 0;
}

int chosen() {
    const auto c = pickupSong();
    const auto d = analysis::discoverMotifs(c, 0).value();
    const auto start = analysis::parseMotifStart(c, "1:4.5");
    MD_CHECK(start.ok() && start.value() == 3 * kBeat + kBeat / 2);
    const auto m = analysis::motifDetails(c, d, analysis::ChosenStart{0, start.value(), 5});
    MD_CHECK(m.ok() && m->chosen);
    const auto& ch = *m->chosen;
    MD_CHECK(ch.pitches.size() == 5 && ch.pitches[0] == 67 && ch.detail.places.size() == 2);
    MD_CHECK(ch.detail.places[0].pickup && ch.detail.places[0].downbeatBar == 2 && ch.detail.places[0].loopBars == "1-2");
    MD_CHECK(ch.detail.places[1].pickup && ch.detail.places[1].downbeatBar == 4 && ch.detail.places[1].loopBars == "3-4");
    // The JSON gives the start as BAR:BEAT, the text given when there is one, and the static flag by value.
    auto chosenJson = [&](const Composition& song, const analysis::ChosenStart& s) {
        const auto found = analysis::discoverMotifs(song, 0).value();
        Json j = analysis::motifDiscoveryJson(song, found);
        analysis::addMotifDetailsJson(song, analysis::motifDetails(song, found, s).value(), j);
        return j["chosen"];
    };
    const Json given = chosenJson(c, {0, start.value(), 5, "1:4.50"}), written = chosenJson(c, {0, start.value(), 5});
    MD_CHECK(given["start"].isString() && given["start"].asString() == "1:4.50" && written["start"].asString() == "1:4.5");
    MD_CHECK(given["places"].asArray()[0]["start"].asInt() == start.value() && given["static"].isBool() && !given["static"].asBool(true));
    const Json still = chosenJson(occurrencesSong(true), {0, kBar, 5, "2:1"});  // five 62s
    MD_CHECK(still["start"].asString() == "2:1" && still["static"].isBool() && still["static"].asBool(false));
    // A start on no note is refused with the start named; malformed starts are usage errors.
    const auto none = analysis::motifDetails(c, d, analysis::ChosenStart{0, analysis::parseMotifStart(c, "1:3").value(), 4});
    MD_CHECK(!none.ok() && none.error().code == "studio.usage.start" && none.error().message.find("1:3") != std::string::npos);
    const auto nine = analysis::motifDetails(c, d, analysis::ChosenStart{0, start.value(), 9});
    MD_CHECK(!nine.ok() && nine.error().code == "studio.usage.params");
    const auto tooMany = analysis::motifDetails(c, d, analysis::ChosenStart{0, 2 * kBar + 3 * kBeat + kBeat / 2, 8});
    MD_CHECK(!tooMany.ok() && tooMany.error().code == "studio.usage.start" && tooMany.error().message.find("only 5 notes") != std::string::npos);
    // A drum part is refused as today (studio.usage.track in the command).
    auto drums = c;
    drums.tracks[0].role = TrackRole::Drums;
    MD_CHECK(!analysis::discoverMotifs(drums, 0).ok());
    MD_CHECK(!analysis::parseMotifStart(c, "1:4.25").ok() && !analysis::parseMotifStart(c, "x").ok() && !analysis::parseMotifStart(c, "0:1").ok());
    MD_CHECK(analysis::parseMotifStart(c, "1:5").error().code == "studio.usage.params");
    // Without a start: no chosen motif.
    MD_CHECK(!analysis::motifDetails(c, d).value().chosen);
    return 0;
}

int occurrences() {
    const auto c = occurrencesSong(true);
    const auto d = analysis::discoverMotifs(c).value();
    const auto m = analysis::motifDetails(c, d).value();
    const auto* melodic = motifWithPitch(d, m, 60);
    MD_CHECK(melodic && melodic->places.size() == 2 && melodic->places[0].section == "verse" && melodic->places[1].section == "chorus");
    MD_CHECK(!melodic->staticPitch);
    const auto* still = motifWithPitch(d, m, 62);
    MD_CHECK(still && still->staticPitch && still->places.size() == 2 && still->places[1].section == "chorus");
    // Ostinatos: three back-to-back bars of one pitch are static, three bars of a moving figure are not.
    Writer runs;
    const int moving[] = {48, 50, 52, 53};
    for (int bar = 0; bar < 3; ++bar)
        for (int k = 0; k < 4; ++k) runs.note(bar * kBar + k * kBeat, kBeat, 36);
    for (int bar = 4; bar < 7; ++bar)
        for (int k = 0; k < 4; ++k) runs.note(bar * kBar + k * kBeat, kBeat, moving[k]);
    const auto rc = songOf(runs.t, false);
    const auto rd = analysis::discoverMotifs(rc).value();
    MD_CHECK(rd.ostinatos.size() == 2);
    Json rj = analysis::motifDiscoveryJson(rc, rd);
    analysis::addMotifDetailsJson(rc, analysis::motifDetails(rc, rd).value(), rj);
    const auto& ost = rj["ostinatos"].asArray();
    MD_CHECK(ost[0]["static"].isBool() && ost[0]["static"].asBool(false) && ost[0]["loop_bars"].asString() == "1-3");
    MD_CHECK(ost[1]["static"].isBool() && !ost[1]["static"].asBool(true) && ost[1]["loop_bars"].asString() == "5-7");
    // Without sections: null.
    const auto bare = occurrencesSong(false);
    const auto db = analysis::discoverMotifs(bare).value();
    Json j = analysis::motifDiscoveryJson(bare, db);
    analysis::addMotifDetailsJson(bare, analysis::motifDetails(bare, db).value(), j);
    MD_CHECK(j["motifs"].asArray()[0]["places"].asArray()[0]["section"].isNull());
    // A 3/4 bar inserted before bar 5: the bars still follow tickToBar.
    auto odd = occurrencesSong(true);
    odd.timeMap.setMeter(4, 3, 4);
    odd.timeMap.setMeter(5, 4, 4);
    for (auto& n : odd.tracks[0].notes)
        if (n.start >= 4 * kBar) n.start += 3 * kBeat;
    const auto dd = analysis::discoverMotifs(odd).value();
    const auto mo = analysis::motifDetails(odd, dd).value();
    for (const auto& md : mo.motifs)
        for (const auto& p : md.places) MD_CHECK(p.firstBar == odd.timeMap.tickToBar(p.start).bar + 1);
    MD_CHECK(motifWithPitch(dd, mo, 60)->places[1].firstBar == 6);
    return 0;
}

// The detail JSON held against the notes of the song (not the module's own reading).
bool reportFollowsTheSong(const Composition& c, const Json& j, bool expectChosen) {
    const auto& notes = c.tracks[0].notes;
    auto pitchAt = [&](Tick t) {
        for (const auto& n : notes)
            if (n.start == t) return n.pitch;
        return -1;
    };
    for (const auto& m : j["motifs"].asArray()) {
        const int first = static_cast<int>(m["pitches"].asArray()[0].asInt());
        bool allSame = true;
        for (const auto& p : m["pitches"].asArray()) allSame = allSame && p.asInt() == first;
        if (m["static"].asBool(!allSame) != allSame) return false;
        for (const auto& p : m["places"].asArray())  // a place holds the motif's own first pitch
            if (pitchAt(p["start"].asInt()) != first) return false;
        for (const auto& r : m["relatives"].asArray()) {
            const int semis = pitchAt(r["start"].asInt()) - first;
            if (semis != 0 && r["kind"].asString() != "transposed") return false;  // a transposed return labelled otherwise
        }
    }
    if (expectChosen && !j.contains("chosen")) return false;
    if (j.contains("chosen"))
        for (const auto& p : j["chosen"]["places"].asArray()) {
            const auto at = c.timeMap.tickToBar(p["start"].asInt());
            if (p["first_bar"].asInt() != at.bar + 1) return false;  // a pickup counted in its downbeat bar
        }
    return true;
}

int planted() {
    int rejected = 0;
    const auto c = relativesSong();
    const auto d = analysis::discoverMotifs(c).value();
    Json real = analysis::motifDiscoveryJson(c, d);
    analysis::addMotifDetailsJson(c, analysis::motifDetails(c, d).value(), real);
    MD_CHECK(reportFollowsTheSong(c, real, false));
    Json pf1 = real;  // PF-1: the transposed return listed as a literal place
    pf1["motifs"].mutArray()[0]["places"].mutArray().push_back(real["motifs"].asArray()[0]["relatives"].asArray()[0]);
    rejected += reportFollowsTheSong(c, pf1, false) ? 0 : 1;
    Json pf2 = real;  // PF-2: the transposed return labelled rhythm_changed
    pf2["motifs"].mutArray()[0]["relatives"].mutArray()[0]["kind"] = Json("rhythm_changed");
    rejected += reportFollowsTheSong(c, pf2, false) ? 0 : 1;
    const auto p = pickupSong();
    const auto dp = analysis::discoverMotifs(p, 0).value();
    Json realP = analysis::motifDiscoveryJson(p, dp);
    analysis::addMotifDetailsJson(p, analysis::motifDetails(p, dp, analysis::ChosenStart{0, 3 * kBeat + kBeat / 2, 5}).value(), realP);
    MD_CHECK(reportFollowsTheSong(p, realP, true));
    Json pf3 = realP;  // PF-3: the pickup place counted in its downbeat bar only
    pf3["chosen"]["places"].mutArray()[0]["first_bar"] = Json(2);
    pf3["chosen"]["places"].mutArray()[0]["pickup"] = Json(false);
    rejected += reportFollowsTheSong(p, pf3, true) ? 0 : 1;
    Json pf4 = realP;  // PF-4: the chosen start ignored (the automatic motif only)
    pf4.mutObject().erase("chosen");
    rejected += reportFollowsTheSong(p, pf4, true) ? 0 : 1;
    const auto s = occurrencesSong(true);
    const auto ds = analysis::discoverMotifs(s).value();
    Json realS = analysis::motifDiscoveryJson(s, ds);
    analysis::addMotifDetailsJson(s, analysis::motifDetails(s, ds).value(), realS);
    MD_CHECK(reportFollowsTheSong(s, realS, false));
    Json pf5 = realS;  // PF-5: a one-pitch motif not flagged static
    for (auto& m : pf5["motifs"].mutArray()) m["static"] = Json(false);
    rejected += reportFollowsTheSong(s, pf5, false) ? 0 : 1;
    MD_CHECK(rejected == 5);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(motif_details_check, int argc, char** argv) {
    const std::string wanted = argc > 1 ? argv[1] : "";
    int failed = 2;
    if (wanted == "relatives") failed = relatives();
    if (wanted == "chosen") failed = chosen();
    if (wanted == "occurrences") failed = occurrences();
    if (wanted == "planted") failed = planted();
    if (failed == 0) std::printf("motif_details_check %s: OK\n", wanted.c_str());
    return failed;
}
