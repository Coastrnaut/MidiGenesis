// MG-1480: theme search across transforms and roles (analysis::searchTheme). On a planted song the search finds the
// theme transposed in the lead, inverted in the strings and re-rhythmed in the bass, names each track's role, and finds
// nothing in an unrelated pad line; the MG-680 detector alone (top voice only) finds none of the strings or bass
// statements. Offline, Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/analysis/development_detector.h"
#include "midigenesis/analysis/theme_search.h"

using namespace mg;

#define TS_CHECK(x) do { if (!(x)) { std::printf("theme_search_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {

constexpr Tick kBar = 1920;

Note nt(Tick start, Tick duration, int pitch) {
    Note n;
    n.start = start;
    n.duration = duration;
    n.pitch = pitch;
    return n;
}

Track track(StableId id, const char* name, TrackRole role, std::vector<Note> notes) {
    Track t;
    t.id = id;
    t.name = name;
    t.role = role;
    t.notes = std::move(notes);
    return t;
}

std::vector<Note> line(Tick start, const std::vector<int>& pitches, const std::vector<Tick>& durations) {
    std::vector<Note> out;
    Tick t = start;
    for (std::size_t i = 0; i < pitches.size(); ++i) {
        out.push_back(nt(t, durations[i], pitches[i]));
        t += durations[i];
    }
    return out;
}

const analysis::ThemeSearchHit* find(const analysis::ThemeSearchReport& r, const std::string& trackName, const std::string& family) {
    for (const auto& h : r.hits)
        if (h.track == trackName && h.family == family) return &h;
    return nullptr;
}

void dump(const analysis::ThemeSearchReport& r) {
    for (const auto& h : r.hits)
        std::printf("  hit %s/%s %s %s %s start=%lld semis=%d source=%d\n", h.track.c_str(), h.voice.c_str(), h.role.c_str(), h.family.c_str(),
                    h.type.c_str(), static_cast<long long>(h.startTick), h.semitones, h.source ? 1 : 0);
}

}  // namespace

MG_TEST_MAIN(theme_search_check) {
    const std::vector<Tick> q(5, 480);
    const std::vector<int> theme = {60, 64, 67, 65, 62};
    Composition song;
    std::vector<Note> leadNotes = line(0, theme, q);
    for (const Note& n : line(2 * kBar, {65, 69, 72, 70, 67}, q)) leadNotes.push_back(n);  // transposed +5
    song.tracks.push_back(track(1, "Lead", TrackRole::Lead, leadNotes));
    song.tracks.push_back(track(2, "Strings", TrackRole::Strings, line(4 * kBar, {60, 56, 53, 55, 58}, q)));  // inverted
    song.tracks.push_back(track(3, "Bass", TrackRole::Bass, line(6 * kBar, {36, 40, 43, 41, 38}, {720, 240, 960, 480, 480})));  // re-rhythmed
    song.tracks.push_back(track(4, "Pad", TrackRole::Pad, line(8 * kBar, {48, 49, 54}, {1920, 1920, 1920})));  // unrelated

    const std::vector<Note> motif(leadNotes.begin(), leadNotes.begin() + 5);
    auto r = analysis::searchTheme(song, motif);
    TS_CHECK(r.ok());
    const auto& rep = r.value();
    dump(rep);
    TS_CHECK(rep.themeNotes == 5 && rep.themeStart == 0);

    bool source = false, leadTransposed = false;
    for (const auto& h : rep.hits) {
        if (h.source) source = source || (h.family == "direct" && h.startTick == 0 && h.track == "Lead");
        if (h.track == "Lead" && h.family == "direct" && h.type == "transposed" && h.startTick == 2 * kBar && h.semitones == 5 && h.role == "lead")
            leadTransposed = true;
        TS_CHECK(!(h.family == "inverted" && h.source));  // FR-004
        TS_CHECK(h.track != "Pad");                       // the unrelated line
    }
    TS_CHECK(source);
    TS_CHECK(leadTransposed);
    const auto* inv = find(rep, "Strings", "inverted");
    TS_CHECK(inv && inv->type == "inverted" && inv->role == "strings" && inv->startTick == 4 * kBar);
    const analysis::ThemeSearchHit* bass = nullptr;
    for (const auto& h : rep.hits)
        if (h.track == "Bass" && h.startTick == 6 * kBar) bass = &h;
    TS_CHECK(bass && bass->role == "bass" && bass->family == "direct");
    TS_CHECK(bass->type == "re_rhythmed" || bass->type == "varied" || bass->type == "fragmented");

    // Ordering (FR-005).
    for (std::size_t i = 1; i < rep.hits.size(); ++i) TS_CHECK(rep.hits[i - 1].startTick <= rep.hits[i].startTick);

    // The MG-680 detector alone searches the top voice only: no strings or bass statement (the fail case).
    {
        auto d = analysis::detectDevelopments(song, motif);
        TS_CHECK(d.ok());
        for (const auto& o : d.value().occurrences) TS_CHECK(o.track != "Strings" && o.track != "Bass");
    }

    // Deterministic report (SC-003).
    {
        auto again = analysis::searchTheme(song, motif);
        TS_CHECK(again.ok());
        const std::string a = analysis::themeSearchReportJson(rep).dump(1), b = analysis::themeSearchReportJson(again.value()).dump(1);
        TS_CHECK(a == b);
        TS_CHECK(a.find("midigenesis.theme_search_report.v1") != std::string::npos);
    }

    // A theme equal to its own inversion: every inverted hit duplicates a direct one and is dropped (FR-003).
    {
        Composition flat;
        std::vector<Note> notes = line(0, {60, 60, 60}, {480, 480, 480});
        for (const Note& n : line(2 * kBar, {65, 65, 65}, {480, 480, 480})) notes.push_back(n);
        flat.tracks.push_back(track(1, "Lead", TrackRole::Lead, notes));
        auto f = analysis::searchTheme(flat, std::vector<Note>(notes.begin(), notes.begin() + 3));
        TS_CHECK(f.ok());
        bool directLater = false;
        for (const auto& h : f.value().hits) {
            TS_CHECK(h.family == "direct");
            directLater = directLater || h.startTick == 2 * kBar;
        }
        TS_CHECK(directLater);
    }
    // The inversion helper keeps onsets and moves out-of-range pitches by octaves.
    {
        const auto inverted = analysis::invertTheme(line(0, {10, 120, 5}, {480, 480, 480}));
        TS_CHECK(inverted.size() == 3 && inverted[0].start == 0 && inverted[1].start == 480);
        for (const auto& n : inverted) TS_CHECK(n.pitch >= 0 && n.pitch <= 127);
        TS_CHECK(inverted[1].pitch - inverted[0].pitch == -110);
    }
    // A theme of two notes is refused as MG-680 refuses it.
    {
        auto bad = analysis::searchTheme(song, std::vector<Note>(leadNotes.begin(), leadNotes.begin() + 2));
        TS_CHECK(!bad.ok() && bad.error().code == "development.bad_motif");
    }
    std::printf("theme_search_check: OK\n");
    return 0;
}
