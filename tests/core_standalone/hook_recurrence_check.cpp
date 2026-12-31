// MG-3831: theme and hook recurrence read from the notes. One case per acceptance point (argument):
//   ac02  every tag removed, the theme still counts in three of four sections; a tag on another figure counts nothing
//   ac03  the hook marked by hand is what the hook values measure; removed, the first report is back; bad marks refused
//   ac04  a return moved by a fourth or moved along the scale counts like one in place
//   ac05  only the declared hook is counted, not a figure that repeats more often
//   ac06  an untagged MIDI import with a returning figure is "repeated", the control is "not_repeated"
// Planted failures (specs/3831-mg-3831-theme-recurrence-from-notes/quickstart.md) put each old behaviour back.
// MG-3047 (recall labels, opt-in):
//   recall          six places of a theme: exact (reference), exact, transposed +7, half speed, transposed +7 and double
//                   speed, timing shifted; counts exact 2, transformed 4; moved along the scale; default output unchanged;
//                   four times and a quarter of the speed of the first place;
//                   a hook marked on a later place: the marked place is the reference, not the earliest
//   recall_planted  the label check rejects four planted reports
// Qt-free, offline. Prints "hook_recurrence_check <case>: OK".
#include "mg_test_main.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/hook_recurrence.h"
#include "midigenesis/analysis/theme_check.h"
#include "midigenesis/midi/smf.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::analysis;

namespace {

constexpr Tick kQuarter = 480;
constexpr Tick kEighth = 240;
constexpr Tick kBar = 1920;
const std::vector<int> kTheme = {60, 64, 62, 67, 65};    // C major, steps 0 2 1 4 3
const std::vector<int> kOther = {72, 71, 72, 69, 64};    // plays no part of the theme
const std::vector<int> kChorus = {67, 67, 69, 71, 64};

bool near(const std::optional<double>& a, double b) { return a && std::fabs(*a - b) <= 1e-12; }

std::vector<int> moved(std::vector<int> pitches, int semitones) {
    for (int& p : pitches) p += semitones;
    return pitches;
}

// Four sections of four bars and one lead.
Composition emptySong(const std::vector<std::string>& types = {"verse", "chorus", "verse", "chorus"}) {
    Composition c;
    c.key = {0, "major"};
    for (std::size_t s = 0; s < types.size(); ++s) {
        Section section;
        section.label = types[s] + std::to_string(s + 1);
        section.type = types[s];
        section.startBar = static_cast<int>(s) * 4;
        section.bars = 4;
        c.sections.push_back(section);
    }
    Track lead;
    lead.id = c.allocateId();
    lead.name = "Lead";
    lead.role = TrackRole::Lead;
    c.tracks.push_back(lead);
    return c;
}

void play(Composition& c, std::size_t track, int bar, const std::vector<int>& pitches, const std::string& tag = {}, Tick step = kEighth) {
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        Note n;
        n.id = c.allocateId();
        n.start = bar * kBar + static_cast<Tick>(i) * step;
        n.duration = step;
        n.pitch = pitches[i];
        n.velocity = 90;
        n.motifId = tag;
        c.tracks[track].notes.push_back(n);
    }
}

void recordTheme(Composition& c, const std::string& name, const std::vector<int>& degrees) {
    c.motifs.push_back({name, degrees, std::vector<Tick>(degrees.size(), kEighth), "test"});
}

std::string text(const Composition& c) { return hookRecurrenceJson(c, hookRecurrence(c)).dump(); }

std::vector<double> chartMetrics(const Composition& c) {
    std::vector<double> out;
    for (const auto& m : computeMetrics(c))
        if (m.id == "longform.theme_recurrence" || m.id == "song.hook_recurrence" || m.id == "song.hook_distinctiveness") out.push_back(m.unknown ? -1.0 : m.value);
    return out;
}

