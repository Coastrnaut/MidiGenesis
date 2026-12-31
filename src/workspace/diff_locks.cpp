// MG-3017: lock and request sections of `studio branch diff` (see include/midigenesis/workspace/diff_locks.h). Qt-free.
#include "midigenesis/workspace/diff_locks.h"

#include <algorithm>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/region_locks.h"

namespace mg::ws {

namespace {

const Track* trackOf(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

struct Located {
    const Note* note = nullptr;
    StableId track = 0;
};

std::map<StableId, Located> notesOf(const Composition& c) {
    std::map<StableId, Located> m;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) m.emplace(n.id, Located{&n, t.id});
    return m;
}

int releaseOf(const Note& n) { return n.releaseVelocity == 0 ? 64 : n.releaseVelocity; }  // MG-3955: 0 is written as 64

// Every field but the id and the lock mark, which is no part of the music.
bool sameNote(const Note& x, const Note& y) {
    return x.start == y.start && x.duration == y.duration && x.pitch == y.pitch && x.velocity == y.velocity && releaseOf(x) == releaseOf(y) &&
           x.articulation == y.articulation && x.motifId == y.motifId;
}

struct Changed {
    StableId id = 0;
    Located before, after;  // either may be absent
};

// The changed notes by id. A removed and an added note of one track that are equal in start, duration, pitch, velocity,
// release velocity and articulation are one note made again: no change.
std::vector<Changed> noteChanges(const Composition& before, const Composition& after) {
    const auto b = notesOf(before), a = notesOf(after);
    const auto content = [](const Located& l) {
        return std::make_tuple(l.track, l.note->start, l.note->duration, l.note->pitch, l.note->velocity, releaseOf(*l.note), static_cast<int>(l.note->articulation));
    };
    std::map<decltype(content(Located{})), std::size_t> gone;  // removed notes that are not paired yet
    for (const auto& [id, v] : b)
        if (!a.count(id)) ++gone[content(v)];
    std::set<StableId> pairedNew;
    std::map<decltype(content(Located{})), std::size_t> pairedOld;
    for (const auto& [id, v] : a) {
        if (b.count(id)) continue;
        auto it = gone.find(content(v));
        if (it == gone.end() || it->second == 0) continue;
        --it->second;
        ++pairedOld[it->first];
        pairedNew.insert(id);
    }
    std::vector<Changed> out;
    for (const auto& [id, v] : b) {
        auto ia = a.find(id);
        if (ia == a.end()) {
            auto p = pairedOld.find(content(v));
            if (p != pairedOld.end() && p->second > 0) --p->second;
            else out.push_back({id, v, {}});
        } else if (v.track != ia->second.track || !sameNote(*v.note, *ia->second.note)) {
            out.push_back({id, v, ia->second});
        }
    }
    for (const auto& [id, v] : a)
        if (!b.count(id) && !pairedNew.count(id)) out.push_back({id, {}, v});
    return out;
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

std::vector<std::string> settingsOf(const Track& x, const Track& y) {
    std::vector<std::string> f;
    if (x.locked != y.locked) f.push_back("locked");
    if (x.muted != y.muted) f.push_back("muted");
    if (x.solo != y.solo) f.push_back("solo");
    if (x.group != y.group) f.push_back("group");
    if (x.name != y.name) f.push_back("name");
    if (x.program != y.program) f.push_back("program");
    if (x.channel != y.channel) f.push_back("channel");
    if (x.role != y.role || x.engine != y.engine || x.sourcePort != y.sourcePort || x.sourceChannel != y.sourceChannel || x.sourceTrack != y.sourceTrack)
        f.push_back("other");
    return f;
}

ChordEvent withoutLock(ChordEvent c) {
    c.locked = false;
    return c;
}
Section withoutLock(Section s) {
    s.locked = false;
    return s;
}

std::vector<std::string> otherChanges(const Composition& before, const Composition& after) {
    std::vector<std::string> out;
    const auto &tb = before.timeMap.tempos(), &ta = after.timeMap.tempos();
    if (!std::equal(tb.begin(), tb.end(), ta.begin(), ta.end(),
                    [](const auto& x, const auto& y) { return x.tick == y.tick && x.microsPerQuarter == y.microsPerQuarter; }))
        out.push_back("tempo");
    const auto &mb = before.timeMap.meters(), &ma = after.timeMap.meters();
    if (!std::equal(mb.begin(), mb.end(), ma.begin(), ma.end(),
                    [](const auto& x, const auto& y) { return x.bar == y.bar && x.numerator == y.numerator && x.denominator == y.denominator; }))
        out.push_back("metre");
    if (!(before.key == after.key) || !(before.keyChanges == after.keyChanges)) out.push_back("key");
    if (!(before.chords == after.chords)) out.push_back("chords");
    if (!(before.sections == after.sections)) out.push_back("sections");
    bool tracks = false;
    for (const auto& t : before.tracks) {
        const Track* a = trackOf(after, t.id);
        tracks = tracks || !a || !settingsOf(t, *a).empty();
    }
    for (const auto& t : after.tracks) tracks = tracks || !trackOf(before, t.id);
    if (tracks) out.push_back("tracks");
    return out;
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
    const auto changes = noteChanges(before, after);
    if (auto regions = regionLocksOf(before); regions.ok()) d.regionLocks = regions->size();
    for (const auto& t : before.tracks) {
        if (!t.locked) continue;
        LockCheck c{"track", static_cast<std::int64_t>(t.id), "identical", 0, 0, {}};
        const Track* a = trackOf(after, t.id);
        if (!a) {
            c.state = "removed";
        } else {
            c.notesChanged = static_cast<std::size_t>(std::count_if(changes.begin(), changes.end(), [&](const Changed& n) {
                return (n.before.note && n.before.track == t.id) || (n.after.note && n.after.track == t.id);
            }));
            c.controlsChanged = std::max(unmatched(t.controls, a->controls).size(), unmatched(a->controls, t.controls).size());
            c.settingsChanged = settingsOf(t, *a);
            if (c.notesChanged || c.controlsChanged) c.state = "changed";
        }
        tracks.push_back(c);
    }
    std::map<StableId, const Changed*> changedById;
    for (const auto& x : changes) changedById.emplace(x.id, &x);
    for (const auto& t : before.tracks) {
        if (t.locked) continue;
        for (const auto& n : t.notes) {
            if (!n.locked) continue;
            LockCheck c{"note", static_cast<std::int64_t>(n.id), "identical", 0, 0, {}};
            if (auto it = changedById.find(n.id); it != changedById.end()) {
                c.state = it->second->after.note ? "changed" : "removed";
                c.notesChanged = it->second->after.note ? 1 : 0;
            }
            notes.push_back(c);
        }
    }
    for (const auto& ch : before.chords) {
        if (!ch.locked) continue;
        LockCheck c{"chord", static_cast<std::int64_t>(ch.start), "removed", 0, 0, {}};
        for (const auto& x : after.chords)
            if (x.start == ch.start) {
                c.state = withoutLock(x) == withoutLock(ch) ? "identical" : "changed";
                break;
            }
        chords.push_back(c);
    }
    for (const auto& s : before.sections) {
        if (!s.locked) continue;
        LockCheck c{"section", static_cast<std::int64_t>(s.startBar) + 1, "removed", 0, 0, {}};
        for (const auto& x : after.sections)
            if (x.startBar == s.startBar) {
                c.state = withoutLock(x) == withoutLock(s) ? "identical" : "changed";
                break;
            }
        // Its own bars, never its name: a song may hold two sections of one name.
        Composition own;
        own.timeMap = before.timeMap;
        own.sections = {s};
        const auto span = lockedSectionRegions(own);
        c.notesChanged = static_cast<std::size_t>(std::count_if(changes.begin(), changes.end(), [&](const Changed& n) {
            return (n.before.note && noteInLockedSection(span, *n.before.note)) || (n.after.note && noteInLockedSection(span, *n.after.note));
        }));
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
    const auto inScope = [&s](StableId track, Tick at) {
        const bool trackIn = s.tracks.empty() || std::find(s.tracks.begin(), s.tracks.end(), track) != s.tracks.end();
        return trackIn && (!s.begin || at >= *s.begin) && (!s.end || at < *s.end);
    };
    std::set<std::pair<StableId, int>> places;
    for (const auto& n : changes) {  // inside when either version is
        if ((n.before.note && inScope(n.before.track, n.before.note->start)) || (n.after.note && inScope(n.after.track, n.after.note->start))) {
            ++r.changedInside;
            continue;
        }
        ++r.changedOutside;
        if (n.after.note) places.insert({n.after.track, barOf(after, n.after.note->start)});
        else places.insert({n.before.track, barOf(before, n.before.note->start)});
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
        std::size_t inB = 0, inA = 0, outB = 0, outA = 0;
        for (const auto& e : unmatched(bc, ac)) {
            if (inScope(id, e.tick)) ++inB;
            else {
                ++outB;
                places.insert({id, barOf(before, e.tick)});
            }
        }
        for (const auto& e : unmatched(ac, bc)) {
            if (inScope(id, e.tick)) ++inA;
            else {
                ++outA;
                places.insert({id, barOf(after, e.tick)});
            }
        }
        r.changedInside += std::max(inB, inA);
        r.changedOutside += std::max(outB, outA);
    }
    r.tookEffect = r.changedInside >= 1;
    r.otherChanges = otherChanges(before, after);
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
        if (l.subject == "track") {
            Json settings = Json::array();
            for (const auto& f : l.settingsChanged) settings.push(Json(f));
            e["settings_changed"] = settings;
        }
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
    Json other = Json::array();
    for (const auto& f : r.otherChanges) other.push(Json(f));
    j["other_changes"] = other;
    return j;
}

}  // namespace mg::ws
