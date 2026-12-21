// MG-1546 strategies written for brass, guitar and winds (see family_strategies.h). Original implementation of general
// practice; rules in specs/1546-mg-1546-lab-tool-studio-lab-musician-create/contracts/family-strategies.md.
#include "midigenesis/generators/family_strategies.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <optional>
#include <utility>

#include "midigenesis/generators/instrument_idioms.h"

#include "../strategy_support.h"

namespace mg::gen::fam {

namespace {

using Notes = std::vector<Note>;
using RV = Result<Notes>;

constexpr int kStrumParts = 48;  // neighbouring strings of one stroke sound 1/48 of a beat apart

struct Bar {
    Tick start = 0, length = 0, beat = 0, half = 0;
    int beats = 0;
    Tick end() const { return start + length; }
};
struct Setup {
    std::vector<int> scale;  // scale pitches of the register, ascending
    std::vector<Bar> bars;
};

int below(RandomStream& rng, std::size_t n) { return static_cast<int>(rng.below(static_cast<std::uint64_t>(n))); }
std::size_t at(int i) { return static_cast<std::size_t>(i); }

Result<Setup> setupOf(const StrategyInput& in, int low, int high) {
    using R = Result<Setup>;
    if (in.bars < 1) return R::fail("idiom.infeasible", "family strategies need at least one bar");
    StrategyInput range = in;
    range.low = std::max(in.low, low);
    range.high = std::min(in.high, high);
    if (range.high - range.low < ii::kMinSpan) return R::fail("idiom.infeasible", "family strategies need a register of at least 12 semitones");
    Setup s;
    Tick steps = 0;
    for (int b = in.startBar; b < in.startBar + in.bars; ++b) {
        Bar bar;
        bar.start = in.ctx.barTick(b);
        bar.length = in.ctx.barTick(b + 1) - bar.start;
        bar.beat = in.ctx.timeMap.ticksPerBeat(b);
        if (bar.beat < 4 || bar.length / bar.beat < 2) return R::fail("idiom.infeasible", "family strategies need at least two beats per bar");
        bar.half = bar.beat / 2;
        bar.beats = static_cast<int>(bar.length / bar.beat);
        steps += bar.length / bar.half;
        if (steps > ii::kMaxSteps) return R::fail("idiom.budget", "family strategies render at most 8192 half-beat steps");
        s.bars.push_back(bar);
    }
    s.scale = detail::scalePitches(range);
    return s;
}

std::vector<int> chordTonesAt(const StrategyInput& in, const Setup& s, Tick t) { return detail::filterPcs(s.scale, detail::chordPcs(in, t)); }

Notes inOrder(Notes v) {
    std::stable_sort(v.begin(), v.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
    return v;
}

// ---- brass ----

// Up to three neighbouring chord tones, highest first. The top is any possible one for the first chord, later one of the
// two nearest to the last top. Empty when the register holds fewer than two chord tones.
std::vector<int> closeChord(const std::vector<int>& tones, std::optional<int>& lastTop, RandomStream& rng) {
    if (tones.size() < 2) return {};
    const std::size_t parts = std::min<std::size_t>(3, tones.size());
    std::vector<int> tops(tones.begin() + static_cast<std::ptrdiff_t>(parts - 1), tones.end());
    if (lastTop) {
        tops = detail::byDistance(std::move(tops), *lastTop);
        if (tops.size() > 2) tops.resize(2);
    }
    const int top = tops[at(below(rng, tops.size()))];
    lastTop = top;
    std::vector<int> out;
    for (auto it = tones.rbegin(); it != tones.rend() && out.size() < parts; ++it)
        if (*it <= top) out.push_back(*it);
    return out;
}

RV noBrassChord() { return RV::fail("idiom.infeasible", "the register holds fewer than two tones of a chord"); }

RV brassChorale(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    Notes out;
    std::optional<int> lastTop;
    for (const Bar& bar : s.bars) {
        // The beats of the bar on which a new chord starts.
        std::vector<std::pair<Tick, std::vector<int>>> blocks;
        for (int j = 0; j < bar.beats; ++j) {
            const Tick t = bar.start + j * bar.beat;
            auto tones = chordTonesAt(in, s, t);
            if (blocks.empty() || blocks.back().second != tones) blocks.emplace_back(t, std::move(tones));
        }
        for (std::size_t i = 0; i < blocks.size(); ++i) {
            const Tick start = blocks[i].first;
            const Tick end = i + 1 < blocks.size() ? blocks[i + 1].first : bar.end() - bar.half;
            const auto chord = closeChord(blocks[i].second, lastTop, rng);
            if (chord.empty()) return noBrassChord();
            for (int p : chord) out.push_back({0, start, end - start, p, p == chord.front() ? 84 : 76});
        }
    }
    return inOrder(std::move(out));
}

// Half-beat steps of the attacks of one bar: one off the beat, the others anywhere, at most beats - 1 in all.
std::vector<bool> hitCell(int beats, RandomStream& rng) {
    std::vector<bool> on(at(2 * beats), false);
    on[at(2 * below(rng, at(beats)) + 1)] = true;
    for (int more = below(rng, at(beats - 1)); more > 0; --more) on[at(below(rng, on.size()))] = true;
    return on;
}

RV brassSectionHits(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    std::map<std::pair<int, int>, std::vector<bool>> cells;  // (bar of the two-bar cell, beats) -> attacks
    Notes out;
    std::optional<int> lastTop;
    for (std::size_t b = 0; b < s.bars.size(); ++b) {
        const Bar& bar = s.bars[b];
        const std::pair<int, int> key{static_cast<int>(b % 2), bar.beats};
        auto cell = cells.find(key);
        if (cell == cells.end()) cell = cells.emplace(key, hitCell(bar.beats, rng)).first;
        for (int step = 0; step < 2 * bar.beats; ++step) {
            if (!cell->second[at(step)]) continue;
            const Tick t = bar.start + step * bar.half;
            const auto chord = closeChord(chordTonesAt(in, s, t), lastTop, rng);
            if (chord.empty()) return noBrassChord();
            for (int p : chord) out.push_back({0, t, std::max<Tick>(1, bar.half * 3 / 4), p, step % 2 == 1 ? 108 : 100});
        }
    }
    return inOrder(std::move(out));
}

// ---- guitar ----

struct Held {
    Tick start = 0;
    std::vector<int> shape;  // ascending; empty = no shape fits the chord
};

// The shape held on every beat. A shape stays until the chord changes; then the nearest one with at least four strings
// (or as many as fit) follows. Only the first is drawn.
std::vector<Held> heldShapes(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    std::map<std::vector<int>, std::vector<std::vector<int>>> shapesOf;
    std::vector<Held> out;
    std::vector<int> lastTones;
    auto distance = [](const std::vector<int>& a, const std::vector<int>& b) { return std::abs(a.front() - b.front()) + std::abs(a.back() - b.back()); };
    for (const Bar& bar : s.bars)
        for (int j = 0; j < bar.beats; ++j) {
            const Tick t = bar.start + j * bar.beat;
            const auto tones = chordTonesAt(in, s, t);
            if (!out.empty() && tones == lastTones) {
                out.push_back({t, out.back().shape});
                continue;
            }
            lastTones = tones;
            auto known = shapesOf.find(tones);
            if (known == shapesOf.end()) {
                auto all = ii::guitarShapes(tones);
                std::size_t most = 0;
                for (const auto& x : all) most = std::max(most, x.size());
                const std::size_t least = std::min<std::size_t>(4, most);
                all.erase(std::remove_if(all.begin(), all.end(), [&](const auto& x) { return x.size() < least; }), all.end());
                known = shapesOf.emplace(tones, std::move(all)).first;
            }
            const auto& all = known->second;
            if (all.empty()) return {{t, {}}};
            if (out.empty()) {
                out.push_back({t, all[at(below(rng, all.size()))]});
                continue;
            }
            const auto& last = out.back().shape;
            const auto nearest = std::min_element(all.begin(), all.end(), [&](const auto& a, const auto& b) { return distance(a, last) < distance(b, last); });
            out.push_back({t, *nearest});
        }
    return out;
}

RV noShape() { return RV::fail("idiom.infeasible", "no guitar shape of three strings or more fits a chord"); }

RV pickedGuitar(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    const auto held = heldShapes(in, s, rng);
    if (held.front().shape.empty()) return noShape();
    std::vector<int> order;  // which of the upper notes each finger stroke takes
    for (int i = 0; i < 4; ++i) order.push_back(below(rng, 4));
    Notes out;
    std::size_t k = 0;  // index of the beat in the whole part
    for (const Bar& bar : s.bars)
        for (int j = 0; j < bar.beats; ++j, ++k) {
            const auto& shape = held[k].shape;
            const Tick t = bar.start + j * bar.beat, off = t + bar.half;
            // The finger note rings into the next beat only while the hand keeps the shape.
            const bool stays = k + 1 < held.size() && held[k + 1].shape == shape;
            const std::size_t upper = shape.size() - 2;
            const int finger = shape[2 + at(order[k % order.size()]) % upper];
            out.push_back({0, t, bar.beat, shape[at(j % 2)], 84});
            out.push_back({0, off, stays ? bar.beat : t + bar.beat - off, finger, 74});
        }
    // A string struck again stops its last note.
    for (std::size_t i = 0; i < out.size(); ++i)
        for (std::size_t n = i + 1; n < out.size() && out[n].start < out[i].end(); ++n)
            if (out[n].pitch == out[i].pitch) {
                out[i].duration = out[n].start - out[i].start;
                break;
            }
    return out;
}

RV strummedGuitar(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    const auto held = heldShapes(in, s, rng);
    if (held.front().shape.empty()) return noShape();
    struct Stroke {
        Tick start;
        bool down;
        Tick apart;
        int velocity;
        std::size_t shape;
    };
    std::map<std::pair<int, int>, std::vector<bool>> cells;  // (bar of the two-bar cell, beats) -> up stroke after the beat
    std::vector<Stroke> strokes;
    std::size_t k = 0;
    for (std::size_t b = 0; b < s.bars.size(); ++b) {
        const Bar& bar = s.bars[b];
        const std::pair<int, int> key{static_cast<int>(b % 2), bar.beats};
        auto cell = cells.find(key);
        if (cell == cells.end()) {
            std::vector<bool> up;
            for (int j = 0; j < bar.beats; ++j) up.push_back(below(rng, 2) == 1);
            up[at(below(rng, up.size()))] = true;
            cell = cells.emplace(key, std::move(up)).first;
        }
        const Tick apart = std::max<Tick>(1, bar.beat / kStrumParts);
        for (int j = 0; j < bar.beats; ++j, ++k) {
            const Tick t = bar.start + j * bar.beat;
            strokes.push_back({t, true, apart, j == 0 ? 92 : 84, k});
            if (cell->second[at(j)]) strokes.push_back({t + bar.half, false, apart, 70, k});
        }
    }
    Notes out;
    for (std::size_t i = 0; i < strokes.size(); ++i) {
        const Stroke& x = strokes[i];
        const Tick end = i + 1 < strokes.size() ? strokes[i + 1].start : s.bars.back().end();
        std::vector<int> strings = held[x.shape].shape;
        if (!x.down) {
            std::reverse(strings.begin(), strings.end());
            if (strings.size() > 3) strings.resize(3);
        }
        Tick t = x.start;
        for (int p : strings) {
            if (t >= end) break;
            out.push_back({0, t, end - t, p, x.velocity});
            t += x.apart;
        }
    }
    return out;
}

// ---- winds ----

RV windRuns(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    const int last = static_cast<int>(s.scale.size()) - 1;
    if (last < 1) return RV::fail("idiom.infeasible", "ii_wind_runs needs at least two scale notes in the register");
    std::vector<int> goals;  // per bar: rank of the held note among the scale notes
    for (const Bar& bar : s.bars) {
        const auto pcs = detail::chordPcs(in, bar.start);
        std::vector<int> all, near;
        for (int r = 0; r <= last; ++r) {
            if (!detail::hasPc(pcs, s.scale[at(r)])) continue;
            all.push_back(r);
            if (!goals.empty() && std::abs(s.scale[at(r)] - s.scale[at(goals.back())]) <= 7) near.push_back(r);
        }
        if (all.empty()) return RV::fail("idiom.infeasible", "the register holds no tone of a chord");
        const auto& from = near.empty() ? all : near;
        goals.push_back(from[at(below(rng, from.size()))]);
    }
    Notes out;
    for (std::size_t b = 0; b < s.bars.size(); ++b) {
        const Bar& bar = s.bars[b];
        const bool final = b + 1 == s.bars.size();
        const Tick held = final ? bar.length - bar.half : bar.length - bar.beat - bar.half;
        out.push_back({0, bar.start, held, s.scale[at(goals[b])], 88});
        if (final) break;
        const int goal = goals[b + 1], under = std::min(4, goal), over = std::min(4, last - goal);
        bool rising = below(rng, 2) == 0;
        if ((rising ? under : over) < 4) rising = under >= over;  // not enough room on the drawn side: take the wider one
        const int count = rising ? under : over;
        const Tick quick = bar.beat / 4;
        for (int i = count; i >= 1; --i) out.push_back({0, bar.end() - i * quick, quick, s.scale[at(rising ? goal - i : goal + i)], 72});
    }
    return out;
}

RV windThirds(const StrategyInput& in, const Setup& s, RandomStream& rng) {
    std::vector<std::pair<int, int>> pairs;  // upper and lower player
    for (int upper : s.scale) {
        std::optional<int> lower;
        for (int p : s.scale)
            if (p >= upper - 9 && p <= upper - 3) lower = p;
        if (lower) pairs.emplace_back(upper, *lower);
    }
    if (pairs.size() < 2) return RV::fail("idiom.infeasible", "ii_wind_thirds needs two pairs of notes a third to a sixth apart in the register");
    const int last = static_cast<int>(pairs.size()) - 1;
    int c = below(rng, pairs.size());
    Notes out;
    for (std::size_t b = 0; b < s.bars.size(); ++b) {
        const Bar& bar = s.bars[b];
        // The bar starts on the chord tone nearest to the last note.
        const auto pcs = detail::chordPcs(in, bar.start);
        std::optional<int> anchor;
        for (int i = 0; i <= last; ++i)
            if (detail::hasPc(pcs, pairs[at(i)].first) && (!anchor || std::abs(i - c) < std::abs(*anchor - c))) anchor = i;
        if (anchor) c = *anchor;
        const bool breath = b % 2 == 1 || b + 1 == s.bars.size();
        for (int j = 0; j < bar.beats;) {
            const int beats = j + 1 < bar.beats && below(rng, 4) == 0 ? 2 : 1;
            const Tick t = bar.start + j * bar.beat;
            const Tick end = j + beats == bar.beats && breath ? bar.end() - bar.half : t + beats * bar.beat;
            out.push_back({0, t, end - t, pairs[at(c)].second, 76});
            out.push_back({0, t, end - t, pairs[at(c)].first, 82});
            j += beats;
            const int step = below(rng, 2) == 0 ? -1 : 1;
            c = c + step < 0 || c + step > last ? c - step : c + step;
        }
    }
    return out;
}

}  // namespace

const std::vector<FamilyProfile>& familyProfiles() {
    static const std::vector<FamilyProfile> all = {
        {TrackRole::Brass, "brass", {"ii_brass_section_hits", "ii_brass_chorale", "ii_brass_call_response"}},
        {TrackRole::Guitar, "guitar", {"ii_strummed_guitar", "ii_picked_guitar", "ii_guitar_voicing"}},
        {TrackRole::Winds, "winds", {"ii_wind_thirds", "ii_wind_runs", "ii_wind_breath"}},
    };
    return all;
}

const FamilyProfile* familyProfile(TrackRole role) {
    for (const auto& p : familyProfiles())
        if (p.role == role) return &p;
    return nullptr;
}

bool pickedOnlyByName(const std::string& strategy) {
    for (const char* id : {"ii_brass_chorale", "ii_brass_section_hits", "ii_picked_guitar", "ii_strummed_guitar", "ii_wind_runs", "ii_wind_thirds"})
        if (strategy == id) return true;
    return false;
}

std::vector<std::string> familyProfileGaps(const FamilyProfile& profile, const GeneratorRegistry& registry) {
    std::vector<std::string> gaps;
    if (profile.strategies.size() < 2) gaps.push_back(profile.name + ": fewer than two strategies");
    for (const auto& id : profile.strategies) {
        const auto info = registry.info(id);
        if (!info) {
            gaps.push_back(profile.name + ": '" + id + "' is not in the catalog");
            continue;
        }
        if (!registry.enabled(id)) gaps.push_back(profile.name + ": '" + id + "' is disabled");
        const auto& roles = info.value().roles;
        if (std::find(roles.begin(), roles.end(), profile.role) == roles.end())
            gaps.push_back(profile.name + ": '" + id + "' is generic: it does not serve the role " + roleName(profile.role));
        else if (roles.size() > 1)
            gaps.push_back(profile.name + ": '" + id + "' is generic: it serves other roles too");
    }
    return gaps;
}

void registerFamilyStrategies(GeneratorRegistry& r) {
    using Play = RV (*)(const StrategyInput&, const Setup&, RandomStream&);
    struct Def {
        const char* id;
        const char* name;
        TrackRole role;
        const char* description;
        Play play;
    };
    const Def defs[] = {
        {"ii_brass_chorale", "Brass chorale", TrackRole::Brass,
         "Held section chords of three neighbouring chord tones under a calm top line, with a breath of half a beat before every bar line.", brassChorale},
        {"ii_brass_section_hits", "Brass section hits", TrackRole::Brass,
         "Short section chords on a two-bar rhythm with at least one attack off the beat per bar; more than half of every bar is silent.", brassSectionHits},
        {"ii_picked_guitar", "Picked guitar", TrackRole::Guitar,
         "Plucks one string of a held shape every half beat: the thumb alternates the two lowest notes on the beats, the fingers play the others between them.", pickedGuitar},
        {"ii_strummed_guitar", "Strummed guitar", TrackRole::Guitar,
         "Down strokes over the whole shape on every beat and up strokes over the top three strings between beats, the strings sounding one after another.", strummedGuitar},
        {"ii_wind_runs", "Wind runs", TrackRole::Winds,
         "A held chord tone, a breath, then up to four quick scale notes that lead by step into the next bar's held note.", windRuns},
        {"ii_wind_thirds", "Winds in thirds and sixths", TrackRole::Winds,
         "Two players move together a third to a sixth apart, the upper one by scale steps, and breathe together at the end of every second bar.", windThirds},
    };
    for (const auto& d : defs) {
        const bool guitar = d.role == TrackRole::Guitar;
        const auto range = guitar ? ii::instrumentRange("ii_guitar_voicing") : ii::Range{0, 127};
        detail::addStrategy(r, detail::makeInfo(d.id, d.name, "technique", {d.role}, d.description, "general instrumental practice; original implementation"),
                            [play = d.play, range](const StrategyInput& in, RandomStream& rng) -> RV {
                                auto s = setupOf(in, range.low, range.high);
                                if (!s) return s.error();
                                return play(in, s.value(), rng);
                            });
    }
}

}  // namespace mg::gen::fam
