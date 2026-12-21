// MG-3831: theme and hook recurrence read from the notes. One case per acceptance point (argument):
//   ac02  every tag removed, the theme still counts in three of four sections; a tag on another figure counts nothing
//   ac03  the hook marked by hand is what the hook values measure; removed, the first report is back; bad marks refused
//   ac04  a return moved by a fourth or moved along the scale counts like one in place
//   ac05  only the declared hook is counted, not a figure that repeats more often
//   ac06  an untagged MIDI import with a returning figure is "repeated", the control is "not_repeated"
// Planted failures (specs/3831-mg-3831-theme-recurrence-from-notes/quickstart.md) put each old behaviour back.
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

}  // namespace

MG_TEST_MAIN_ARGS(hook_recurrence_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac02") rc = tagsRemoved();
    else if (which == "ac03") rc = markedHook();
    else if (which == "ac04") rc = realisedIntervals();
    else if (which == "ac05") rc = declaredHookOnly();
    else if (which == "ac06") rc = untaggedImport();
    else std::fprintf(stderr, "usage: hook_recurrence_check ac02|ac03|ac04|ac05|ac06\n");
    if (rc == 0) std::printf("hook_recurrence_check %s: OK\n", which.c_str());
    return rc;
}
