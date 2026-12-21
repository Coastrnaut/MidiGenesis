// MG-638 whole-mix register planner, score part. Contract: specs/638-mg-638-whole-mix-register-planner/contracts.
#include "midigenesis/arrange/register_planner.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <tuple>

#include "midigenesis/theory/low_tuning.h"
#include "midigenesis/theory/theory.h"

namespace mg::arrange {
namespace {

constexpr int kShifts[] = {0, -12, 12, -24, 24};  // tried in this order; ties keep the earlier (smaller) move
constexpr int kMaxRelative = 48;                   // |shift_b - shift_a| <= 48
constexpr int kDeltaSlots = 2 * kMaxRelative / 12 + 1;
constexpr int kCollisionSemitones = 2;             // analysis.cpp: std::abs(x.pitch - y.pitch) <= 2

int slotOf(int delta) { return delta / 12 + kMaxRelative / 12; }

struct Masks {
    // For pitched track a, note i, other pitched track b: bit s set when note i collides with b after b moves by
    // (s - 4) * 12 semitones relative to a.
    std::vector<std::vector<std::vector<std::uint16_t>>> m;  // [a][i][b]
};

Masks buildMasks(const std::vector<const Track*>& ts) {
    Masks out;
    out.m.resize(ts.size());
    std::vector<std::vector<const Note*>> sorted(ts.size());
    for (std::size_t t = 0; t < ts.size(); ++t) {
        for (const auto& n : ts[t]->notes) sorted[t].push_back(&n);
        std::stable_sort(sorted[t].begin(), sorted[t].end(), [](const Note* x, const Note* y) { return x->start < y->start; });
    }
    for (std::size_t a = 0; a < ts.size(); ++a) {
        out.m[a].assign(ts[a]->notes.size(), std::vector<std::uint16_t>(ts.size(), 0));
        for (std::size_t i = 0; i < ts[a]->notes.size(); ++i) {
            const Note& x = ts[a]->notes[i];
            for (std::size_t b = 0; b < ts.size(); ++b) {
                if (a == b) continue;
                std::uint16_t bits = 0;
                for (const Note* y : sorted[b]) {
                    if (y->start >= x.end()) break;
                    if (!(x.start < y->end())) continue;
                    const int d = y->pitch - x.pitch;
                    for (int s = 0; s < kDeltaSlots; ++s) {
                        const int delta = (s - kMaxRelative / 12) * 12;
                        if (std::abs(d + delta) <= kCollisionSemitones) bits = static_cast<std::uint16_t>(bits | (1u << s));
                    }
                }
                out.m[a][i][b] = bits;
            }
        }
    }
    return out;
}

// Colliding notes for a shift vector; optional per-pair counts (a<b: notes of a in b, notes of b in a).
std::size_t countColliding(const Masks& mk, const std::vector<int>& shift, std::map<std::pair<std::size_t, std::size_t>, std::pair<std::size_t, std::size_t>>* pairs) {
    std::size_t total = 0;
    for (std::size_t a = 0; a < mk.m.size(); ++a)
        for (const auto& row : mk.m[a]) {
            bool hit = false;
            for (std::size_t b = 0; b < row.size(); ++b) {
                if (a == b || row[b] == 0) continue;
                const int delta = shift[b] - shift[a];
                if (row[b] & (1u << slotOf(delta))) {
                    hit = true;
                    if (!pairs) break;
                    auto& p = (*pairs)[{std::min(a, b), std::max(a, b)}];
                    (a < b ? p.first : p.second) += 1;
                }
            }
            total += hit ? 1 : 0;
        }
    return total;
}

RegisterBand rangeOf(const Track& t, int shift = 0) {
    RegisterBand b{128, -1};
    for (const auto& n : t.notes) { b.low = std::min(b.low, n.pitch + shift); b.high = std::max(b.high, n.pitch + shift); }
    return b.valid() ? b : RegisterBand{};
}

int medianPitch(const Track& t, int shift) {
    std::vector<int> p;
    for (const auto& n : t.notes) p.push_back(n.pitch);
    if (p.empty()) return 0;
    std::nth_element(p.begin(), p.begin() + static_cast<std::ptrdiff_t>(p.size() / 2), p.end());
    return p[p.size() / 2] + shift;
}

bool shiftFits(const Composition& song, const Track& t, int shift) {
    if (shift == 0) return true;
    const auto& prof = *theory::instrumentInSong(song, t.role, t.program).profile;
    for (const auto& n : t.notes) {
        const int p = n.pitch + shift;
        if (p < std::max(0, prof.low) || p > std::min(127, prof.high)) return false;
    }
    return true;
}

// Bass parts sound at or below every other pitched part's median (checked only when true at the start).
bool bassLowest(const std::vector<const Track*>& ts, const std::vector<int>& shift) {
    for (std::size_t a = 0; a < ts.size(); ++a) {
        if (ts[a]->role != TrackRole::Bass) continue;
        const int m = medianPitch(*ts[a], shift[a]);
        for (std::size_t b = 0; b < ts.size(); ++b)
            if (ts[b]->role != TrackRole::Bass && medianPitch(*ts[b], shift[b]) < m) return false;
    }
    return true;
}


CollisionStats statsFor(std::size_t pitchedNotes, const Masks& mk, const std::vector<int>& shift, const std::vector<std::size_t>& index) {
    CollisionStats s;
    s.pitchedNotes = pitchedNotes;
    std::map<std::pair<std::size_t, std::size_t>, std::pair<std::size_t, std::size_t>> pairs;
    s.collidingNotes = countColliding(mk, shift, &pairs);
    s.rate = pitchedNotes ? double(s.collidingNotes) / double(pitchedNotes) : 0.0;
    for (const auto& [ab, n] : pairs) {
        PairCollision p;
        p.a = index[ab.first];
        p.b = index[ab.second];
        p.notesAinB = n.first;
        p.notesBinA = n.second;
        s.pairs.push_back(p);
    }
    return s;
}

}  // namespace

const std::vector<RegisterLane>& registerLanes() {
    static const std::vector<RegisterLane> lanes{{"low", {28, 45}}, {"mid", {43, 67}}, {"melody", {60, 84}}, {"high", {79, 93}}};
    return lanes;
}

const RegisterLane& lane(const std::string& id) {
    for (const auto& l : registerLanes())
        if (l.id == id) return l;
    return registerLanes()[1];
}

const RegisterLane& laneForRole(TrackRole role) {
    switch (role) {
        case TrackRole::Bass: return lane("low");
        case TrackRole::Lead:
        case TrackRole::Winds:
        case TrackRole::Brass: return lane("melody");
        case TrackRole::Arpeggio: return lane("high");
        default: return lane("mid");
    }
}

CollisionStats registerCollisions(const Composition& c) {
    std::vector<const Track*> ts;
    std::vector<std::size_t> index;
    std::size_t notes = 0;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (isPitchedTrack(c.tracks[i])) { ts.push_back(&c.tracks[i]); index.push_back(i); notes += c.tracks[i].notes.size(); }
    const Masks mk = buildMasks(ts);
    return statsFor(notes, mk, std::vector<int>(ts.size(), 0), index);
}

SectionBreakdown registerCollisionsBySection(const Composition& c) {
    std::vector<const Track*> ts;
    for (const auto& t : c.tracks)
        if (isPitchedTrack(t)) ts.push_back(&t);
    const Masks mk = buildMasks(ts);
    const int zero = slotOf(0);
    SectionBreakdown out;
    std::vector<std::pair<Tick, Tick>> spans;
    for (const auto& s : c.sections) {
        SectionCollisions sc;
        sc.section = s.label;
        out.sections.push_back(std::move(sc));
        spans.emplace_back(c.timeMap.barToTick(s.startBar), c.timeMap.barToTick(s.startBar + s.bars));
    }
    std::vector<std::map<std::pair<std::size_t, std::size_t>, std::size_t>> pairs(spans.size());
    for (std::size_t a = 0; a < ts.size(); ++a)
        for (std::size_t i = 0; i < ts[a]->notes.size(); ++i) {
            const Tick start = ts[a]->notes[i].start;
            std::size_t k = spans.size();
            for (std::size_t j = 0; j < spans.size(); ++j)
                if (start >= spans[j].first && start < spans[j].second) { k = j; break; }
            bool hit = false;
            for (std::size_t b = 0; b < ts.size(); ++b) {
                if (a == b || !(mk.m[a][i][b] & (1u << zero))) continue;
                hit = true;
                if (k < spans.size()) pairs[k][{std::min(a, b), std::max(a, b)}] += 1;
            }
            if (k < spans.size()) {
                ++out.sections[k].pitchedNotes;
                out.sections[k].collidingNotes += hit ? 1 : 0;
            } else if (hit) {
                ++out.outsideSections;
            }
        }
    for (std::size_t k = 0; k < out.sections.size(); ++k) {
        auto& sc = out.sections[k];
        sc.rate = sc.pitchedNotes ? double(sc.collidingNotes) / double(sc.pitchedNotes) : 0.0;
        for (const auto& [ab, n] : pairs[k]) sc.pairs.push_back({ts[ab.first]->name, ts[ab.second]->name, n});
        std::stable_sort(sc.pairs.begin(), sc.pairs.end(), [](const SectionPairCollision& x, const SectionPairCollision& y) {
            if (x.notes != y.notes) return x.notes > y.notes;
            return std::tie(x.a, x.b) < std::tie(y.a, y.b);
        });
        if (sc.pairs.size() > kMaxSectionPairs) sc.pairs.resize(kMaxSectionPairs);
    }
    return out;
}

Json sectionBreakdownJson(const SectionBreakdown& b) {
    JsonArray arr;
    for (const auto& s : b.sections) {
        Json e = Json::object();
        e["section"] = Json(s.section);
        e["pitchedNotes"] = Json(static_cast<std::int64_t>(s.pitchedNotes));
        e["collidingNotes"] = Json(static_cast<std::int64_t>(s.collidingNotes));
        e["rate"] = Json(s.rate);
        JsonArray ps;
        for (const auto& p : s.pairs) {
            Json q = Json::object();
            q["a"] = Json(p.a);
            q["b"] = Json(p.b);
            q["notes"] = Json(static_cast<std::int64_t>(p.notes));
            ps.push_back(std::move(q));
        }
        e["pairs"] = Json(std::move(ps));
        arr.push_back(std::move(e));
    }
    return Json(std::move(arr));
}

std::vector<OverlapFlag> scoreOverlaps(const Composition& c, const CollisionStats& stats) {
    std::vector<OverlapFlag> out;
    for (const auto& p : stats.pairs) {
        if (p.a >= c.tracks.size() || p.b >= c.tracks.size() || p.total() == 0) continue;
        const Track& ta = c.tracks[p.a];
        const Track& tb = c.tracks[p.b];
        OverlapFlag f;
        f.a = ta.name;
        f.b = tb.name;
        f.bandA = rangeOf(ta);
        f.bandB = rangeOf(tb);
        f.overlapSemitones = std::max(0, std::min(f.bandA.high, f.bandB.high) - std::max(f.bandA.low, f.bandB.low));
        f.collidingNotes = p.total();
        for (const auto& s : c.sections) {
            const Tick s0 = c.timeMap.barToTick(s.startBar), s1 = c.timeMap.barToTick(s.startBar + s.bars);
            auto sounds = [&](const Track& t) {
                return std::any_of(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start < s1 && n.end() > s0; });
            };
            if (sounds(ta) && sounds(tb)) f.sections.push_back(s.label);
        }
        f.hint = "move one part by an octave into its own band, or mute one of them where both play";
        out.push_back(std::move(f));
    }
    std::stable_sort(out.begin(), out.end(), [](const OverlapFlag& x, const OverlapFlag& y) {
        if (x.collidingNotes != y.collidingNotes) return x.collidingNotes > y.collidingNotes;
        return std::tie(x.a, x.b) < std::tie(y.a, y.b);
    });
    if (out.size() > kMaxOverlapFlags) out.resize(kMaxOverlapFlags);
    return out;
}

