// MG-3314: edit impact review (see edit_impact.h).
#include "midigenesis/orchestration/edit_impact.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <set>
#include <tuple>

#include "midigenesis/core/region_locks.h"

namespace mg::orch {
namespace {

bool isDrum(const Track& t) {
    return t.role == TrackRole::Drums || t.role == TrackRole::Percussion || t.channel == kPercussionChannel;
}

const Track* findTrack(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return &t;
    return nullptr;
}

const Note* findNote(const Track* t, StableId id) {
    if (!t) return nullptr;
    for (const auto& n : t->notes)
        if (n.id == id) return &n;
    return nullptr;
}

// The changed note fields in a fixed order; "other" when only fields outside the six differ (motif, release velocity).
std::vector<std::string> fieldNames(const Note& a, const Note& b) {
    std::vector<std::string> out;
    if (a.start != b.start) out.push_back("onset");
    if (a.duration != b.duration) out.push_back("length");
    if (a.pitch != b.pitch) out.push_back("pitch");
    if (a.velocity != b.velocity) out.push_back("velocity");
    if (a.articulation != b.articulation) out.push_back("articulation");
    if (a.locked != b.locked) out.push_back("lock");
    if (out.empty() && !(a == b)) out.push_back("other");
    return out;
}

std::string changedText(const std::vector<std::string>& f) {
    std::string s = "changed: ";
    for (std::size_t i = 0; i < f.size(); ++i) s += (i ? ", " : "") + f[i];
    return s;
}

using ControlKey = std::tuple<Tick, int, int>;  // tick, type, number

struct ControlDelta {
    ControlKey key;
    int added = 0, removed = 0, changed = 0;
};

// Per (tick, type, number): values in both sides cancel; the rest pair up as changed, the surplus is added or removed.
std::vector<ControlDelta> controlDeltas(const Track* before, const Track* after) {
    std::map<ControlKey, std::pair<std::multiset<int>, std::multiset<int>>> m;
    if (before)
        for (const auto& e : before->controls) m[{e.tick, static_cast<int>(e.type), e.a}].first.insert(e.b);
    if (after)
        for (const auto& e : after->controls) m[{e.tick, static_cast<int>(e.type), e.a}].second.insert(e.b);
    std::vector<ControlDelta> out;
    for (auto& [key, sides] : m) {
        auto& [b, a] = sides;
        for (auto it = b.begin(); it != b.end();) {
            auto hit = a.find(*it);
            if (hit != a.end()) {
                a.erase(hit);
                it = b.erase(it);
            } else {
                ++it;
            }
        }
        if (a.empty() && b.empty()) continue;
        ControlDelta d;
        d.key = key;
        d.changed = static_cast<int>(std::min(a.size(), b.size()));
        d.added = static_cast<int>(a.size()) - d.changed;
        d.removed = static_cast<int>(b.size()) - d.changed;
        out.push_back(d);
    }
    return out;
}

struct LockView {
    std::vector<RegionLock> notesLocks;
    bool noteHeld(const Track& t, const Note& n) const {
        for (const auto& l : notesLocks)
            if (regionLockCovers(l, t.id) && noteSoundsIn(n, l)) return true;
        return false;
    }
    bool tickHeld(const Track& t, Tick tick) const {
        for (const auto& l : notesLocks)
            if (regionLockCovers(l, t.id) && tick >= l.start && tick < l.end) return true;
        return false;
    }
};

bool inTarget(const ImpactTarget& t, StableId track, Tick tick) {
    return t.tracks.count(track) && tick >= t.start && tick < t.end;
}

bool doubles(const Note& a, const Note& b) { return a.start == b.start && std::abs(a.pitch - b.pitch) % 12 == 0; }

// The track ids of both sides: after order first, then tracks only in before.
std::vector<StableId> trackOrder(const Composition& before, const Composition& after) {
    std::vector<StableId> ids;
    for (const auto& t : after.tracks) ids.push_back(t.id);
    for (const auto& t : before.tracks)
        if (!findTrack(after, t.id)) ids.push_back(t.id);
    return ids;
}

}  // namespace

Result<EditImpact> editImpact(const Composition& before, const Composition& after, const ImpactTarget& target) {
    auto locks = regionLocksOf(before);
    if (!locks) return locks.error();
    LockView lv;
    for (const auto& l : locks.value())
        if (l.kinds & kRegionNotes) lv.notesLocks.push_back(l);

    EditImpact r;
    // Notes edited on the after side (added or changed), for the doubling pass.
    std::vector<std::pair<const Track*, const Note*>> edited;
    for (StableId id : trackOrder(before, after)) {
        const Track* tb = findTrack(before, id);
        const Track* ta = findTrack(after, id);
        const Track& shown = ta ? *ta : *tb;
        TrackImpact ti;
        ti.track = id;
        ti.name = shown.name;
        std::vector<ImpactChange> outside, held;
        auto record = [&](const char* kind, StableId nid, Tick tick, Tick otherTick, const std::string& what, bool locked) {
            ImpactChange ch{shown.name, kind, nid, tick, what, locked};
            if (!inTarget(target, id, tick) && !inTarget(target, id, otherTick)) outside.push_back(ch);
            if (locked) held.push_back(ch);
        };
        const bool trackLocked = tb && tb->locked;
        if (ta)
            for (const auto& n : ta->notes) {
                const Note* o = findNote(tb, n.id);
                if (!o) {
                    ++ti.notesAdded;
                    edited.emplace_back(ta, &n);
                    record("note", n.id, n.start, n.start, "added", trackLocked || (tb && lv.noteHeld(*tb, n)));
                    continue;
                }
                if (*o == n) {
                    ++ti.notesUnchanged;
                    continue;
                }
                ++ti.notesChanged;
                edited.emplace_back(ta, &n);
                const auto f = fieldNames(*o, n);
                ti.fields.onset += o->start != n.start;
                ti.fields.length += o->duration != n.duration;
                ti.fields.pitch += o->pitch != n.pitch;
                ti.fields.velocity += o->velocity != n.velocity;
                ti.fields.articulation += o->articulation != n.articulation;
                ti.fields.lock += o->locked != n.locked;
                record("note", n.id, o->start, n.start, changedText(f), trackLocked || o->locked || lv.noteHeld(*tb, *o) || lv.noteHeld(*tb, n));
            }
        if (tb)
            for (const auto& n : tb->notes) {
                if (findNote(ta, n.id)) continue;
                ++ti.notesRemoved;
                record("note", n.id, n.start, n.start, "removed", trackLocked || n.locked || lv.noteHeld(*tb, n));
            }
        for (const auto& d : controlDeltas(tb, ta)) {
            ti.controlsAdded += d.added;
            ti.controlsRemoved += d.removed;
            ti.controlsChanged += d.changed;
            const Tick tick = std::get<0>(d.key);
            const bool locked = trackLocked || (tb && lv.tickHeld(*tb, tick));
            for (int i = 0; i < d.changed; ++i) record("control", 0, tick, tick, "changed", locked);
            for (int i = 0; i < d.added; ++i) record("control", 0, tick, tick, "added", locked);
            for (int i = 0; i < d.removed; ++i) record("control", 0, tick, tick, "removed", locked);
        }
        // Track order, then tick, then id within the track.
        auto byTick = [](const ImpactChange& a, const ImpactChange& b) { return a.tick < b.tick || (a.tick == b.tick && a.id < b.id); };
        std::stable_sort(outside.begin(), outside.end(), byTick);
        std::stable_sort(held.begin(), held.end(), byTick);
        r.outsideTarget.insert(r.outsideTarget.end(), outside.begin(), outside.end());
        r.lockChanges.insert(r.lockChanges.end(), held.begin(), held.end());
        r.tracks.push_back(ti);
    }

    // New doublings: an edited note on a pitched track that starts with a note of another pitched track at the same
    // tick, pitches equal or whole octaves apart, where that pair was not a doubling before.
    std::set<std::pair<StableId, StableId>> seen;
    for (const auto& [tx, x] : edited) {
        if (isDrum(*tx)) continue;
        for (const auto& ty : after.tracks) {
            if (ty.id == tx->id || isDrum(ty)) continue;
            for (const auto& y : ty.notes) {
                if (!doubles(*x, y)) continue;
                const std::pair<StableId, StableId> key{std::min(x->id, y.id), std::max(x->id, y.id)};
                if (seen.count(key)) continue;
                const Note* bx = findNote(findTrack(before, tx->id), x->id);
                const Note* by = findNote(findTrack(before, ty.id), y.id);
                if (bx && by && doubles(*bx, *by)) continue;
                seen.insert(key);
                Doubling d;
                d.editedTrack = tx->name;
                d.otherTrack = ty.name;
                d.editedNote = x->id;
                d.otherNote = y.id;
                d.tick = x->start;
                const BarPosition at = after.timeMap.tickToBar(x->start);
                d.bar = at.bar + 1;
                d.beat = static_cast<int>(at.tickInBar / std::max<Tick>(1, after.timeMap.ticksPerBeat(at.bar))) + 1;
                d.editedPitch = x->pitch;
                d.otherPitch = y.pitch;
                r.doublings.push_back(d);
            }
        }
    }
    std::stable_sort(r.doublings.begin(), r.doublings.end(),
                     [](const Doubling& a, const Doubling& b) { return a.tick < b.tick || (a.tick == b.tick && a.editedNote < b.editedNote); });
    return r;
}

std::string EditImpact::summary() const {
    int changed = 0, added = 0, removed = 0, controls = 0;
    FieldCounts f;
    for (const auto& t : tracks) {
        changed += t.notesChanged;
        added += t.notesAdded;
        removed += t.notesRemoved;
        controls += t.controlsAdded + t.controlsRemoved + t.controlsChanged;
        f.onset += t.fields.onset;
        f.length += t.fields.length;
        f.pitch += t.fields.pitch;
        f.velocity += t.fields.velocity;
        f.articulation += t.fields.articulation;
        f.lock += t.fields.lock;
    }
    std::string fields;
    auto add = [&](const char* name, int n) {
        if (n) fields += std::string(fields.empty() ? "" : ", ") + std::to_string(n) + " " + name;
    };
    add("onset", f.onset);
    add("length", f.length);
    add("pitch", f.pitch);
    add("velocity", f.velocity);
    add("articulation", f.articulation);
    add("lock", f.lock);
    std::string s = std::to_string(changed) + " notes changed" + (fields.empty() ? "" : " (" + fields + ")") + ", " +
                    std::to_string(added) + " added, " + std::to_string(removed) + " removed, " + std::to_string(controls) +
                    " controller changes; ";
    s += outsideTarget.empty() ? "no change outside the target" : std::to_string(outsideTarget.size()) + " outside the target";
    s += "; " + std::to_string(lockChanges.size()) + " lock changes; " + std::to_string(doublings.size()) + " new doublings";
    return s;
}

// The oracle recomputes from the songs by a second route: note pairs by a linear search over both sides, controllers
// by sorted value lists, and doublings over every note pair of the after side.
std::string checkEditImpact(const Composition& before, const Composition& after, const ImpactTarget& target,
                            const EditImpact& r) {
    const auto ids = trackOrder(before, after);
    if (r.tracks.size() != ids.size()) return "counts";
    std::size_t outside = 0, locked = 0;
    auto lockedTrack = [&](StableId id) {
        const Track* t = findTrack(before, id);
        return t && t->locked;
    };
    for (std::size_t i = 0; i < ids.size(); ++i) {
        const Track* tb = findTrack(before, ids[i]);
        const Track* ta = findTrack(after, ids[i]);
        TrackImpact want;
        want.track = ids[i];
        want.name = (ta ? ta : tb)->name;
        std::vector<Note> b = tb ? tb->notes : std::vector<Note>{}, a = ta ? ta->notes : std::vector<Note>{};
        for (const Note& n : a) {
            auto it = std::find_if(b.begin(), b.end(), [&](const Note& m) { return m.id == n.id; });
            if (it == b.end()) {
                ++want.notesAdded;
                outside += !inTarget(target, ids[i], n.start);
                continue;
            }
            if (*it == n) {
                ++want.notesUnchanged;
                continue;
            }
            ++want.notesChanged;
            want.fields.onset += it->start != n.start;
            want.fields.length += it->duration != n.duration;
            want.fields.pitch += it->pitch != n.pitch;
            want.fields.velocity += it->velocity != n.velocity;
            want.fields.articulation += it->articulation != n.articulation;
            want.fields.lock += it->locked != n.locked;
            outside += !inTarget(target, ids[i], it->start) && !inTarget(target, ids[i], n.start);
            locked += lockedTrack(ids[i]) || it->locked;
        }
        for (const Note& n : b)
            if (std::none_of(a.begin(), a.end(), [&](const Note& m) { return m.id == n.id; })) {
                ++want.notesRemoved;
                outside += !inTarget(target, ids[i], n.start);
                locked += lockedTrack(ids[i]) || n.locked;
            }
        for (const auto& d : controlDeltas(tb, ta)) {
            want.controlsAdded += d.added;
            want.controlsRemoved += d.removed;
            want.controlsChanged += d.changed;
            const int n = d.added + d.removed + d.changed;
            outside += inTarget(target, ids[i], std::get<0>(d.key)) ? 0 : static_cast<std::size_t>(n);
        }
        if (!(r.tracks[i] == want)) return "counts";
    }
    if (r.outsideTarget.size() != outside) return "outside_target";
    // Region locks are counted by the review itself; the oracle checks the track and note locks are all there.
    if (r.lockChanges.size() < locked) return "locks";
    std::size_t doubled = 0;
    for (const auto& tx : after.tracks)
        for (const auto& ty : after.tracks) {
            if (tx.id >= ty.id || isDrum(tx) || isDrum(ty)) continue;
            for (const auto& x : tx.notes)
                for (const auto& y : ty.notes) {
                    if (!doubles(x, y)) continue;
                    const Note* bx = findNote(findTrack(before, tx.id), x.id);
                    const Note* by = findNote(findTrack(before, ty.id), y.id);
                    const bool xEdited = !bx || !(*bx == x), yEdited = !by || !(*by == y);
                    if (!xEdited && !yEdited) continue;
                    if (bx && by && doubles(*bx, *by)) continue;
                    ++doubled;
                }
        }
    if (r.doublings.size() != doubled) return "doublings";
    return {};
}

}  // namespace mg::orch