// AC-1: the theme in sections 1, 3 and 4, no note tagged.
int tagsRemoved() {
    Composition c = emptySong();
    recordTheme(c, "THEME", {0, 2, 1, 4, 3});
    play(c, 0, 0, kTheme);
    play(c, 0, 4, kOther);
    play(c, 0, 8, kTheme);
    play(c, 0, 13, kTheme, {}, kQuarter);  // half speed, across the bar
    CHECK(!themeCheck(c).checked);         // the reading by tags sees nothing
    auto r = hookRecurrence(c);
    CHECK(r.themes.size() == 1 && r.themes[0].checkable);
    CHECK(r.themes[0].places.size() == 3 && r.themes[0].sectionsWithTheme == 3);
    CHECK(near(r.themes[0].realisedIntervalRecurrence, 0.75));
    CHECK(r.themes[0].places[1].section == 2 && r.themes[0].places[1].start == 8 * kBar && !r.themes[0].places[1].tagged);
    // The theme's tag on another figure counts nothing; on the theme it is only named.
    for (auto& n : c.tracks[0].notes)
        if (n.start < 8 * kBar) n.motifId = "THEME";
    r = hookRecurrence(c);
    CHECK(r.themes[0].places.size() == 3 && r.themes[0].places[0].tagged && !r.themes[0].places[1].tagged);
    // Another rhythm, and a statement that is cut off, are no return.
    Composition other = emptySong();
    recordTheme(other, "THEME", {0, 2, 1, 4, 3});
    play(other, 0, 0, {60, 64, 62, 67});
    play(other, 0, 4, {60}, {}, kQuarter);
    play(other, 0, 5, {64, 62, 67, 65});
    CHECK(hookRecurrence(other).themes[0].places.empty());
    CHECK(text(c) == text(c));
    return 0;
}

// AC-2: the first chorus plays one figure, the intro another that returns twice.
int markedHook() {
    Composition c = emptySong({"intro", "chorus", "intro", "chorus"});
    play(c, 0, 0, kTheme);
    play(c, 0, 4, kChorus);
    play(c, 0, 8, kTheme);
    play(c, 0, 12, moved(kTheme, 2));
    recordTheme(c, "CHORUS", {0, 0, 1, 2, -2});
    Track drums;
    drums.id = c.allocateId();
    drums.name = "Drums";
    drums.role = TrackRole::Drums;
    drums.channel = kPercussionChannel;
    c.tracks.push_back(drums);
    play(c, 1, 0, {36, 38, 36, 38});
    const Composition before = c;
    const std::string first = text(c);
    const auto metrics = chartMetrics(c);
    auto hook = hookRecurrence(c).hook;
    CHECK(hook.source == HookSource::FirstTheme && hook.places.size() == 1 && near(hook.recurrence, 0.25));
    CHECK(near(hook.returnMatch, 0.0) && hook.distinctiveness);

    CHECK(markHook(c, c.tracks[0].id, 0, 2).ok());
    CHECK(c.tracks == before.tracks && c.motifs == before.motifs);  // no note changes
    hook = hookRecurrence(c).hook;
    CHECK(hook.source == HookSource::Marked && hook.state == HookState::Measured);
    CHECK(hook.places.size() == 3 && near(hook.recurrence, 0.75));
    CHECK(near(hook.returnMatch, 1.0));
    CHECK(hook.places[2].semitones && *hook.places[2].semitones == 2);
    CHECK(text(c) != first);
    CHECK(chartMetrics(c) == metrics);  // the metrics that feed scores do not read the mark

    // The mark travels with the saved song.
    const auto loaded = compositionFromJson(toJson(c));
    CHECK(loaded.ok() && text(loaded.value()) == text(c));

    // Refusals change nothing.
    const Composition marked = c;
    CHECK(markHook(c, 99999, 0, 2).error().code == "hook.mark_track");
    CHECK(markHook(c, c.tracks[1].id, 0, 1).error().code == "hook.mark_track");
    CHECK(markHook(c, c.tracks[0].id, 3, 3).error().code == "hook.mark_range");
    CHECK(markHook(c, c.tracks[0].id, 0, 17).error().code == "hook.mark_range");
    CHECK(markHook(c, c.tracks[0].id, 1, 3).error().code == "hook.mark_notes");
    CHECK(toJson(c).dump() == toJson(marked).dump());

    // Bars that lost their notes: said, not replaced by another hook.
    Composition emptied = c;
    std::erase_if(emptied.tracks[0].notes, [](const Note& n) { return n.start < kBar; });
    hook = hookRecurrence(emptied).hook;
    CHECK(hook.state == HookState::MarkEmpty && hook.places.empty() && !hook.recurrence);

    clearHookMark(c);
    CHECK(toJson(c).dump() == toJson(before).dump() && text(c) == first);
    return 0;
}

