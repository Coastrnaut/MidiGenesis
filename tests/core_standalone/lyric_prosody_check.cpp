// MG-1613 backlog.cap_0223.ac06_lyric_prosody_from_brief: the syllable split and stress marks come from the brief; a
// lyric gets exactly one note per syllable, every stressed syllable on a strong beat and no unstressed one there, each
// line in a new bar, no overlaps (4/4, 3/4, 6/8, 12/8); a song composed from a brief with a lyric holds the placement in
// its lead track and is otherwise the song without it; no marks means no stress (reported); refusals; a brief or request
// without a lyric keeps its bytes; the lyric round-trips through the brief record and the song package. Qt-free.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/composer/brief.h"
#include "midigenesis/export/package.h"
#include "midigenesis/generators/lyric_prosody.h"
#include "midigenesis/generators/song.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::gen;

const char* kLyric = "'ev-ery 'night I 'dream of 'you / and 'all the 'things we 'do";

std::vector<bool> stresses(const Lyric& l) {
    std::vector<bool> s;
    for (const auto& line : l.lines)
        for (const auto& syl : line.syllables) s.push_back(syl.stressed);
    return s;
}

// A silent song of `bars` bars in num/den (a section spans it).
Composition empty(int num, int den, int bars) {
    Composition c;
    c.timeMap.setMeter(0, num, den);
    Section s;
    s.label = "Verse 1";
    s.type = "verse";
    s.startBar = 0;
    s.bars = bars;
    c.sections.push_back(s);
    return c;
}

int checkPlacement(const Lyric& lyric, int num, int den) {
    const Composition song = empty(num, den, 16);
    const LyricPlacement p = placeLyric(lyric, song, 1, {});
    const auto st = stresses(lyric);
    CHECK(p.notes.size() == lyric.syllableCount() && p.set == p.notes.size() && p.leftOut == 0);
    const Tick slot = song.timeMap.ppq() / 2;
    std::size_t firstOfLine = 0;
    for (std::size_t li = 0; li < lyric.lines.size(); ++li) {
        const std::size_t n = lyric.lines[li].syllables.size();
        if (li > 0)  // each line starts in a new bar
            CHECK(song.timeMap.tickToBar(p.notes[firstOfLine].start).bar > song.timeMap.tickToBar(p.notes[firstOfLine - 1].start).bar);
        firstOfLine += n;
    }
    CHECK(song.timeMap.tickToBar(p.notes.front().start).bar == 1);
    for (std::size_t i = 0; i < p.notes.size(); ++i) {
        const Note& note = p.notes[i];
        CHECK(p.syllable[i] == i);
        const BarPosition pos = song.timeMap.tickToBar(note.start);
        CHECK(pos.tickInBar % slot == 0);
        const bool strong = lyricStrongSlot(num, den, static_cast<int>(pos.tickInBar / slot));
        CHECK(strong == st[i]);  // stressed on strong slots, unstressed never there
        CHECK(note.duration > 0);
        if (i + 1 < p.notes.size()) CHECK(note.end() <= p.notes[i + 1].start);  // no overlaps
        CHECK(note.velocity == (st[i] ? kStressedVelocity : kUnstressedVelocity));
    }
    return 0;
}

