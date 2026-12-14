#pragma once
// MG-746 test fixtures: frozen plan item 004 songs and helpers that copy a bar range of one song into another song on new
// tracks, as a transposed, re-rhythmed or re-voiced copy of one track, or as an unchanged transplant of every pitched
// track. The kinds carry the plan item 018 transform names (transpose, re_rhythm, inner_voice) plus "transplant"; plan item 018's
// own planting works inside one song, so the cross-song copies are made here.
#include <algorithm>
#include <string>
#include <vector>

#include "../album_motif/album_motif_fixture.h"
#include "midigenesis/core/score.h"

namespace dupfix {

using motiffix::compileSong;

enum class CopyKind { Transpose, ReRhythm, InnerVoice, Transplant };

inline const char* copyKindName(CopyKind k) {
    switch (k) {
        case CopyKind::Transpose: return "transpose";
        case CopyKind::ReRhythm: return "re_rhythm";
        case CopyKind::InnerVoice: return "inner_voice";
        case CopyKind::Transplant: return "transplant";
    }
    return "?";
}

inline bool pitched(const mg::Track& t) {
    return t.role != mg::TrackRole::Drums && t.role != mg::TrackRole::Percussion && t.channel != mg::kPercussionChannel;
}

inline mg::Track& newTrack(mg::Composition& c, const std::string& name, const mg::Track* like) {
    mg::Track t;
    t.name = name;
    t.role = like ? like->role : mg::TrackRole::Lead;
    t.channel = 5;
    mg::StableId maxId = 0;
    for (const auto& x : c.tracks) maxId = std::max(maxId, x.id);
    t.id = maxId + 1;
    c.tracks.push_back(t);
    return c.tracks.back();
}

// Notes of `t` with onset in bars [fromBar, fromBar + bars) (1-based), ticks relative to the range start.
inline std::vector<mg::Note> notesIn(const mg::Composition& c, const mg::Track& t, int fromBar, int bars) {
    const mg::Tick a = c.timeMap.barToTick(fromBar - 1), b = c.timeMap.barToTick(fromBar - 1 + bars);
    std::vector<mg::Note> out;
    for (auto n : t.notes)
        if (n.start >= a && n.start < b) {
            n.start -= a;
            out.push_back(n);
        }
    std::sort(out.begin(), out.end(), [](const mg::Note& x, const mg::Note& y) {
        return x.start != y.start ? x.start < y.start : x.pitch < y.pitch;
    });
    return out;
}

// Copies bars [fromBar, fromBar + bars) of `src` into `dst` at 1-based bar `toBar`. Transplant copies every pitched
// track (new tracks "copy_<name>"); the other kinds copy only `trackName` onto one new track "copy".
inline void copySpan(const mg::Composition& src, const std::string& trackName, int fromBar, int bars, mg::Composition& dst,
                     int toBar, CopyKind kind, int semitones = 3) {
    const mg::Tick at = dst.timeMap.barToTick(toBar - 1);
    if (kind == CopyKind::Transplant) {
        std::vector<std::pair<std::string, std::vector<mg::Note>>> parts;
        for (const auto& t : src.tracks)
            if (pitched(t)) parts.push_back({t.name, notesIn(src, t, fromBar, bars)});
        for (const auto& [name, notes] : parts) {
            if (notes.empty()) continue;
            const mg::Track* like = nullptr;
            for (const auto& t : src.tracks)
                if (t.name == name) like = &t;
            mg::Track& t = newTrack(dst, "copy_" + name, like);
            for (auto n : notes) {
                n.start += at;
                t.notes.push_back(n);
            }
        }
        return;
    }
    const mg::Track* from = nullptr;
    for (const auto& t : src.tracks)
        if (t.name == trackName) from = &t;
    if (!from) return;
    std::vector<mg::Note> notes = notesIn(src, *from, fromBar, bars);
    if (kind == CopyKind::Transpose)
        for (auto& n : notes) n.pitch += semitones;
    if (kind == CopyKind::ReRhythm && !notes.empty()) {
        // Durations rotated by one place and onsets re-spaced back to back: same pitch order, new rhythm.
        std::vector<mg::Tick> d;
        for (const auto& n : notes) d.push_back(n.duration);
        std::rotate(d.begin(), d.begin() + 1, d.end());
        mg::Tick t = notes.front().start;
        for (std::size_t i = 0; i < notes.size(); ++i) {
            notes[i].start = t;
            notes[i].duration = d[i];
            t += d[i];
        }
    }
    std::vector<mg::Note> out = notes;
    if (kind == CopyKind::InnerVoice)
        for (const auto& n : notes) {  // a fixed upper note sounding with every copied note: the copy is not the top line
            mg::Note hi = n;
            hi.pitch = 96;
            out.push_back(hi);
        }
    mg::Track& t = newTrack(dst, "copy", from);
    for (auto n : out) {
        n.start += at;
        t.notes.push_back(n);
    }
}

}  // namespace dupfix