// AC-3: in place, a fourth higher, one scale step higher; one section carries the tag with another figure.
int realisedIntervals() {
    Composition c = emptySong();
    recordTheme(c, "THEME", {0, 2, 1, 4, 3});
    play(c, 0, 0, kTheme, "THEME");
    play(c, 0, 4, kOther, "THEME");
    play(c, 0, 8, moved(kTheme, 5), "THEME");
    play(c, 0, 12, {62, 65, 64, 69, 67}, "THEME");
    const auto r = hookRecurrence(c);
    const auto& t = r.themes[0];
    CHECK(t.places.size() == 3 && near(t.realisedIntervalRecurrence, 0.75));
    CHECK(t.places[0].semitones && *t.places[0].semitones == 0);
    CHECK(t.places[1].section == 2 && t.places[1].semitones && *t.places[1].semitones == 5);
    CHECK(t.places[2].section == 3 && !t.places[2].semitones);  // moved along the scale
    // The whole song moved: the same values.
    Composition up = c;
    for (auto& n : up.tracks[0].notes) n.pitch += 3;
    CHECK(near(hookRecurrence(up).themes[0].realisedIntervalRecurrence, 0.75));  // the step a theme starts on is not recorded, so a move along the scale is one of its patterns
    up.key.tonic = 3;
    CHECK(near(hookRecurrence(up).themes[0].realisedIntervalRecurrence, 0.75));
    return 0;
}

// AC-4: the hook twice, a riff in another part eight times.
int declaredHookOnly() {
    Composition c = emptySong();
    const std::vector<int> riff = {48, 51, 48, 46, 53, 48};
    Track keys;
    keys.id = c.allocateId();
    keys.name = "Keys";
    keys.role = TrackRole::Chords;
    c.tracks.push_back(keys);
    for (int bar = 0; bar < 16; bar += 2) play(c, 1, bar, riff);
    play(c, 0, 4, kTheme);
    play(c, 0, 12, kTheme);
    // Nothing declared: said, without a value.
    auto hook = hookRecurrence(c).hook;
    CHECK(hook.source == HookSource::None && hook.state == HookState::NotDeclared && !hook.recurrence && hook.places.empty());
    // The theme named as hook goes before the one recorded first.
    recordTheme(c, "RIFF", {0, 2, 0, -1, 3, 0});
    recordTheme(c, "Main Hook", {0, 2, 1, 4, 3});
    const auto r = hookRecurrence(c);
    CHECK(r.hook.source == HookSource::ThemeNamedHook && r.hook.theme == "Main Hook");
    CHECK(r.hook.places.size() == 2 && r.hook.sectionsWithHook == 2 && near(r.hook.recurrence, 0.5));
    CHECK(near(r.hook.returnMatch, 1.0));
    // The figure that repeats more often is there, in the figures.
    bool riffListed = false;
    for (const auto& f : r.figures) riffListed = riffListed || (f.track == 1 && f.places.size() >= 2);
    CHECK(riffListed);
    // A mark goes before the named theme.
    CHECK(markHook(c, c.tracks[1].id, 0, 1).ok());
    hook = hookRecurrence(c).hook;
    CHECK(hook.source == HookSource::Marked && hook.places.size() == 8);
    return 0;
}

Result<Composition> throughMidi(const Composition& c) {
    const auto bytes = midi::writeSmf(midi::compositionToSmf(c));
    auto file = midi::readSmf(bytes);
    if (!file.ok()) return Result<Composition>(file.error());
    midi::ImportReport report;
    return midi::smfToComposition(file.value(), report);
}

