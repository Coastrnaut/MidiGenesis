// MG-3778 (CAP-0198 AC-5): before a song is shortened, the studio lists the bars and roles that will be removed and keeps
// the chosen peak section. A planted 40-bar song (intro, verse, chorus, verse, chorus, outro; the first chorus is the
// peak) is shortened to 24 bars: the preview lists bars 21-36, the two removed sections and each losing track with its
// role, and the song is byte-identical after the preview. Accepting gives exactly the preview, keeps every note of the
// peak, and is one UndoHistory step. A changed song, a bad peak, no sections, an already short song, an unreachable
// target are refused without change; locked sections never go and never move. Qt-free.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/arrange/shorten.h"
#include "midigenesis/core/project.h"
#include "midigenesis/timeline/hierarchy.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::arrange;

constexpr Tick kBar = 1920;

Composition planted() {
    Composition c;
    const struct { const char* label; const char* type; int start, bars; double energy; } secs[] = {
        {"intro", "intro", 0, 4, 0.3}, {"verse", "verse", 4, 8, 0.5}, {"chorus", "chorus", 12, 8, 0.9},
        {"verse", "verse", 20, 8, 0.5}, {"chorus", "chorus", 28, 8, 0.9}, {"outro", "outro", 36, 4, 0.2}};
    for (const auto& s : secs) {
        Section x;
        x.label = s.label;
        x.type = s.type;
        x.startBar = s.start;
        x.bars = s.bars;
        x.energy = s.energy;
        c.sections.push_back(x);
    }
    const struct { const char* name; TrackRole role; int pitch; } tracks[] = {
        {"Lead", TrackRole::Lead, 72}, {"Bass", TrackRole::Bass, 40}, {"Pad", TrackRole::Pad, 60}};
    for (const auto& t : tracks) {
        Track tr;
        tr.id = c.allocateId();
        tr.name = t.name;
        tr.role = t.role;
        c.tracks.push_back(tr);
    }
    for (int bar = 0; bar < 40; ++bar) {
        c.tracks[0].notes.push_back({c.allocateId(), bar * kBar, 480, 72 + bar % 5, 90});  // one lead note per bar
        c.tracks[1].notes.push_back({c.allocateId(), bar * kBar, 960, 40, 90});            // one bass note per bar
    }
    c.tracks[2].notes.push_back({c.allocateId(), 0, 4 * kBar, 60, 70});  // pad only in the intro: loses nothing at 24
    return c;
}

std::string json(const Composition& c) { return toJson(c).dump(); }

int checkPreviewAndCommit() {
    Composition song = planted();
    const std::string original = json(song);
    CHECK(songLengthBars(song) == 40);
    CHECK(defaultPeak(song) && *defaultPeak(song) == 2);  // first of the two 0.9 choruses
    auto p = previewShorten(song, ShortenRequest{24, std::nullopt});
    if (!p.ok()) std::fprintf(stderr, "%s: %s\n", p.error().code.c_str(), p.error().message.c_str());
    CHECK(p.ok());
    CHECK(json(song) == original);  // the list comes first: nothing removed yet
    const ShortenPreview& v = p.value();
    CHECK(v.barsBefore == 40 && v.barsAfter == 24);
    CHECK(v.removedBars.size() == 1 && v.removedBars[0] == (BarSpan{21, 36}));
    CHECK(v.removedSections.size() == 2);
    CHECK(v.removedSections[0] == (RemovedSection{"verse", {21, 28}}));
    CHECK(v.removedSections[1] == (RemovedSection{"chorus", {29, 36}}));
    CHECK(v.trackLosses.size() == 2);  // the pad loses nothing and is not listed
    CHECK(v.trackLosses[0].name == "Lead" && v.trackLosses[0].role == "lead" && v.trackLosses[0].notes == 16);
    CHECK(v.trackLosses[1].name == "Bass" && v.trackLosses[1].role == "bass" && v.trackLosses[1].notes == 16);
    const std::string text = v.text();
    std::printf("%s", text.c_str());
    CHECK(text.find("Shorten from 40 to 24 bars (peak: chorus, bars 13-20).") != std::string::npos);
    CHECK(text.find("Removed bars: 21-36.") != std::string::npos);
    CHECK(text.find("Removed sections: verse (bars 21-28), chorus (bars 29-36).") != std::string::npos);
    CHECK(text.find("Notes removed: Lead (lead): 16, Bass (bass): 16.") != std::string::npos);

    // Accept: exactly the preview, the peak kept, one undo step.
    UndoHistory h;
    h.push(song, "before");
    CHECK(commitShorten(song, ShortenRequest{24, std::nullopt}, v.baseFingerprint).ok());
    h.push(song, v.label());
    CHECK(json(song) == json(v.result));
    CHECK(songLengthBars(song) == 24);
    bool peakFound = false;
    for (const auto& s : song.sections)
        if (s.label == "chorus" && s.startBar == 12 && s.bars == 8) peakFound = true;
    CHECK(peakFound);
    int peakNotes = 0;
    for (const auto& n : song.tracks[0].notes)
        if (n.start >= 12 * kBar && n.start < 20 * kBar) {
            CHECK(n.pitch == 72 + int(n.start / kBar) % 5);  // the same notes, same place
            ++peakNotes;
        }
    CHECK(peakNotes == 8);
    const Composition* u = h.undo();
    CHECK(u && json(*u) == original);  // one undo restores the song
    CHECK(!h.canUndo());

    // A changed song refuses the old preview.
    Composition changed = planted();
    changed.tracks[0].notes[0].velocity = 50;
    const std::string before = json(changed);
    auto st = commitShorten(changed, ShortenRequest{24, std::nullopt}, v.baseFingerprint);
    CHECK(!st.ok() && st.error().code == "shorten.stale_preview" && json(changed) == before);
    return 0;
}

