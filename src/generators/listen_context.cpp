// MG-3560 listening steps of selective regeneration. See listen_context.h.
#include "midigenesis/generators/listen_context.h"

#include <algorithm>

namespace mg::edit {

namespace {

bool clashesAt(int pitch, Tick start, Tick end, const std::vector<const Track*>& listened) {
    for (const Track* t : listened)
        for (const auto& n : t->notes) {
            if (n.start < end && n.end() > start && isClash(pitch, n.pitch)) return true;
        }
    return false;
}

bool drumLike(const Track& t) { return t.role == TrackRole::Drums || t.role == TrackRole::Percussion; }

}  // namespace

bool isClash(int pitchA, int pitchB) {
    const int d = ((pitchA - pitchB) % 12 + 12) % 12;
    return d == 1 || d == 11;
}

std::vector<const Track*> listenedTracks(const Composition& song, StableId track) {
    std::vector<const Track*> out;
    for (const auto& t : song.tracks)
        if (t.id != track && !drumLike(t) && !t.muted) out.push_back(&t);
    return out;
}

int countClashes(const std::vector<Note>& notes, const std::vector<const Track*>& listened) {
    int n = 0;
    for (const auto& x : notes)
        if (clashesAt(x.pitch, x.start, x.end(), listened)) ++n;
    return n;
}

ListenApplication fitToOtherTracks(std::vector<Note>& fresh, const std::vector<const Track*>& listened, int low, int high,
                                   const std::vector<bool>& keep) {
    ListenApplication app;
    std::vector<Note> out;
    out.reserve(fresh.size());
    for (std::size_t i = 0; i < fresh.size(); ++i) {
        Note n = fresh[i];
        if ((i < keep.size() && keep[i]) || !clashesAt(n.pitch, n.start, n.end(), listened)) {
            out.push_back(n);
            continue;
        }
        bool found = false;
        for (int d = 1; d <= 6 && !found; ++d)
            for (const int p : {n.pitch - d, n.pitch + d})
                if (p >= low && p <= high && p >= 0 && p <= 127 && !clashesAt(p, n.start, n.end(), listened)) {
                    n.pitch = p;
                    found = true;
                    break;
                }
        if (found) {
            ++app.moved;
            out.push_back(n);
        } else {
            ++app.leftOut;
        }
    }
    fresh = std::move(out);
    return app;
}

std::vector<Note> songMotif(const Composition& song, StableId track) {
    const Track* t = nullptr;
    for (const auto& x : song.tracks)
        if (x.id == track) t = &x;
    if (!t || t->notes.empty()) return {};
    const int bars = std::max(1, song.totalBars());
    for (int bar = 0; bar < bars; ++bar) {
        const Tick a = song.timeMap.barToTick(bar), b = song.timeMap.barToTick(bar + 1);
        std::vector<Note> in;
        for (const auto& n : t->notes)
            if (n.start >= a && n.start < b) in.push_back(n);
        if (in.size() >= 2) {
            std::stable_sort(in.begin(), in.end(), [](const Note& x, const Note& y) { return x.start < y.start; });
            for (auto& n : in) n.duration = std::min(n.duration, b - n.start);  // the motif is that bar
            return in;
        }
    }
    return {};
}

SongMotifApplication placeSongMotif(std::vector<Note>& fresh, std::vector<bool>& placedMask, const std::vector<Note>& motif,
                                    const Composition& song, Tick begin, Tick end, int low, int high,
                                    const std::vector<const Track*>& listened) {
    SongMotifApplication app;
    placedMask.assign(fresh.size(), false);
    if (motif.size() < 2 || end <= begin) return app;
    std::vector<Tick> starts;
    for (const auto& s : song.sections) {
        const Tick t = song.timeMap.barToTick(s.startBar);
        if (t >= begin && t < end) starts.push_back(t);
    }
    if (song.sections.empty()) {
        const int first = song.timeMap.tickToBar(begin).bar;
        for (int bar = first;; bar += 4) {
            const Tick t = song.timeMap.barToTick(bar);
            if (t >= end) break;
            if (t >= begin) starts.push_back(t);
        }
    }
    std::stable_sort(starts.begin(), starts.end());
    starts.erase(std::unique(starts.begin(), starts.end()), starts.end());
    app.starts = starts;
    const Tick origin = motif.front().start;
    const int shifts[] = {0, -1, 1, -2, 2, -3, 3, -4, 4, -5, 5, -6, 6, -7, 7, -8, 8, -9, 9, -10, 10, -11, 11};
    std::vector<Note> notes = fresh;
    std::vector<bool> mask(fresh.size(), false);
    for (std::size_t k = 0; k < starts.size(); ++k) {
        const Tick s = starts[k], stop = k + 1 < starts.size() ? std::min(end, starts[k + 1]) : end;
        std::vector<Note> statement;
        for (const auto& m : motif) {
            Note n = m;
            n.start = s + (m.start - origin);
            if (n.start >= stop) continue;
            n.duration = std::min(n.duration, stop - n.start);
            n.motifId.clear();
            n.releaseVelocity = 0;
            statement.push_back(n);
        }
        if (statement.size() < 2) {
            ++app.leftOut;
            continue;
        }
        bool placed = false;
        for (const int sh : shifts) {
            bool fits = true;
            for (const auto& n : statement) {
                const int p = n.pitch + sh;
                if (p < low || p > high || p < 0 || p > 127 || clashesAt(p, n.start, n.end(), listened)) {
                    fits = false;
                    break;
                }
            }
            if (!fits) continue;
            const Tick spanEnd = std::max_element(statement.begin(), statement.end(), [](const Note& a, const Note& b) { return a.end() < b.end(); })->end();
            std::vector<Note> kept;
            std::vector<bool> keptMask;
            for (std::size_t i = 0; i < notes.size(); ++i)
                if (mask[i] || notes[i].start < s || notes[i].start >= spanEnd) {
                    kept.push_back(notes[i]);
                    keptMask.push_back(mask[i]);
                }
            for (auto n : statement) {
                n.pitch += sh;
                kept.push_back(n);
                keptMask.push_back(true);
            }
            notes = std::move(kept);
            mask = std::move(keptMask);
            placed = true;
            break;
        }
        if (placed) ++app.placed;
        else ++app.leftOut;
    }
    fresh = std::move(notes);
    placedMask = std::move(mask);
    return app;
}

}  // namespace mg::edit