// AC-5: files that never held a theme or a tag.
int untaggedImport() {
    const std::vector<int> figure = {60, 63, 62, 67, 65, 58};
    const std::vector<int> filler = {71, 74, 69, 76, 72, 77, 70, 66, 73, 64, 75, 68, 79, 61, 78, 59};
    Composition song = emptySong({"custom"});
    play(song, 0, 0, figure);
    play(song, 0, 1, filler);
    play(song, 0, 4, moved(figure, 3));
    play(song, 0, 6, figure);
    auto imported = throughMidi(song);
    CHECK(imported.ok() && imported->motifs.empty());
    for (const auto& t : imported->tracks)
        for (const auto& n : t.notes) CHECK(n.motifId.empty());
    const auto r = hookRecurrence(imported.value());
    CHECK(r.outcome == FigureOutcome::Repeated && r.figures.size() == 1);
    CHECK(r.figures[0].notes == 6 && r.figures[0].places.size() == 3);
    CHECK(r.figures[0].places[1].semitones && *r.figures[0].places[1].semitones == 3);
    CHECK(r.hook.state == HookState::NotDeclared);

    // The control: as many notes, no figure twice; a long repeated pitch and a scale run are no figures.
    Composition control = emptySong({"custom"});
    play(control, 0, 0, filler);
    play(control, 0, 2, {60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60, 60});
    play(control, 0, 4, {50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61});
    imported = throughMidi(control);
    CHECK(imported.ok());
    CHECK(hookRecurrence(imported.value()).outcome == FigureOutcome::NotRepeated);

    Composition few = emptySong({"custom"});
    play(few, 0, 0, {60, 62, 64, 65, 67, 69, 60, 62, 64});
    imported = throughMidi(few);
    CHECK(imported.ok());
    const auto unknown = hookRecurrence(imported.value());
    CHECK(unknown.outcome == FigureOutcome::Unknown && !unknown.reason.empty());
    return 0;
}

// ---- MG-3047 recall labels ----

std::string gSuffix;  // printed after "OK"

// Twelve sections of four bars; the theme as written in bar 1, unchanged in bar 9, a fifth higher in bar 17, at half
// speed in bar 25, a fifth higher at double speed in bar 33, and as written with its last onset 20 ticks late in bar 41.
Composition recallSong() {
    Composition c = emptySong(std::vector<std::string>(12, "custom"));
    recordTheme(c, "THEME", {0, 2, 1, 4, 3});
    play(c, 0, 0, kTheme);
    play(c, 0, 8, kTheme);
    play(c, 0, 16, moved(kTheme, 7));
    play(c, 0, 24, kTheme, {}, kQuarter);
    play(c, 0, 32, moved(kTheme, 7), {}, kEighth / 2);
    play(c, 0, 40, kTheme);
    c.tracks[0].notes.back().start += 20;
    return c;
}

std::vector<std::string> changesOf(const Json& place) {
    std::vector<std::string> out;
    for (const auto& ch : place["changes"].asArray()) out.push_back(ch.asString());
    return out;
}

// The report with the MG-3047 fields taken out again.
Json withoutRecall(Json j) {
    auto strip = [](Json& group) {
        group.mutObject().erase("recall_counts");
        for (auto& p : group["places"].mutArray()) {
            p.mutObject().erase("recall");
            p.mutObject().erase("changes");
            p.mutObject().erase("reference");
        }
    };
    for (auto& t : j["themes"].mutArray()) strip(t);
    strip(j["declared_hook"]);
    for (auto& f : j["figures"].mutArray()) strip(f);
    return j;
}