int refused(const Composition& song, ShortenRequest r, const char* code) {
    const std::string before = json(song);
    auto p = previewShorten(song, r);
    if (p.ok() || p.error().code != code) {
        std::fprintf(stderr, "expected %s, got %s\n", code, p.ok() ? "ok" : p.error().code.c_str());
        return 1;
    }
    CHECK(json(song) == before);
    return 0;
}

int checkRefusals() {
    const Composition song = planted();
    if (refused(song, {24, std::size_t(9)}, "shorten.bad_peak")) return 1;
    if (refused(song, {0, std::nullopt}, "shorten.bad_target")) return 1;
    if (refused(song, {40, std::nullopt}, "shorten.already_short")) return 1;
    if (refused(song, {7, std::nullopt}, "shorten.cannot_reach")) return 1;  // the peak alone is 8 bars
    Composition none = song;
    none.sections.clear();
    if (refused(none, {24, std::nullopt}, "shorten.no_sections")) return 1;
    auto msg = previewShorten(song, {7, std::nullopt});
    CHECK(msg.error().message.find("8 bars") != std::string::npos);  // names the shortest length that keeps the peak

    // Locked sections never go and never move: with the second verse locked, only the sections after it can go.
    Composition locked = song;
    locked.sections[3].locked = true;
    if (refused(locked, {24, std::nullopt}, "shorten.cannot_reach")) return 1;  // 40 - 8 - 4 = 28 at best
    auto p = previewShorten(locked, {28, std::nullopt});
    CHECK(p.ok());
    CHECK(p.value().removedSections.size() == 2);
    CHECK(p.value().removedSections[0] == (RemovedSection{"chorus", {29, 36}}));
    CHECK(p.value().removedSections[1] == (RemovedSection{"outro", {37, 40}}));
    CHECK(p.value().removedBars.size() == 1 && p.value().removedBars[0] == (BarSpan{29, 40}));
    // With every section but the peak locked, the target cannot be reached.
    Composition all = song;
    for (std::size_t i = 0; i < all.sections.size(); ++i) all.sections[i].locked = i != 2;
    if (refused(all, {24, std::nullopt}, "shorten.cannot_reach")) return 1;
    // A chosen peak (the last chorus) is kept instead of the first.
    auto q = previewShorten(song, {24, std::size_t(4)});
    CHECK(q.ok());
    for (const auto& s : q.value().removedSections) CHECK(!(s.label == "chorus" && s.bars.first == 29));
    return 0;
}

}  // namespace

MG_TEST_MAIN(arrange_shorten_check) {
    if (int r = checkPreviewAndCommit(); r != 0) return r;
    if (int r = checkRefusals(); r != 0) return r;
    std::printf("arrange_shorten_check: OK\n");
    return 0;
}