ScoreRegisterPlan planScoreRegisters(const Composition& c, const ScorePlanOptions& options) {
    ScoreRegisterPlan plan;
    std::vector<const Track*> ts;
    std::vector<std::size_t> index;
    std::size_t notes = 0;
    for (std::size_t i = 0; i < c.tracks.size(); ++i)
        if (isPitchedTrack(c.tracks[i]) && !c.tracks[i].notes.empty()) {
            ts.push_back(&c.tracks[i]);
            index.push_back(i);
            notes += c.tracks[i].notes.size();
        }
    const Masks mk = buildMasks(ts);
    std::vector<int> shift(ts.size(), 0);
    std::vector<char> fixed(ts.size(), 0);
    for (std::size_t k = 0; k < ts.size(); ++k) {
        ScoreTrackPlan tp;
        tp.track = index[k];
        tp.name = ts[k]->name;
        tp.role = ts[k]->role;
        tp.lane = laneForRole(tp.role).id;
        tp.laneBand = laneForRole(tp.role).band;
        tp.current = rangeOf(*ts[k]);
        if (options.respectLocks && ts[k]->locked) { tp.fixed = true; tp.fixedReason = "track locked"; }
        else if (options.respectLocks && std::any_of(ts[k]->notes.begin(), ts[k]->notes.end(), [](const Note& n) { return n.locked; })) {
            tp.fixed = true;
            tp.fixedReason = "has locked notes";
        }
        fixed[k] = tp.fixed ? 1 : 0;
        plan.tracks.push_back(std::move(tp));
    }
    const std::size_t start = countColliding(mk, shift, nullptr);
    const bool keepBass = bassLowest(ts, shift);
    std::size_t best = start;
    for (int pass = 0; pass < std::max(1, options.maxPasses) && best > 0; ++pass) {
        bool improved = false;
        for (std::size_t k = 0; k < ts.size(); ++k) {
            if (fixed[k]) continue;
            const int keep = shift[k];
            int chosen = keep;
            for (int s : kShifts) {
                if (s == keep || !shiftFits(c, *ts[k], s)) continue;
                if (s != 0) {
                    const RegisterBand w = roleWindow(ts[k]->role);
                    const int m = medianPitch(*ts[k], s);
                    if (m < w.low || m > w.high) continue;
                }
                shift[k] = s;
                if (keepBass && !bassLowest(ts, shift)) continue;
                const std::size_t n = countColliding(mk, shift, nullptr);
                if (n < best) { best = n; chosen = s; }
            }
            shift[k] = chosen;
            improved = improved || chosen != keep;
        }
        if (!improved) break;
    }
    plan.before = statsFor(notes, mk, std::vector<int>(ts.size(), 0), index);
    plan.after = statsFor(notes, mk, shift, index);
    plan.changed = plan.after.collidingNotes < plan.before.collidingNotes;
    if (!plan.changed) {
        std::fill(shift.begin(), shift.end(), 0);
        plan.after = plan.before;
    }
    for (std::size_t k = 0; k < ts.size(); ++k) {
        auto& tp = plan.tracks[k];
        tp.shift = shift[k];
        tp.suggested = rangeOf(*ts[k], shift[k]);
        if (tp.fixed) tp.reason = "kept: " + tp.fixedReason;
        else if (tp.shift == 0) tp.reason = "kept: no octave move lowers collisions further";
        else tp.reason = std::string("moved ") + (tp.shift > 0 ? "up " : "down ") + std::to_string(std::abs(tp.shift) / 12) +
                         (std::abs(tp.shift) == 12 ? " octave" : " octaves") + " out of the band it shared";
    }
    plan.overlapsBefore = scoreOverlaps(c, plan.before);
    plan.overlapsAfter = scoreOverlaps(applyScoreRegisterPlan(c, plan), plan.after);
    return plan;
}