int checkParse() {
    auto l = parseLyric(kLyric);
    CHECK(l.ok());
    CHECK(l->lines.size() == 2 && l->syllableCount() == 13);
    CHECK((stresses(l.value()) == std::vector<bool>{true, false, true, false, true, false, true, false, true, false, true, false, true}));
    CHECK(l->lines[0].syllables[1].text == "ery" && l->lines[1].syllables[3].text == "things");
    auto d = parseLyric("I don't 'know\n\n'why");
    CHECK(d.ok() && d->lines.size() == 2 && d->lines[0].syllables[1].text == "don't" && !d->lines[0].syllables[1].stressed);
    CHECK(CODE(parseLyric(""), "composer.brief.lyrics"));
    CHECK(CODE(parseLyric(" / "), "composer.brief.lyrics"));
    CHECK(CODE(parseLyric("a--b"), "composer.brief.lyrics"));
    CHECK(CODE(parseLyric("word-"), "composer.brief.lyrics"));
    CHECK(CODE(parseLyric("' no"), "composer.brief.lyrics"));
    CHECK(CODE(parseLyric("a\x01" "b"), "composer.brief.lyrics"));
    CHECK(CODE(parseLyric(std::string(4097, 'a')), "composer.brief.lyrics"));
    std::string many;
    for (int i = 0; i < 513; ++i) many += "la ";
    CHECK(CODE(parseLyric(many), "composer.brief.lyrics"));
    CHECK(lyricStrongSlot(4, 4, 0) && lyricStrongSlot(4, 4, 4) && !lyricStrongSlot(4, 4, 2));
    CHECK(lyricStrongSlot(3, 4, 0) && !lyricStrongSlot(3, 4, 2) && !lyricStrongSlot(3, 4, 4));
    CHECK(lyricStrongSlot(6, 8, 3) && !lyricStrongSlot(6, 8, 2) && lyricStrongSlot(12, 8, 6) && !lyricStrongSlot(12, 8, 3));
    return 0;
}

int checkMetres() {
    auto l = parseLyric(kLyric).take();
    for (auto [n, d] : {std::pair{4, 4}, std::pair{3, 4}, std::pair{6, 8}, std::pair{12, 8}})
        if (int r = checkPlacement(l, n, d)) return r;
    // No marks: every syllable unstressed, none on a strong slot.
    auto plain = parseLyric("ev-ery night I dream / of you").take();
    CHECK(!plain.anyStress());
    if (int r = checkPlacement(plain, 4, 4)) return r;
    // Too long for the song: left out and counted, never cut silently.
    std::string longText;
    for (int i = 0; i < 100; ++i) longText += "'la la ";
    auto lots = parseLyric(longText).take();
    const LyricPlacement p = placeLyric(lots, empty(4, 4, 4), 0, {});
    CHECK(p.set > 0 && p.leftOut > 0 && p.set + p.leftOut == 200 && p.notes.size() == p.set);
    // Pitches: the lead note sounding at the onset is kept.
    Note held;
    held.start = 0;
    held.duration = 1920 * 8;
    held.pitch = 71;
    const LyricPlacement kept = placeLyric(l, empty(4, 4, 8), 0, {held});
    for (const auto& n : kept.notes) CHECK(n.pitch == 71);
    return 0;
}

using Key = std::tuple<Tick, int, Tick, int>;
std::vector<Key> keys(const std::vector<Note>& v) {
    std::vector<Key> k;
    for (const auto& n : v) k.emplace_back(n.start, n.pitch, n.duration, n.velocity);
    std::sort(k.begin(), k.end());
    return k;
}