int recallLabels() {
    const Composition c = recallSong();
    const auto report = hookRecurrence(c);
    const Json j = hookRecurrenceJson(c, report, true);
    const Json& places = j["themes"].asArray().at(0)["places"];
    CHECK(places.size() == 6);
    using V = std::vector<std::string>;
    const std::vector<std::pair<std::string, V>> want = {{"exact", {}}, {"exact", {}}, {"transformed", {"transposed"}}, {"transformed", {"half_speed"}},
                                                        {"transformed", {"transposed", "double_speed"}}, {"transformed", {"timing_shifted"}}};
    const int bars[] = {1, 9, 17, 25, 33, 41};
    for (std::size_t i = 0; i < 6; ++i) {
        const Json& p = places.asArray()[i];
        CHECK(p["bar"].asInt() == bars[i]);
        CHECK(p["recall"].asString() == want[i].first && changesOf(p) == want[i].second);
        CHECK(p["reference"].asBool() == (i == 0));
    }
    CHECK(places.asArray()[2]["semitones"].asInt() == 7 && places.asArray()[4]["semitones"].asInt() == 7);
    const Json& counts = j["themes"].asArray().at(0)["recall_counts"];
    CHECK(counts["exact"].asInt() == 2 && counts["transformed"].asInt() == 4);
    const Json& hookCounts = j["declared_hook"]["recall_counts"];  // the first theme is the hook
    CHECK(hookCounts["exact"].asInt() == 2 && hookCounts["transformed"].asInt() == 4);
    for (const auto& f : j["figures"].asArray())
        CHECK(f["recall_counts"]["exact"].asInt() + f["recall_counts"]["transformed"].asInt() == static_cast<std::int64_t>(f["places"].size()));
    CHECK(validateRecallLabels(c, j).ok());

    // Without the request the report is today's: no recall field, and taking the new fields out gives it back.
    const std::string plain = hookRecurrenceJson(c, report).dump();
    CHECK(plain == hookRecurrenceJson(c, report, false).dump());
    CHECK(plain.find("recall") == std::string::npos && plain.find("\"reference\"") == std::string::npos);
    CHECK(withoutRecall(j).dump() == plain);

    // Recorded in eighths, first played in quarters and later in sixteenths: against the first place four times as fast, and that is
    // the one change. The other way round it is a quarter of the speed. With only half and double speed both came out as a wrong
    // speed with a shifted timing.
    for (const bool slowFirst : {true, false}) {
        Composition far = emptySong();
        recordTheme(far, "THEME", {0, 2, 1, 4, 3});
        play(far, 0, 0, kTheme, {}, slowFirst ? kQuarter : kEighth / 2);
        play(far, 0, 8, kTheme, {}, slowFirst ? kEighth / 2 : kQuarter);
        const Json f = hookRecurrenceJson(far, hookRecurrence(far), true);
        const Json& fp = f["themes"].asArray().at(0)["places"];
        CHECK(fp.size() == 2 && fp.asArray()[0]["reference"].asBool() && fp.asArray()[1]["recall"].asString() == "transformed");
        CHECK(changesOf(fp.asArray()[1]) == V{slowFirst ? "four_times_speed" : "quarter_speed"});
        CHECK(validateRecallLabels(far, f).ok());
    }

    // Gaps of 481 ticks can't be halved or quartered in whole ticks. A return played as evenly as ticks allow, with gaps of 240 and 241
    // (or 120 and 121), is at double (or four times the) speed and nothing else. A gap more than a tick away is shifted all the same.
    for (const Tick times : {Tick{2}, Tick{4}}) {
        for (const bool late : {false, true}) {
            Composition odd = emptySong();
            recordTheme(odd, "THEME", {0, 2, 1, 4, 3});
            play(odd, 0, 0, kTheme, {}, kQuarter + 1);
            play(odd, 0, 8, kTheme, {}, kQuarter / times);
            auto& notes = odd.tracks[0].notes;
            for (std::size_t i = 0; i < kTheme.size(); ++i)
                notes[kTheme.size() + i].start = 8 * kBar + (static_cast<Tick>(i) * (kQuarter + 1) + times - 1) / times;
            if (late) notes.back().start += 2;
            const Json o = hookRecurrenceJson(odd, hookRecurrence(odd), true);
            const Json& op = o["themes"].asArray().at(0)["places"];
            V expected = {times == 2 ? "double_speed" : "four_times_speed"};
            if (late) expected.push_back("timing_shifted");
            CHECK(op.size() == 2 && changesOf(op.asArray()[1]) == expected);
            CHECK(validateRecallLabels(odd, o).ok());
        }
    }

    // A rest added inside a return shifts its timing and nothing else. In bar 5 one rest; in bar 9 a rest after the second and the
    // fourth note, so that the same speed and half speed fit equally well: the same speed counts.
    Composition rests = emptySong();
    recordTheme(rests, "THEME", {0, 2, 1, 4, 3});
    for (const int bar : {0, 4, 8}) play(rests, 0, bar, kTheme);
    auto& rested = rests.tracks[0].notes;
    for (const std::size_t i : {8, 9, 12, 13, 14, 14}) rested[i].start += kEighth;
    const Json q = hookRecurrenceJson(rests, hookRecurrence(rests), true);
    const Json& qp = q["themes"].asArray().at(0)["places"];
    CHECK(qp.size() == 3 && qp.asArray()[0]["reference"].asBool());
    for (const std::size_t i : {1, 2}) CHECK(qp.asArray()[i]["recall"].asString() == "transformed" && changesOf(qp.asArray()[i]) == V{"timing_shifted"});
    CHECK(validateRecallLabels(rests, q).ok());

    // Moved along the scale (from E): the change has no number.
    Composition scale = emptySong();
    recordTheme(scale, "THEME", {0, 2, 1, 4, 3});
    play(scale, 0, 0, kTheme);
    play(scale, 0, 4, {64, 67, 65, 71, 69});
    const Json s = hookRecurrenceJson(scale, hookRecurrence(scale), true);
    const Json& sp = s["themes"].asArray().at(0)["places"];
    CHECK(sp.size() == 2 && sp.asArray()[1]["recall"].asString() == "transformed" && changesOf(sp.asArray()[1]) == V{"moved_in_scale"});
    CHECK(sp.asArray()[1]["semitones"].isNull());

    // A hook marked by hand in bar 5, after a place a fourth higher in bar 1: the marked place is the reference and exact,
    // the earlier one is transposed from it, and the return in bar 9 is exact without being the reference.
    Composition later = emptySong();
    play(later, 0, 0, moved(kTheme, 5));
    play(later, 0, 4, kTheme);
    play(later, 0, 8, kTheme);
    CHECK(markHook(later, later.tracks[0].id, 4, 6).ok());
    const Json m = hookRecurrenceJson(later, hookRecurrence(later), true);
    const Json& hook = m["declared_hook"];
    CHECK(hook["source"].asString() == "marked" && hook["places"].size() == 3);
    const auto& mp = hook["places"].asArray();
    CHECK(mp[0]["bar"].asInt() == 1 && !mp[0]["reference"].asBool() && mp[0]["recall"].asString() == "transformed");
    CHECK(changesOf(mp[0]) == V{"transposed"} && mp[0]["semitones"].asInt() == 5);
    CHECK(mp[1]["bar"].asInt() == 5 && mp[1]["reference"].asBool() && mp[1]["recall"].asString() == "exact" && changesOf(mp[1]).empty());
    CHECK(mp[2]["bar"].asInt() == 9 && !mp[2]["reference"].asBool() && mp[2]["recall"].asString() == "exact");
    CHECK(hook["recall_counts"]["exact"].asInt() == 2 && hook["recall_counts"]["transformed"].asInt() == 1);
    CHECK(validateRecallLabels(later, m).ok());

    // A theme of one note is not checkable: no places, no counts. No hook declared: counts 0 and 0.
    Composition none = emptySong();
    recordTheme(none, "ONE", {0});
    play(none, 0, 0, kOther);
    const Json n = hookRecurrenceJson(none, hookRecurrence(none), true);
    CHECK(!n["themes"].asArray().at(0).contains("recall_counts"));
    CHECK(n["declared_hook"]["recall_counts"]["exact"].asInt() == 0 && n["declared_hook"]["recall_counts"]["transformed"].asInt() == 0);
    return 0;
}

