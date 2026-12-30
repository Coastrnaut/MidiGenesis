// MG-3485: three-list comparison (see include/midigenesis/workspace/three_list_diff.h).
#include "midigenesis/workspace/three_list_diff.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <tuple>

#include "midigenesis/theory/theory.h"

namespace mg::ws {
namespace {

struct Located {
    const Note* note = nullptr;
    StableId track = 0;
};

std::map<StableId, Located> notesById(const Composition& c) {
    std::map<StableId, Located> out;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) out[n.id] = {&n, t.id};
    return out;
}

// Bar lines inside the note: each one is a tie in the written score.
int barLinesInside(const Composition& c, const Note& n) {
    if (n.duration <= 0) return 0;
    return c.timeMap.tickToBar(n.end() - 1).bar - c.timeMap.tickToBar(n.start).bar;
}

std::string fromTo(long long a, long long b) { return std::to_string(a) + " -> " + std::to_string(b); }
std::string keyText(const KeySignature& k) { return theory::spellPitchClass(k.tonic, theory::keyPrefersFlats(k.tonic, k.scale)) + " " + k.scale; }  // MG-5358: by name

void sortList(std::vector<ListEntry>& l) {
    std::sort(l.begin(), l.end(), [](const ListEntry& a, const ListEntry& b) {
        return std::tie(a.note, a.track, a.field, a.text) < std::tie(b.note, b.track, b.field, b.text);
    });
}

bool sameTempos(const TimeMap& a, const TimeMap& b) {
    const auto &x = a.tempos(), &y = b.tempos();
    return x.size() == y.size() && std::equal(x.begin(), x.end(), y.begin(), [](const TempoChange& p, const TempoChange& q) {
               return p.tick == q.tick && p.microsPerQuarter == q.microsPerQuarter;
           });
}
bool sameMeters(const TimeMap& a, const TimeMap& b) {
    const auto &x = a.meters(), &y = b.meters();
    return x.size() == y.size() && std::equal(x.begin(), x.end(), y.begin(), [](const MeterChange& p, const MeterChange& q) {
               return p.bar == q.bar && p.numerator == q.numerator && p.denominator == q.denominator;
           });
}

}  // namespace

std::string ThreeListDiff::summary() const {
    return "notes " + std::to_string(notes.size()) + ", notation " + std::to_string(notation.size()) + ", expression " +
           std::to_string(expression.size());
}

Tick smallTimingTolerance(const Composition& c) { return std::max<Tick>(1, c.timeMap.ppq() / 16); }

ThreeListDiff compareThreeLists(const Composition& from, const Composition& to) {
    ThreeListDiff d;
    const Tick tol = smallTimingTolerance(to);
    const auto before = notesById(from), after = notesById(to);
    for (const auto& [id, a] : before)
        if (!after.count(id)) d.notes.push_back({"removed", id, a.track, "pitch " + std::to_string(a.note->pitch) + " at tick " + std::to_string(a.note->start)});
    for (const auto& [id, b] : after) {
        const auto it = before.find(id);
        if (it == before.end()) {
            d.notes.push_back({"added", id, b.track, "pitch " + std::to_string(b.note->pitch) + " at tick " + std::to_string(b.note->start)});
            continue;
        }
        const Note &x = *it->second.note, &y = *b.note;
        bool placed = true;  // start, length and track unchanged: ties may be compared
        if (x.pitch != y.pitch) d.notes.push_back({"pitch", id, b.track, fromTo(x.pitch, y.pitch)});
        if (it->second.track != b.track) {
            d.notes.push_back({"track", id, b.track, fromTo(static_cast<long long>(it->second.track), static_cast<long long>(b.track))});
            placed = false;
        }
        for (const auto& [field, small, va, vb] : {std::tuple{"start", "timing_start", x.start, y.start}, std::tuple{"duration", "timing_duration", x.duration, y.duration}}) {
            if (va == vb) continue;
            placed = false;
            const bool within = std::llabs(static_cast<long long>(vb - va)) <= static_cast<long long>(tol) && x.pitch == y.pitch && it->second.track == b.track;
            (within ? d.expression : d.notes).push_back({within ? small : field, id, b.track, fromTo(va, vb)});
        }
        if (x.velocity != y.velocity) d.expression.push_back({"velocity", id, b.track, fromTo(x.velocity, y.velocity)});
        if (x.releaseVelocity != y.releaseVelocity) d.expression.push_back({"release_velocity", id, b.track, fromTo(x.releaseVelocity, y.releaseVelocity)});
        if (x.articulation != y.articulation)
            d.expression.push_back({"articulation", id, b.track, fromTo(static_cast<int>(x.articulation), static_cast<int>(y.articulation))});
        if (placed) {
            const int ta = barLinesInside(from, x), tb = barLinesInside(to, y);
            if (ta != tb) d.notation.push_back({"ties", id, b.track, fromTo(ta, tb)});
        }
    }
    // Controllers per track (tracks matched by id).
    std::map<StableId, const Track*> tracksBefore;
    for (const auto& t : from.tracks) tracksBefore[t.id] = &t;
    for (const auto& t : to.tracks) {
        const auto it = tracksBefore.find(t.id);
        const std::size_t was = it == tracksBefore.end() ? 0 : it->second->controls.size();
        if (it == tracksBefore.end() ? !t.controls.empty() : it->second->controls != t.controls)
            d.expression.push_back({"controllers", 0, t.id, "events " + fromTo(static_cast<long long>(was), static_cast<long long>(t.controls.size()))});
    }
    for (const auto& t : from.tracks)
        if (std::none_of(to.tracks.begin(), to.tracks.end(), [&t](const Track& u) { return u.id == t.id; }) && !t.controls.empty())
            d.expression.push_back({"controllers", 0, t.id, "events " + fromTo(static_cast<long long>(t.controls.size()), 0)});
    // Song settings.
    if (!(from.key == to.key)) d.notation.push_back({"key", 0, 0, keyText(from.key) + " -> " + keyText(to.key)});
    if (from.keyChanges != to.keyChanges)
        d.notation.push_back({"key_changes", 0, 0, fromTo(static_cast<long long>(from.keyChanges.size()), static_cast<long long>(to.keyChanges.size()))});
    if (!sameMeters(from.timeMap, to.timeMap))
        d.notation.push_back({"meters", 0, 0, fromTo(static_cast<long long>(from.timeMap.meters().size()), static_cast<long long>(to.timeMap.meters().size()))});
    if (!sameTempos(from.timeMap, to.timeMap))
        d.expression.push_back({"tempos", 0, 0, fromTo(static_cast<long long>(from.timeMap.tempos().size()), static_cast<long long>(to.timeMap.tempos().size()))});
    sortList(d.notes);
    sortList(d.notation);
    sortList(d.expression);
    return d;
}

}  // namespace mg::ws
