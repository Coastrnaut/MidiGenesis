#include "midigenesis/orchestration/variant_binding.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <tuple>

#include "midigenesis/core/region_locks.h"
#include "midigenesis/mgl/semantic.h"

namespace mg::orch {
namespace {

bool inScopeTrack(const BindingScope& s, const std::string& name) {
    return s.tracks.empty() || std::find(s.tracks.begin(), s.tracks.end(), name) != s.tracks.end();
}

Tick scopeStart(const Composition& c, const BindingScope& s) { return c.timeMap.barToTick(std::max(0, s.fromBar - 1)); }
Tick scopeEnd(const Composition& c, const BindingScope& s) { return c.timeMap.barToTick(std::max(0, s.toBar)); }

struct ScopedNote {
    std::string track;
    const Note* note;
};

std::vector<ScopedNote> scopedNotes(const Composition& c, const BindingScope& s) {
    std::vector<ScopedNote> out;
    const Tick from = scopeStart(c, s), to = scopeEnd(c, s);
    for (const auto& t : c.tracks) {
        if (!inScopeTrack(s, t.name)) continue;
        for (const auto& n : t.notes)
            if (n.start >= from && n.start < to) out.push_back({t.name, &n});
    }
    return out;
}

// The share of notes that differ. A note is the same when its track, pitch, start and length are, whatever its id: the ids of
// new notes only say in which order a variant wrote them. A changed note counts once, not as one gone and one new.
double differenceShare(const Composition& a, const Composition& b, const BindingScope& s) {
    const auto na = scopedNotes(a, s), nb = scopedNotes(b, s);
    if (na.empty() && nb.empty()) return 0.0;
    std::map<std::string, std::map<std::tuple<int, Tick, Tick>, int>> open;  // track -> note -> how many more `a` has
    for (const auto& n : na) ++open[n.track][{n.note->pitch, n.note->start, n.note->duration}];
    for (const auto& n : nb) --open[n.track][{n.note->pitch, n.note->start, n.note->duration}];
    std::size_t differ = 0;
    for (const auto& [track, notes] : open) {
        std::size_t onlyA = 0, onlyB = 0;
        for (const auto& [note, more] : notes) (more > 0 ? onlyA : onlyB) += static_cast<std::size_t>(std::abs(more));
        differ += std::max(onlyA, onlyB);
    }
    return static_cast<double>(differ) / static_cast<double>(std::max(na.size(), nb.size()));
}

// What a plan field or a range holds: one track over some bars.
struct Held {
    std::string track;
    int fromBar = 1, toBar = 1;
};

// One track of many does not hold two variants together: like a lock, the held parts have at least half of the scope's
// notes. A scope without notes has nothing to count, so every one of its tracks must be held.
bool holdsScope(const Composition& base, const BindingScope& s, const std::vector<Held>& held) {
    if (held.empty()) return false;
    const auto notes = scopedNotes(base, s);
    if (notes.empty())
        return std::all_of(base.tracks.begin(), base.tracks.end(), [&](const Track& t) {
            return !inScopeTrack(s, t.name) || std::any_of(held.begin(), held.end(), [&](const Held& h) { return h.track == t.name; });
        });
    const auto n = std::count_if(notes.begin(), notes.end(), [&](const ScopedNote& sn) {
        const int bar = base.timeMap.tickToBar(sn.note->start).bar + 1;
        return std::any_of(held.begin(), held.end(), [&](const Held& h) { return h.track == sn.track && bar >= h.fromBar && bar <= h.toBar; });
    });
    return static_cast<double>(n) >= kLockShare * static_cast<double>(notes.size());
}

std::string barsText(int from, int to) { return from == to ? "bar " + std::to_string(from) : "bars " + std::to_string(from) + "-" + std::to_string(to); }

std::optional<BindingConstraint> lockBinding(const Composition& base, const BindingScope& s) {
    const auto notes = scopedNotes(base, s);
    if (notes.empty()) return std::nullopt;
    std::vector<RegionLock> locks;
    if (auto rl = regionLocksOf(base); rl.ok()) locks = std::move(rl).take();
    for (auto& l : lockedSectionRegions(base)) locks.push_back(std::move(l));
    std::map<std::string, const Track*> byName;
    for (const auto& t : base.tracks) byName[t.name] = &t;
    std::size_t locked = 0;
    for (const auto& sn : notes) {
        const Track* t = byName[sn.track];
        bool l = sn.note->locked || (t && t->locked);
        for (const auto& r : locks) {
            if (l) break;
            if ((r.kinds & kRegionNotes) && t && regionLockCovers(r, t->id) && noteSoundsIn(*sn.note, r)) l = true;
        }
        if (l) ++locked;
    }
    if (static_cast<double>(locked) < kLockShare * static_cast<double>(notes.size())) return std::nullopt;
    return BindingConstraint{"lock",
                             std::to_string(locked) + " of " + std::to_string(notes.size()) + " notes in " + barsText(s.fromBar, s.toBar) +
                                 " are locked",
                             s.fromBar, s.toBar};
}

std::optional<BindingConstraint> planBinding(const Composition& base, const std::optional<mgl::Document>& plan, const BindingScope& s) {
    if (!plan) return std::nullopt;
    std::vector<Held> held;
    std::optional<BindingConstraint> first;  // the one that is named
    const auto add = [&](const std::string& track, int from, int to, const std::string& detail) {
        held.push_back({track, from, to});
        if (!first) first = BindingConstraint{"plan_field", detail, from, to};
    };
    for (const auto& t : plan->tracks) {
        if (!inScopeTrack(s, t.name)) continue;
        for (const auto& o : t.overrides) {
            std::string detail;
            if (o.theme) detail = t.name + " plays theme " + *o.theme + " in " + o.section;
            else if (!o.anchors.empty())
                detail = t.name + " keeps " + std::to_string(o.anchors.size()) + (o.anchors.size() == 1 ? " anchor note in " : " anchor notes in ") + o.section;
            else if (o.variation && *o.variation == 0.0) detail = t.name + " has variation 0 in " + o.section;
            if (detail.empty()) continue;
            for (const auto& sec : base.sections) {
                const int from = std::max(sec.startBar + 1, s.fromBar), to = std::min(sec.startBar + sec.bars, s.toBar);
                if (sec.label == o.section && from <= to) add(t.name, from, to, detail);
            }
        }
        if (t.theme) add(t.name, s.fromBar, s.toBar, t.name + " plays theme " + *t.theme);
        else if (t.variation && *t.variation == 0.0) add(t.name, s.fromBar, s.toBar, t.name + " has variation 0");
    }
    return holdsScope(base, s, held) ? first : std::nullopt;
}

std::optional<int> pitchOf(const std::string& text) {
    auto p = mgl::pitchToMidi(text);
    if (!p.ok()) return std::nullopt;
    return p.value();
}

std::optional<BindingConstraint> rangeBinding(const Composition& base, const std::optional<mgl::Document>& plan,
                                              const std::vector<IntentConstraint>& constraints, const BindingScope& s) {
    std::vector<Held> held;
    std::optional<BindingConstraint> first;  // the one that is named
    const auto narrow = [&](const std::string& track, const std::string& lowText, const std::string& highText) {
        const auto lo = pitchOf(lowText), hi = pitchOf(highText);
        if (!lo || !hi || *hi < *lo) return;  // unreadable: ignored, never guessed
        const int span = *hi - *lo;
        if (span > kNarrowSpan) return;
        held.push_back({track, s.fromBar, s.toBar});
        if (!first)
            first = BindingConstraint{"range", track + " may use " + lowText + "-" + highText + " (" + std::to_string(span) + (span == 1 ? " semitone)" : " semitones)"),
                                      s.fromBar, s.toBar};
    };
    for (const auto& c : constraints) {
        if (c.kind != ConstraintKind::Range) continue;
        const auto space = c.value.rfind(' ');  // a track name may have spaces
        if (space == std::string::npos) continue;
        const std::string track = c.value.substr(0, space);
        const std::string range = c.value.substr(space + 1);
        if (!inScopeTrack(s, track)) continue;
        for (auto dash = range.find('-', 1); dash != std::string::npos; dash = range.find('-', dash + 1))
            if (pitchOf(range.substr(0, dash)) && pitchOf(range.substr(dash + 1))) {  // C-1-G2: the dash between two pitches
                narrow(track, range.substr(0, dash), range.substr(dash + 1));
                break;
            }
    }
    if (plan)
        for (const auto& t : plan->tracks)
            if (inScopeTrack(s, t.name) && t.registerLow && t.registerHigh) narrow(t.name, *t.registerLow, *t.registerHigh);
    return holdsScope(base, s, held) ? first : std::nullopt;
}

std::string percent(double share) {
    const long p = std::lround(share * 100.0);
    return p == 0 && share > 0 ? "less than 1%" : std::to_string(p) + "%";
}

std::string kindText(const std::string& kind) { return kind == "plan_field" ? "plan field" : kind; }

}  // namespace

// Variants are numbered from 1 for a person, as the window lists them.
std::string NearPair::text() const {
    std::string t = "variants " + std::to_string(a + 1) + " and " + std::to_string(b + 1) + " are nearly identical (" + percent(share) + " of notes differ)";
    if (bound.empty()) return t + "; no lock, plan field or range explains it";
    t += "; bound by ";
    for (std::size_t i = 0; i < bound.size(); ++i) t += (i ? "; " : "") + kindText(bound[i].kind) + " (" + bound[i].detail + ")";
    return t;
}

std::vector<NearPair> variantBinding(const BindingInput& in) {
    std::vector<std::pair<int, const Composition*>> vs;
    for (const auto& [i, c] : in.variants) vs.emplace_back(i, &c);
    std::sort(vs.begin(), vs.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
    std::map<int, std::string> cand(in.candidates.begin(), in.candidates.end());
    std::vector<BindingConstraint> bound;
    bool computed = false;
    std::vector<NearPair> out;
    for (std::size_t x = 0; x < vs.size(); ++x)
        for (std::size_t y = x + 1; y < vs.size(); ++y) {
            const auto ca = cand.find(vs[x].first), cb = cand.find(vs[y].first);
            const bool same = ca != cand.end() && cb != cand.end() && ca->second == cb->second;
            const double share = same ? 0.0 : differenceShare(*vs[x].second, *vs[y].second, in.scope);
            if (share > kNearShare) continue;
            if (!computed) {  // the constraints belong to the base, the same for every pair
                if (auto l = lockBinding(in.base, in.scope)) bound.push_back(*l);
                if (auto p = planBinding(in.base, in.plan, in.scope)) bound.push_back(*p);
                if (auto r = rangeBinding(in.base, in.plan, in.constraints, in.scope)) bound.push_back(*r);
                computed = true;
            }
            out.push_back(NearPair{vs[x].first, vs[y].first, share, bound});
        }
    return out;
}

Json nearPairsJson(const std::vector<NearPair>& pairs) {
    Json arr = Json::array();
    for (const auto& p : pairs) {
        Json o = Json::object();
        o["a"] = p.a;
        o["b"] = p.b;
        o["share"] = p.share;
        Json b = Json::array();
        for (const auto& c : p.bound) {
            Json e = Json::object();
            e["kind"] = c.kind;
            e["detail"] = c.detail;
            e["fromBar"] = c.fromBar;
            e["toBar"] = c.toBar;
            b.push(e);
        }
        o["bound"] = b;
        arr.push(o);
    }
    return arr;
}

}  // namespace mg::orch
