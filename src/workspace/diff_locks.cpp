// MG-3017: lock and request sections of `studio branch diff` (see include/midigenesis/workspace/diff_locks.h). Qt-free.
#include "midigenesis/workspace/diff_locks.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

namespace mg::ws {

namespace {

const Track* trackOf(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

std::map<StableId, std::pair<const Note*, StableId>> notesOf(const Composition& c) {
    std::map<StableId, std::pair<const Note*, StableId>> m;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) m.emplace(n.id, std::make_pair(&n, t.id));
    return m;
}

auto controlKey(const ControlEvent& e) { return std::make_tuple(e.tick, static_cast<int>(e.type), e.a, e.b); }

// The events of `a` with no equal event left in `b` (multiset difference).
std::vector<ControlEvent> unmatched(const std::vector<ControlEvent>& a, const std::vector<ControlEvent>& b) {
    std::multiset<std::tuple<Tick, int, int, int>> left;
    for (const auto& e : b) left.insert(controlKey(e));
    std::vector<ControlEvent> out;
    for (const auto& e : a) {
        auto it = left.find(controlKey(e));
        if (it == left.end()) out.push_back(e);
        else left.erase(it);
    }
    return out;
}

std::size_t changedNotesOfTrack(const Track& b, const Track& a) {
    std::map<StableId, const Note*> before, after;
    for (const auto& n : b.notes) before.emplace(n.id, &n);
    for (const auto& n : a.notes) after.emplace(n.id, &n);
    std::size_t changed = 0;
    for (const auto& [id, n] : before) {
        auto it = after.find(id);
        if (it == after.end() || !(*it->second == *n)) ++changed;
    }
    for (const auto& [id, n] : after) changed += before.count(id) ? 0 : 1;
    return changed;
}

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(t < 0 ? 0 : t).bar + 1; }

}  // namespace

Result<DeclaredScope> requestScope(const DiffRequest& r, const Composition& before, const Composition& after) {
    DeclaredScope s;
    s.tracks = r.tracks;
    if (r.fromBar && r.toBar) {
        if (*r.fromBar < 1 || *r.toBar < *r.fromBar) return Error{"ws.service.scope", "the bar range must run from bar 1 or later forwards"};
        s.begin = before.timeMap.barToTick(*r.fromBar - 1);
        s.end = before.timeMap.barToTick(*r.toBar);
    }
    if (auto v = validateDeclaredScope(s, before, after); !v.ok()) return v.error();
    return s;
}