Composition applyScoreRegisterPlan(const Composition& c, const ScoreRegisterPlan& plan) {
    Composition out = c;
    for (const auto& tp : plan.tracks) {
        if (tp.shift == 0 || tp.fixed || tp.track >= out.tracks.size()) continue;
        for (auto& n : out.tracks[tp.track].notes) n.pitch = std::clamp(n.pitch + tp.shift, 0, 127);
    }
    return out;
}

Json overlapJson(const OverlapFlag& f) {
    Json j = Json::object();
    j["a"] = Json(f.a);
    j["b"] = Json(f.b);
    j["bandA"] = Json(bandText(f.bandA));
    j["bandB"] = Json(bandText(f.bandB));
    j["overlap"] = Json(f.overlapSemitones);
    JsonArray secs;
    for (const auto& s : f.sections) secs.push_back(Json(s));
    j["sections"] = Json(std::move(secs));
    j["collidingNotes"] = Json(static_cast<std::int64_t>(f.collidingNotes));
    j["hint"] = Json(f.hint);
    return j;
}

namespace {
Json statsJson(const CollisionStats& s) {
    Json j = Json::object();
    j["pitchedNotes"] = Json(static_cast<std::int64_t>(s.pitchedNotes));
    j["collidingNotes"] = Json(static_cast<std::int64_t>(s.collidingNotes));
    j["rate"] = Json(s.rate);
    return j;
}
}  // namespace

