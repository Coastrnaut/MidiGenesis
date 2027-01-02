// MG-4303, MG-4340: private marks follow their music from one version of a song to the next. Qt-free.
//
// Notes keep their numbers when an editor moves them, so a marked range is where its notes are now. Notes that are new and
// repeat marked music (the same steps and rhythm, also at another pitch) are a copy and get a mark. In doubt a part is marked:
// a mark too many can be removed, a mark too few can't be taken back.
#include <algorithm>
#include <map>
#include <optional>
#include <set>
#include <tuple>

#include "midigenesis/core/private_marks.h"
#include "midigenesis/core/region_locks.h"

namespace mg {

namespace {

struct PlacedNote {
    const Note* note = nullptr;
    StableId track = 0;
};

using NotesById = std::map<StableId, PlacedNote>;

NotesById notesById(const Composition& c) {
    NotesById out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id != 0) out.emplace(n.id, PlacedNote{&n, t.id});
    return out;
}

Tick soundEnd(const Note& n) { return n.start + std::max<Tick>(n.duration, 1); }
bool inRange(const Note& n, Tick start, Tick end) { return n.start < end && soundEnd(n) > start; }

const Track* trackById(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

bool sharesNotes(const Track& a, const Track& b) {
    if (a.notes.empty() && b.notes.empty()) return true;
    std::set<std::tuple<Tick, int>> places;
    for (const auto& n : a.notes) places.insert({n.start, n.pitch});
    std::set<StableId> ids;
    for (const auto& n : a.notes) ids.insert(n.id);
    return std::any_of(b.notes.begin(), b.notes.end(), [&](const Note& n) { return places.count({n.start, n.pitch}) || ids.count(n.id); });
}

// The track of `after` that is the track `old` of the earlier version, or nothing.
const Track* sameTrack(const Track& old, const Composition& after, bool rebuilt) {
    const Track* byId = trackById(after, old.id);
    // A rebuilt song numbers its tracks again, so the number alone says nothing there.
    if (byId && (byId->name == old.name || (!rebuilt && (byId->role == old.role || sharesNotes(old, *byId))))) return byId;
    const Track* byName = nullptr;
    for (const auto& t : after.tracks)
        if (t.name == old.name) {
            if (byName) return nullptr;  // two tracks of this name: not certain
            byName = &t;
        }
    return byName;
}

// Where the marked range [start, end) lies now.
struct NewPlace {
    std::pair<Tick, Tick> range;
    bool deleted = false;  // the marked bars were deleted; the range is one tick where they were
    std::map<StableId, std::pair<Tick, Tick>> strays;  // track -> place of single notes that were moved far away
};

NewPlace followRange(const PrivateMark& m, const Composition& before, const Composition& after, const NotesById& now) {
    NewPlace out;
    out.range = std::make_pair(m.start, m.end);
    if (m.end - m.start == 1) {  // where marked bars were deleted: what appears between the neighbours is that music again
        std::optional<std::pair<Tick, Tick>> left, right;  // place before, place now
        for (const auto& t : before.tracks)
            for (const auto& n : t.notes) {
                const auto it = now.find(n.id);
                if (it == now.end()) continue;
                const auto place = std::make_pair(n.start, it->second.note->start);
                if (n.start < m.start && (!left || place.first > left->first)) left = place;
                if (n.start >= m.start && (!right || place.first < right->first)) right = place;
            }
        const Tick start = std::max<Tick>(0, m.start + (left ? left->second - left->first : 0));
        Tick end = start + 1;
        if (right) {
            end = std::max(end, m.start + right->second - right->first);
        } else {
            for (const auto& t : after.tracks)
                if (privateMarkCovers(m, t.id))
                    for (const auto& n : t.notes) end = std::max(end, soundEnd(n));
        }
        out.range = std::make_pair(start, end);
        return out;
    }
    struct Moved { Tick start; Tick delta; const Note* note; StableId track; };
    std::vector<Moved> inside, outside;
    for (const auto& t : before.tracks)
        for (const auto& n : t.notes) {
            const auto it = now.find(n.id);
            if (it == now.end()) continue;
            const Moved x{n.start, it->second.note->start - n.start, it->second.note, it->second.track};
            (privateMarkCovers(m, t.id) && inRange(n, m.start, m.end) ? inside : outside).push_back(x);
        }
    const auto byStart = [](const Moved& a, const Moved& b) { return a.start < b.start; };
    std::stable_sort(inside.begin(), inside.end(), byStart);
    std::stable_sort(outside.begin(), outside.end(), byStart);
    const int bar = before.timeMap.tickToBar(m.start).bar;
    const Tick barLength = std::max<Tick>(1, before.timeMap.barToTick(bar + 1) - before.timeMap.barToTick(bar));
    const auto far = [&](Tick d) { return d >= barLength || d <= -barLength; };
    // How the music around the range moved.
    std::optional<Tick> left, right;
    for (const auto& x : outside) {
        if (x.start < m.start) left = x.delta;
        if (x.start >= m.end && !right) right = x.delta;
    }
    if (inside.empty()) {
        // No note to follow: the neighbours tell what moved.
        const Tick l = left && far(*left) ? *left : 0;
        const Tick r = right && far(*right) ? *right : (right ? 0 : l);
        bool hadNotes = false;
        for (const auto& t : before.tracks)
            for (const auto& n : t.notes) hadNotes = hadNotes || (privateMarkCovers(m, t.id) && inRange(n, m.start, m.end));
        if (hadNotes && r <= -(m.end - m.start)) {  // the marked bars themselves were deleted
            const Tick seam = std::max<Tick>(0, m.start + l);
            out.range = std::make_pair(seam, seam + 1);
            out.deleted = true;
        }
        else if (l == r) out.range = std::make_pair(std::max<Tick>(0, m.start + l), std::max<Tick>(1, m.end + r));
        else out.range = std::make_pair(std::max<Tick>(0, m.start + std::min<Tick>(0, r)), m.end + std::max<Tick>(0, r));
        return out;
    }
    const Tick first = far(inside.front().delta) ? inside.front().delta : 0;
    const Tick last = far(inside.back().delta) ? inside.back().delta : 0;
    // Bars were inserted or deleted inside when the notes move in one step from `first` to `last` and the music behind the
    // range moved like the last note (or there is none).
    std::size_t changes = 0;
    Tick at = first;
    for (const auto& x : inside) {
        const Tick d = far(x.delta) ? x.delta : 0;
        if (d != at) { ++changes; at = d; }
    }
    Tick startShift = first, endShift = last;
    if (first != last && !(changes == 1 && (!right || (far(*right) ? *right : 0) == last))) {
        // Single notes went elsewhere: the range stays with most of its notes.
        std::map<Tick, std::size_t> count;
        for (const auto& x : inside) ++count[far(x.delta) ? x.delta : 0];
        startShift = endShift = std::max_element(count.begin(), count.end(), [](const auto& a, const auto& b) { return a.second < b.second; })->first;
    } else if (first == last && changes > 0) {
        startShift = endShift = first;
    }
    Tick start = std::max<Tick>(0, m.start + startShift), end = std::max(start + 1, m.end + endShift);
    for (const auto& x : inside) {
        const Tick d = far(x.delta) ? x.delta : 0;
        const bool stays = d >= std::min(startShift, endShift) && d <= std::max(startShift, endShift) &&
                           (startShift != endShift || d == startShift);
        if (stays) {  // small steps over the edge widen the range
            if (x.note->start < start) start = after.timeMap.barToTick(after.timeMap.tickToBar(x.note->start).bar);
            if (x.note->start >= end) end = after.timeMap.barToTick(after.timeMap.tickToBar(x.note->start).bar + 1);
            if (m.kind == PrivateMarkKind::Bars && !m.tracks.empty() && !privateMarkCovers(m, x.track)) {
                auto [it, fresh] = out.strays.emplace(x.track, std::make_pair(x.note->start, soundEnd(*x.note)));
                if (!fresh) it->second = {std::min(it->second.first, x.note->start), std::max(it->second.second, soundEnd(*x.note))};
            }
        } else {
            auto [it, fresh] = out.strays.emplace(x.track, std::make_pair(x.note->start, soundEnd(*x.note)));
            if (!fresh) it->second = {std::min(it->second.first, x.note->start), std::max(it->second.second, soundEnd(*x.note))};
        }
    }
    out.range = std::make_pair(start, end);
    return out;
}

// In a rebuilt song the notes have new numbers: the range is still right when most of its music is there again.
bool rangeFoundAgain(const PrivateMark& m, const Composition& before, const Composition& after) {
    std::set<std::tuple<Tick, int>> places;
    for (const auto& t : after.tracks)
        for (const auto& n : t.notes) places.insert({n.start, n.pitch});
    std::size_t all = 0, found = 0;
    for (const auto& t : before.tracks)
        for (const auto& n : t.notes)
            if (privateMarkCovers(m, t.id) && inRange(n, m.start, m.end)) {
                ++all;
                if (places.count({n.start, n.pitch})) ++found;
            }
    return found * 2 >= all;
}

// ---- copies ----
using Step = std::tuple<int, Tick, Tick, int, Tick, Tick>;  // three notes: steps in pitch and time, and two lengths

std::vector<const Note*> inOrder(std::vector<const Note*> notes) {
    std::sort(notes.begin(), notes.end(), [](const Note* a, const Note* b) { return std::tie(a->start, a->pitch, a->duration) < std::tie(b->start, b->pitch, b->duration); });
    return notes;
}

Step stepOf(const Note& a, const Note& b, const Note& c) {
    return {b.pitch - a.pitch, b.start - a.start, a.duration, c.pitch - b.pitch, c.start - b.start, b.duration};
}

struct MarkedMusic {
    std::set<Step> steps;
    std::set<std::string> motifs;
    std::vector<std::vector<const Note*>> shortParts;  // marked parts of one or two notes, as a whole

    void add(const std::vector<const Note*>& part) {
        for (const auto* n : part)
            if (!n->motifId.empty()) motifs.insert(n->motifId);
        for (std::size_t i = 0; i + 2 < part.size(); ++i) steps.insert(stepOf(*part[i], *part[i + 1], *part[i + 2]));
        if (!part.empty() && part.size() < 3) shortParts.push_back(part);
    }
};

MarkedMusic markedMusic(const std::vector<PrivateMark>& marks, const Composition& c) {
    MarkedMusic out;
    for (const auto& m : marks)
        for (const auto& t : c.tracks) {
            if (!privateMarkCovers(m, t.id)) continue;
            std::vector<const Note*> part;
            for (const auto& n : t.notes)
                if (m.end <= m.start || inRange(n, m.start, m.end)) part.push_back(&n);
            out.add(inOrder(std::move(part)));
        }
    return out;
}

// The place of all notes among `fresh` that repeat marked music, or nothing.
std::optional<std::pair<Tick, Tick>> copiedPlace(const std::vector<const Note*>& fresh, const MarkedMusic& music) {
    std::optional<std::pair<Tick, Tick>> out;
    const auto take = [&](const Note& n) {
        if (!out) out = std::make_pair(n.start, soundEnd(n));
        else *out = {std::min(out->first, n.start), std::max(out->second, soundEnd(n))};
    };
    for (const auto* n : fresh)
        if (!n->motifId.empty() && music.motifs.count(n->motifId)) take(*n);
    for (std::size_t i = 0; i + 2 < fresh.size(); ++i)
        if (music.steps.count(stepOf(*fresh[i], *fresh[i + 1], *fresh[i + 2])))
            for (std::size_t k = i; k < i + 3; ++k) take(*fresh[k]);
    for (const auto& part : music.shortParts)
        for (std::size_t i = 0; i + part.size() <= fresh.size(); ++i) {
            const Note& a = *fresh[i];
            bool same = a.duration == part[0]->duration && (a.pitch - part[0]->pitch) % 12 == 0;
            if (same && part.size() == 2) {
                const Note& b = *fresh[i + 1];
                same = b.duration == part[1]->duration && b.pitch - a.pitch == part[1]->pitch - part[0]->pitch && b.start - a.start == part[1]->start - part[0]->start;
            }
            if (same)
                for (std::size_t k = i; k < i + part.size(); ++k) take(*fresh[k]);
        }
    return out;
}

// A plan or a chart was read again: the notes have new numbers then, whoever made the change.
bool readAgain(const Composition& before, const Composition& after) {
    for (const char* key : {"mgl.source_sha256", "mgchart.source_sha256"}) {
        const auto a = before.metadata.find(key), b = after.metadata.find(key);
        if (b != after.metadata.end() && (a == before.metadata.end() || a->second != b->second)) return true;
    }
    return false;
}

bool covered(const std::vector<PrivateMark>& marks, StableId track, Tick start, Tick end) {
    return std::any_of(marks.begin(), marks.end(), [&](const PrivateMark& m) {
        return privateMarkCovers(m, track) && (m.end <= m.start || (m.start <= start && m.end >= end));
    });
}

}  // namespace

void keepPrivateMarks(const Composition& before, Composition& after, const KeepPrivateMarks& options) {
    if (!hasPrivateMarks(before)) return;
    const PrivateMarks old = privateMarksOf(before);
    PrivateMarks own = privateMarksOf(after);
    if (own.state == PrivateState::Unreadable) return;  // stays private as a whole
    if (old.state == PrivateState::Unreadable) {
        after.metadata[kPrivateMarksKey] = before.metadata.at(kPrivateMarksKey);
        return;
    }
    const auto isRemoved = [&](const std::string& id) { return std::find(options.removed.begin(), options.removed.end(), id) != options.removed.end(); };
    std::vector<PrivateMark> kept;
    std::vector<PrivateMark> marks;
    for (const auto& m : old.marks)
        if (!isRemoved(m.id)) kept.push_back(m);
    for (const auto& m : own.marks)
        if (!isRemoved(m.id)) marks.push_back(m);
    const auto add = [&](PrivateMark m) { marks.push_back(std::move(m)); };
    const auto addByProgram = [&](PrivateMarkKind kind, std::vector<StableId> tracks, Tick start, Tick end) {
        PrivateMark m;
        m.id = nextPrivateMarkId(old.marks, marks, options.usedNumbers);
        m.kind = kind;
        m.tracks = std::move(tracks);
        m.start = start;
        m.end = end;
        m.by = "program";
        m.at = options.at.empty() && !kept.empty() ? kept.front().at : options.at;
        add(std::move(m));
    };
    const NotesById was = notesById(before);
    NotesById now = notesById(after);
    const bool rebuilt = options.rebuilt || readAgain(before, after);
    if (rebuilt || options.otherSong) now.clear();  // the numbers of the notes mean nothing there
    std::vector<std::string> lost;
    std::vector<std::pair<StableId, std::pair<Tick, Tick>>> strays;
    if (!options.otherSong)
        for (const auto& m : kept) {
            const auto same = std::find_if(marks.begin(), marks.end(), [&](const PrivateMark& x) { return x.id == m.id; });
            // A mark that this step moved itself (undo to an older place) already lies where its music is.
            const bool own_ = same != marks.end() && *same != m;
            if (own_) continue;
            PrivateMark next = m;
            if (!m.tracks.empty()) {
                next.tracks.clear();
                std::vector<StableId> missing, deletedBefore;
                for (auto id : m.tracks) {
                    const Track* t = trackById(before, id);
                    if (!t) deletedBefore.push_back(id);
                    else if (const Track* found = sameTrack(*t, after, rebuilt)) next.tracks.push_back(found->id);
                    else missing.push_back(id);
                }
                // Deleted by the person, or lost in a rebuilt song? Only the first leaves the other tracks as they were; the mark then stays.
                const bool newTracks = std::any_of(after.tracks.begin(), after.tracks.end(), [&](const Track& t) { return !t.notes.empty() && !trackById(before, t.id); });
                if (!options.missingIsGone) {
                    if (!missing.empty() && (rebuilt || (newTracks && !options.otherVersion))) lost.push_back(m.id);
                    else next.tracks.insert(next.tracks.end(), missing.begin(), missing.end());
                    next.tracks.insert(next.tracks.end(), deletedBefore.begin(), deletedBefore.end());
                }
                std::sort(next.tracks.begin(), next.tracks.end());
                next.tracks.erase(std::unique(next.tracks.begin(), next.tracks.end()), next.tracks.end());
            }
            if (same != marks.end()) marks.erase(same);
            if (!m.tracks.empty() && next.tracks.empty()) continue;  // not on this branch, or lost (below)
            if (m.end > m.start) {
                if (rebuilt) {
                    if (!rangeFoundAgain(m, before, after)) {
                        lost.push_back(m.id);
                        continue;
                    }
                } else {
                    const NewPlace place = followRange(m, before, after, now);
                    strays.insert(strays.end(), place.strays.begin(), place.strays.end());
                    if (place.deleted && options.missingIsGone) continue;
                    next.start = place.range.first;
                    next.end = place.range.second;
                }
            }
            add(std::move(next));
        }
    for (const auto& [track, range] : strays)
        if (!covered(marks, track, range.first, range.second)) addByProgram(PrivateMarkKind::Bars, {track}, range.first, range.second);
    // A second look at the same step finds the same loss: it is told once.
    std::erase_if(lost, [&](const std::string& id) {
        return std::any_of(marks.begin(), marks.end(), [&](const PrivateMark& m) { return std::find(m.lost.begin(), m.lost.end(), id) != m.lost.end(); });
    });
    if (!lost.empty()) {
        std::sort(lost.begin(), lost.end());
        lost.erase(std::unique(lost.begin(), lost.end()), lost.end());
        addByProgram(PrivateMarkKind::Song, {}, 0, 0);
        marks.back().lost = lost;
    }
    // Copies of marked music.
    const MarkedMusic music = markedMusic(kept, before);
    const bool wholeSong = std::any_of(kept.begin(), kept.end(), [](const PrivateMark& m) { return m.kind == PrivateMarkKind::Song; });
    if (options.otherSong || (!rebuilt && !wholeSong))  // a plan that repeats a figure is no copy that somebody makes
        for (const auto& t : after.tracks) {
            const bool newTrack = options.otherSong || !trackById(before, t.id);
            // A note that went from a marked track to another one is a copy as well.
            std::vector<const Note*> fresh;
            std::optional<std::pair<Tick, Tick>> moved;
            for (const auto& n : t.notes) {
                const auto it = options.otherSong ? was.end() : was.find(n.id);
                if (it == was.end()) {
                    fresh.push_back(&n);
                    continue;
                }
                if (it->second.track != t.id && covered(kept, it->second.track, it->second.note->start, it->second.note->start + 1)) {
                    if (!moved) moved = std::make_pair(n.start, soundEnd(n));
                    else *moved = {std::min(moved->first, n.start), std::max(moved->second, soundEnd(n))};
                }
            }
            auto place = copiedPlace(inOrder(std::move(fresh)), music);
            if (moved) place = place ? std::make_pair(std::min(place->first, moved->first), std::max(place->second, moved->second)) : *moved;
            if (!place || covered(marks, t.id, place->first, place->second)) continue;
            if (newTrack) addByProgram(PrivateMarkKind::Track, {t.id}, 0, 0);
            else addByProgram(PrivateMarkKind::Bars, {t.id}, place->first, place->second);
        }
    if (!setPrivateMarks(after, std::move(marks)).ok()) after.metadata[kPrivateMarksKey] = "unreadable";  // never open by mistake
}

std::vector<std::string> missingPrivateMarks(const Composition& before, const Composition& after) {
    std::vector<std::string> out;
    const PrivateMarks a = privateMarksOf(before), b = privateMarksOf(after);
    if (!a.any() || b.state == PrivateState::Unreadable) return out;
    if (a.state == PrivateState::Unreadable) return {"unreadable"};
    for (const auto& m : a.marks)
        if (std::find(b.marks.begin(), b.marks.end(), m) == b.marks.end()) out.push_back(m.id);
    return out;
}

std::vector<std::string> changedPrivateParts(const PrivateMarks& marks, const Composition& before, const Composition& after) {
    std::vector<std::string> out;
    if (marks.state == PrivateState::Unreadable) return {"unreadable"};
    for (const auto& m : marks.marks) {
        bool changed = false;
        if (m.kind == PrivateMarkKind::Song) {
            changed = toJson(withoutPrivateMarks(before)).dump() != toJson(withoutPrivateMarks(after)).dump();
        } else if (m.kind == PrivateMarkKind::Track) {
            for (auto id : m.tracks) {
                const Track* a = trackById(before, id);
                const Track* b = trackById(after, id);
                if (!a) continue;
                changed = changed || !b || !(*a == *b);
            }
        } else {
            RegionLock l;
            l.start = m.start;
            l.end = m.end;
            l.tracks = m.tracks;
            changed = regionMaterialChanged(before, after, l);
        }
        if (changed) out.push_back(m.id);
    }
    return out;
}

}  // namespace mg