DiffLocks checkLocksAndRequest(const Composition& before, const Composition& after, const std::optional<DiffRequest>& request) {
    DiffLocks d;
    std::vector<LockCheck> tracks, notes, chords, sections;
    for (const auto& t : before.tracks) {
        if (!t.locked) continue;
        LockCheck c{"track", static_cast<std::int64_t>(t.id), "identical", 0, 0};
        const Track* a = trackOf(after, t.id);
        if (!a) {
            c.state = "removed";
        } else {
            c.notesChanged = changedNotesOfTrack(t, *a);
            c.controlsChanged = std::max(unmatched(t.controls, a->controls).size(), unmatched(a->controls, t.controls).size());
            if (c.notesChanged || c.controlsChanged || !(t == *a)) c.state = "changed";
        }
        tracks.push_back(c);
    }
    const auto afterNotes = notesOf(after);
    for (const auto& t : before.tracks) {
        if (t.locked) continue;
        for (const auto& n : t.notes) {
            if (!n.locked) continue;
            LockCheck c{"note", static_cast<std::int64_t>(n.id), "identical", 0, 0};
            auto it = afterNotes.find(n.id);
            if (it == afterNotes.end()) c.state = "removed";
            else if (!(*it->second.first == n) || it->second.second != t.id) {
                c.state = "changed";
                c.notesChanged = 1;
            }
            notes.push_back(c);
        }
    }
    for (const auto& ch : before.chords) {
        if (!ch.locked) continue;
        LockCheck c{"chord", static_cast<std::int64_t>(ch.start), "removed", 0, 0};
        for (const auto& x : after.chords)
            if (x.start == ch.start) {
                c.state = x == ch ? "identical" : "changed";
                break;
            }
        chords.push_back(c);
    }
    const auto sectionNotes = lockedSectionNoteChanges(before, after);
    for (const auto& s : before.sections) {
        if (!s.locked) continue;
        LockCheck c{"section", static_cast<std::int64_t>(s.startBar) + 1, "removed", 0, 0};
        for (const auto& x : after.sections)
            if (x.startBar == s.startBar) {
                c.state = x == s ? "identical" : "changed";
                break;
            }
        for (const auto& [label, ids] : sectionNotes)
            if (label == s.label) c.notesChanged = ids.size();
        if (c.state == "identical" && c.notesChanged) c.state = "changed";
        sections.push_back(c);
    }
    for (auto* list : {&tracks, &notes, &chords, &sections}) {
        std::sort(list->begin(), list->end(), [](const LockCheck& x, const LockCheck& y) { return x.identity < y.identity; });
        d.locks.insert(d.locks.end(), list->begin(), list->end());
    }

    if (!request) return d;
    RequestCheck r;
    r.tracks = request->tracks;
    r.fromBar = request->fromBar;
    r.toBar = request->toBar;
    auto scope = requestScope(*request, before, after);
    DeclaredScope s = scope.ok() ? scope.value() : DeclaredScope{};
    const auto changed = changedNoteIds(before, after);
    const auto out = outOfScopeNoteIds(before, after, s);
    const std::set<StableId> outSet(out.begin(), out.end());
    std::set<std::pair<StableId, int>> places;
    const auto beforeNotes = notesOf(before);
    for (StableId id : changed) {
        if (!outSet.count(id)) {
            ++r.changedInside;
            continue;
        }
        ++r.changedOutside;
        auto ia = afterNotes.find(id);
        if (ia != afterNotes.end()) places.insert({ia->second.second, barOf(after, ia->second.first->start)});
        else if (auto ib = beforeNotes.find(id); ib != beforeNotes.end()) places.insert({ib->second.second, barOf(before, ib->second.first->start)});
    }
    // Controller events: no identity; per track the unmatched events of either side, inside or outside the request.
    std::set<StableId> ids;
    for (const auto& t : before.tracks) ids.insert(t.id);
    for (const auto& t : after.tracks) ids.insert(t.id);
    const std::vector<ControlEvent> none;
    for (StableId id : ids) {
        const Track* b = trackOf(before, id);
        const Track* a = trackOf(after, id);
        const auto& bc = b ? b->controls : none;
        const auto& ac = a ? a->controls : none;
        const bool trackIn = s.tracks.empty() || std::find(s.tracks.begin(), s.tracks.end(), id) != s.tracks.end();
        auto inRange = [&](Tick t) { return (!s.begin || t >= *s.begin) && (!s.end || t < *s.end); };
        std::size_t inB = 0, inA = 0, outB = 0, outA = 0;
        for (const auto& e : unmatched(bc, ac)) {
            if (trackIn && inRange(e.tick)) ++inB;
            else {
                ++outB;
                places.insert({id, barOf(before, e.tick)});
            }
        }
        for (const auto& e : unmatched(ac, bc)) {
            if (trackIn && inRange(e.tick)) ++inA;
            else {
                ++outA;
                places.insert({id, barOf(after, e.tick)});
            }
        }
        r.changedInside += std::max(inB, inA);
        r.changedOutside += std::max(outB, outA);
    }
    r.tookEffect = r.changedInside >= 1;
    for (const auto& [track, bar] : places) {
        if (r.outside.size() < kMaxNamedOutside) r.outside.push_back({track, bar});
        else ++r.more;
    }
    d.request = r;
    return d;
}

Json diffLocksJson(const DiffLocks& d) {
    Json a = Json::array();
    for (const auto& l : d.locks) {
        Json e = Json::object();
        e["subject"] = l.subject;
        e["identity"] = std::to_string(l.identity);
        e["state"] = l.state;
        e["notes_changed"] = Json(static_cast<std::uint64_t>(l.notesChanged));
        e["controls_changed"] = Json(static_cast<std::uint64_t>(l.controlsChanged));
        a.push(e);
    }
    return a;
}

Json diffRequestJson(const RequestCheck& r) {
    Json j = Json::object();
    Json t = Json::array();
    for (StableId id : r.tracks) t.push(Json(static_cast<std::uint64_t>(id)));
    j["tracks"] = t;
    if (r.fromBar && r.toBar) {
        Json b = Json::array();
        b.push(Json(static_cast<std::int64_t>(*r.fromBar)));
        b.push(Json(static_cast<std::int64_t>(*r.toBar)));
        j["bars"] = b;
    } else {
        j["bars"] = Json(nullptr);
    }
    j["changed_inside"] = Json(static_cast<std::uint64_t>(r.changedInside));
    j["took_effect"] = r.tookEffect;
    j["changed_outside"] = Json(static_cast<std::uint64_t>(r.changedOutside));
    Json o = Json::array();
    for (const auto& p : r.outside) {
        Json e = Json::object();
        e["track"] = Json(static_cast<std::uint64_t>(p.track));
        e["bar"] = Json(static_cast<std::int64_t>(p.bar));
        o.push(e);
    }
    j["outside"] = o;
    j["more"] = Json(static_cast<std::uint64_t>(r.more));
    return j;
}

}  // namespace mg::ws