Json scoreRegisterPlanJson(const ScoreRegisterPlan& plan) {
    Json j = Json::object();
    j["changed"] = Json(plan.changed);
    j["before"] = statsJson(plan.before);
    j["after"] = statsJson(plan.after);
    JsonArray tracks;
    for (const auto& t : plan.tracks) {
        Json e = Json::object();
        e["name"] = Json(t.name);
        e["role"] = Json(roleName(t.role));
        e["lane"] = Json(t.lane);
        e["laneBand"] = Json(bandText(t.laneBand));
        e["current"] = Json(bandText(t.current));
        e["suggested"] = Json(bandText(t.suggested));
        e["shift"] = Json(t.shift);
        e["fixed"] = Json(t.fixed);
        e["fixedReason"] = Json(t.fixedReason);
        e["reason"] = Json(t.reason);
        tracks.push_back(std::move(e));
    }
    j["tracks"] = Json(std::move(tracks));
    JsonArray ob, oa;
    for (const auto& f : plan.overlapsBefore) ob.push_back(overlapJson(f));
    for (const auto& f : plan.overlapsAfter) oa.push_back(overlapJson(f));
    j["overlapsBefore"] = Json(std::move(ob));
    j["overlapsAfter"] = Json(std::move(oa));
    return j;
}

}  // namespace mg::arrange
