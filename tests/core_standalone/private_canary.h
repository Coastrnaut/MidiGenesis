#pragma once
// MG-4303: the canary song of the private tests (original music). Whatever is marked in it holds words and a figure that occur
// nowhere else, so a test only has to look for them in what leaves the program.
#include <string>
#include <vector>

#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/score.h"

namespace private_canary {

inline constexpr const char* kTrackName = "Kanarienvogel 7319";
// Words that a stand-in provider or an assistant must never see.
inline const std::vector<std::string>& words() {
    static const std::vector<std::string> w{"Kanarienvogel", "7319", "Voliere", "zwitschern"};
    return w;
}
inline std::vector<std::string> foundIn(const std::string& text) {
    std::vector<std::string> out;
    for (const auto& w : words())
        if (text.find(w) != std::string::npos) out.push_back(w);
    return out;
}

inline mg::Note note(mg::Composition& c, mg::Tick start, mg::Tick length, int pitch) {
    mg::Note n;
    n.id = c.allocateId();
    n.start = start;
    n.duration = length;
    n.pitch = pitch;
    n.velocity = 90;
    return n;
}

// 24 bars of 4/4: a lead with a line of its own in each bar, a bass, and the canary track. Tracks in this order.
inline mg::Composition song() {
    using namespace mg;
    Composition c;
    c.title = "Morning Yard";
    const Tick q = c.timeMap.ppq();
    const char* names[] = {"Lead", "Bass", kTrackName};
    const TrackRole roles[] = {TrackRole::Lead, TrackRole::Bass, TrackRole::Winds};
    for (int t = 0; t < 3; ++t) {
        Track track;
        track.id = c.allocateId();
        track.name = names[t];
        track.role = roles[t];
        track.channel = t;
        c.tracks.push_back(track);
    }
    for (int bar = 0; bar < 24; ++bar) {
        const Tick at = bar * 4 * q;
        const int step = (bar * 5) % 7;
        c.tracks[0].notes.push_back(note(c, at, q, 60 + step));
        c.tracks[0].notes.push_back(note(c, at + q, q / 2, 64 + step + bar % 3));
        c.tracks[0].notes.push_back(note(c, at + 2 * q, q, 67 - bar % 5));
        c.tracks[1].notes.push_back(note(c, at, 2 * q, 36 + step));
        c.tracks[1].notes.push_back(note(c, at + 2 * q, 2 * q, 36 + (bar % 4) * 2));
        c.tracks[2].notes.push_back(note(c, at + q / 2, q / 4, 84 + bar % 11));
        c.tracks[2].notes.push_back(note(c, at + q, q / 4, 95 - bar % 9));
        c.tracks[2].notes.push_back(note(c, at + 3 * q, q / 3, 88 + bar % 5));
    }
    for (int s = 0; s < 3; ++s) {
        Section sec;
        sec.label = s == 1 ? "Voliere" : s == 0 ? "Verse" : "Chorus";
        sec.startBar = s * 8;
        sec.bars = 8;
        c.sections.push_back(sec);
    }
    return c;
}

inline mg::Tick bar(const mg::Composition& c, int number) { return c.timeMap.barToTick(number - 1); }  // from 1

inline mg::PrivateMark trackMark(const mg::Composition& c, std::size_t index, std::string id = "pm1") {
    mg::PrivateMark m;
    m.id = std::move(id);
    m.kind = mg::PrivateMarkKind::Track;
    m.tracks = {c.tracks[index].id};
    m.at = "2026-12-23T12:00:00Z";
    return m;
}
inline mg::PrivateMark barsMark(const mg::Composition& c, int first, int last, std::vector<mg::StableId> tracks = {}, std::string id = "pm1") {
    mg::PrivateMark m;
    m.id = std::move(id);
    m.kind = mg::PrivateMarkKind::Bars;
    m.tracks = std::move(tracks);
    m.start = bar(c, first);
    m.end = bar(c, last + 1);
    m.at = "2026-12-23T12:00:00Z";
    return m;
}
inline mg::PrivateMark songMark(std::string id = "pm1") {
    mg::PrivateMark m;
    m.id = std::move(id);
    m.at = "2026-12-23T12:00:00Z";
    return m;
}

// The song in the four states of every route test.
inline mg::Composition withParts() {
    auto c = song();
    (void)mg::setPrivateMarks(c, {trackMark(c, 2, "pm1"), barsMark(c, 9, 12, {c.tracks[0].id, c.tracks[1].id}, "pm2"), barsMark(c, 17, 20, {}, "pm3")});
    return c;
}
inline mg::Composition whole() {
    auto c = song();
    (void)mg::setPrivateMarks(c, {songMark()});
    return c;
}
inline mg::Composition unreadable() {
    auto c = song();
    c.metadata[mg::kPrivateMarksKey] = "[{\"id\":\"pm1\",\"kind\":\"tra";
    return c;
}

}  // namespace private_canary