int checkCompose() {
    composer::SongBrief b;
    b.prompt = "a synthwave song about the night";
    b.genre = "synthwave";
    b.lyrics = kLyric;
    auto req = composer::requestFromBrief(b, 7);
    CHECK(req.ok());
    CHECK(req->lyrics == kLyric);
    ComposeReport rep;
    auto song = composeSong(req.value(), &rep);
    CHECK(song.ok());
    gen::ComposeRequest plainReq = req.value();
    plainReq.lyrics.clear();
    auto plain = composeSong(plainReq);
    CHECK(plain.ok());
    // Placement computed independently on the song without the lyric.
    const Track* plainLead = plain->findTrackByRole(TrackRole::Lead);
    const Track* lead = song->findTrackByRole(TrackRole::Lead);
    CHECK(plainLead && lead);
    int startBar = 0;
    for (const auto& s : plain->sections)
        if (s.type == "verse") { startBar = s.startBar; break; }
    const LyricPlacement want = placeLyric(parseLyric(kLyric).take(), plain.value(), startBar, plainLead->notes);
    CHECK(want.notes.size() == 13 && want.leftOut == 0);
    const Tick from = want.notes.front().start, to = want.notes.back().end();
    std::vector<Note> span;
    for (const auto& n : lead->notes)
        if (n.start >= from && n.start < to) span.push_back(n);
    CHECK(span.size() == 13);  // exactly one note per syllable in the lyric's span
    CHECK(keys(span) == keys(want.notes));
    for (const auto& n : lead->notes)  // no lead note sounds under the lyric
        if (n.start < from) CHECK(n.end() <= from);
    // Every other track is the song without the lyric.
    CHECK(song->tracks.size() == plain->tracks.size());
    for (std::size_t i = 0; i < song->tracks.size(); ++i)
        if (song->tracks[i].role != TrackRole::Lead) {
            CHECK(keys(song->tracks[i].notes) == keys(plain->tracks[i].notes));
        }
    bool reported = false;
    for (const auto& n : rep.notes) reported = reported || n.find("lyric: 13 syllables set") == 0;
    CHECK(reported);
    // Deterministic.
    auto again = composeSong(req.value());
    CHECK(again.ok() && toJson(again.value()).dump() == toJson(song.value()).dump());
    // No marks: reported.
    composer::SongBrief unmarked = b;
    unmarked.lyrics = "ev-ery night";
    ComposeReport rep2;
    CHECK(composeSong(composer::requestFromBrief(unmarked, 7).take(), &rep2).ok());
    bool noStress = false;
    for (const auto& n : rep2.notes) noStress = noStress || n.find("no stress marks") != std::string::npos;
    CHECK(noStress);
    // A request without a lyric composes the song exactly as before (the plain route above is that route).
    composer::SongBrief none = b;
    none.lyrics.reset();
    auto noneReq = composer::requestFromBrief(none, 7);
    CHECK(noneReq.ok() && noneReq->lyrics.empty());
    CHECK(toJson(composeSong(noneReq.value()).take()).dump() == toJson(plain.value()).dump());
    // No lead track: composed, and reported.
    gen::ComposeRequest noLead = req.value();
    noLead.roles = {TrackRole::Bass, TrackRole::Drums};
    noLead.strategyOverride.clear();
    ComposeReport rep3;
    auto nl = composeSong(noLead, &rep3);
    if (nl.ok()) {
        bool said = false;
        for (const auto& n : rep3.notes) said = said || n == "lyric not set: no lead track";
        CHECK(said);
    }
    return 0;
}

int checkRecords() {
    composer::SongBrief b;
    b.prompt = "night song";
    const std::string without = composer::canonicalBriefText(b);
    CHECK(without.find("lyrics") == std::string::npos);  // a brief without a lyric keeps its bytes
    b.lyrics = kLyric;
    auto back = composer::parseBrief(composer::canonicalBriefText(b));
    CHECK(back.ok() && back.value() == b);
    b.lyrics = "a--b";
    CHECK(CODE(composer::validateBrief(b), "composer.brief.lyrics"));
    CHECK(CODE(composer::requestFromBrief(b, 1), "composer.brief.lyrics"));
    // Song package request: written only when set, read back.
    gen::ComposeRequest r;
    CHECK(!exporter::requestToJson(r).contains("lyrics"));
    r.lyrics = kLyric;
    CHECK(exporter::requestFromJson(exporter::requestToJson(r)).lyrics == kLyric);
    CHECK(exporter::requestFromJson(exporter::requestToJson(gen::ComposeRequest{})).lyrics.empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN(lyric_prosody_check) {
    if (int r = checkParse()) return r;
    if (int r = checkMetres()) return r;
    if (int r = checkCompose()) return r;
    if (int r = checkRecords()) return r;
    std::printf("lyric_prosody_check: OK\n");
    return 0;
}