int recallPlanted() {
    const Composition c = recallSong();
    const Json good = hookRecurrenceJson(c, hookRecurrence(c), true);
    CHECK(validateRecallLabels(c, good).ok());
    int rejected = 0;
    auto place = [](Json& j, std::size_t i) -> Json& { return j["themes"].mutArray()[0]["places"].mutArray()[i]; };
    Json f1 = good;  // an exact place labelled transformed
    place(f1, 1)["recall"] = Json("transformed");
    if (!validateRecallLabels(c, f1).ok()) ++rejected;
    Json f2 = good;  // a transposed place labelled exact
    place(f2, 2)["recall"] = Json("exact");
    place(f2, 2)["changes"] = Json::array();
    if (!validateRecallLabels(c, f2).ok()) ++rejected;
    Json f3 = good;  // half_speed dropped
    place(f3, 3)["changes"] = Json::array();
    if (!validateRecallLabels(c, f3).ok()) ++rejected;
    Json f4 = good;  // a wrong count
    f4["themes"].mutArray()[0]["recall_counts"]["exact"] = Json(3);
    if (!validateRecallLabels(c, f4).ok()) ++rejected;
    CHECK(rejected == 4);
    gSuffix = " (4 rejected)";
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(hook_recurrence_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac02") rc = tagsRemoved();
    else if (which == "ac03") rc = markedHook();
    else if (which == "ac04") rc = realisedIntervals();
    else if (which == "ac05") rc = declaredHookOnly();
    else if (which == "ac06") rc = untaggedImport();
    else if (which == "recall") rc = recallLabels();  // MG-3047
    else if (which == "recall_planted") rc = recallPlanted();
    else std::fprintf(stderr, "usage: hook_recurrence_check ac02|ac03|ac04|ac05|ac06|recall|recall_planted\n");
    if (rc == 0) std::printf("hook_recurrence_check %s: OK%s\n", which.c_str(), gSuffix.c_str());
    return rc;
}
