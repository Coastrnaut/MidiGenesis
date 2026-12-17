// MG-3646: chord plans and the chord fit (see chord_fit.h).
#include "midigenesis/generators/chord_fit.h"

#include <algorithm>
#include <map>
#include <numeric>

#include "midigenesis/generators/math.h"
#include "midigenesis/theory/theory.h"

namespace mg::gen {

namespace {

std::string trim(const std::string& s) {
    const auto a = s.find_first_not_of(" \t");
    if (a == std::string::npos) return {};
    return s.substr(a, s.find_last_not_of(" \t") - a + 1);
}

ChordEvent eventOf(const theory::Chord& ch, const std::string& roman, const KeySignature& key) {
    ChordEvent e;
    e.symbol = ch.symbol(theory::keyPrefersFlats(key.tonic, key.scale));
    e.roman = roman;
    e.root = ch.root;
    e.pitchClasses = ch.pitchClasses();
    e.bass = ch.bass;
    return e;
}

ChordEvent atBar(ChordEvent e, const TimeMap& tm, int bar) {
    e.start = tm.barToTick(bar);
    e.duration = tm.ticksPerBar(bar);
    return e;
}

std::vector<int> scaleOf(const KeySignature& key) {
    auto s = theory::findScale(key.scale);
    return theory::scalePitchClasses(key.tonic, s ? s.value() : theory::findScale("major").value());
}

// The triad on scale degree d (0-based), stacked in thirds inside the scale.
ChordEvent degreeTriad(const KeySignature& key, int d) {
    const auto pcs = scaleOf(key);
    const int n = static_cast<int>(pcs.size());
    ChordEvent e;
    e.root = pcs[static_cast<std::size_t>(d % n)];
    e.pitchClasses = {e.root, pcs[static_cast<std::size_t>((d + 2) % n)], pcs[static_cast<std::size_t>((d + 4) % n)]};
    const int third = ((e.pitchClasses[1] - e.root) % 12 + 12) % 12, fifth = ((e.pitchClasses[2] - e.root) % 12 + 12) % 12;
    const std::string suffix = third == 4 && fifth == 7 ? "" : third == 3 && fifth == 7 ? "m" : third == 3 && fifth == 6 ? "dim"
                             : third == 4 && fifth == 8 ? "aug" : "";
    e.symbol = theory::spellPitchClass(e.root, theory::keyPrefersFlats(key.tonic, key.scale)) + suffix;
    return e;
}

bool tone(const ChordEvent& c, int pitch) {
    const int p = theory::pc(pitch);
    return std::find(c.pitchClasses.begin(), c.pitchClasses.end(), p) != c.pitchClasses.end() || (c.bass >= 0 && c.bass == p);
}

}  // namespace

Result<std::vector<ChordEvent>> parseChordPlan(const std::string& plan, const KeySignature& key, const TimeMap& tm,
                                               int startBar, int bars) {
    using R = Result<std::vector<ChordEvent>>;
    std::vector<ChordEvent> entries;
    std::size_t from = 0;
    while (true) {
        const auto comma = plan.find(',', from);
        const std::string text = trim(plan.substr(from, comma == std::string::npos ? std::string::npos : comma - from));
        if (text.empty()) return R::fail("fit.plan_empty", "the chord plan has an empty entry; give one chord per bar, comma separated");
        if (auto roman = theory::romanToChord(text, key)) entries.push_back(eventOf(roman.value(), text, key));
        else if (auto symbol = theory::parseChordSymbol(text)) entries.push_back(eventOf(symbol.value(), "", key));
        else return R::fail("fit.plan_chord", "'" + text + "' is neither a roman numeral in " + keyText(key) + " nor a chord symbol");
        if (entries.size() > static_cast<std::size_t>(kFitPlanLimit))
            return R::fail("fit.plan_long", "the chord plan has more than " + std::to_string(kFitPlanLimit) + " entries");
        if (comma == std::string::npos) break;
        from = comma + 1;
    }
    std::vector<ChordEvent> out;
    for (int b = 0; b < bars; ++b) out.push_back(atBar(entries[static_cast<std::size_t>(b) % entries.size()], tm, startBar + b));
    return out;
}

std::vector<ChordEvent> diatonicPlan(const KeySignature& key, const TimeMap& tm, int startBar, int bars) {
    static const int degrees[] = {0, 5, 2, 6};
    std::vector<ChordEvent> out;
    for (int b = 0; b < bars; ++b) out.push_back(atBar(degreeTriad(key, degrees[b % 4]), tm, startBar + b));
    return out;
}

std::vector<ChordEvent> estimateBarChords(const Composition& score, int firstBar, int bars, const std::set<std::size_t>& excluded,
                                          const KeySignature& key, const TimeMap& out) {
    const auto scale = scaleOf(key);
    auto inKey = [&](const std::vector<int>& pcs) {
        return std::all_of(pcs.begin(), pcs.end(), [&](int p) { return std::find(scale.begin(), scale.end(), p) != scale.end(); });
    };
    struct Shape { const char* suffix; int third, fifth; };
    static const Shape shapes[] = {{"", 4, 7}, {"m", 3, 7}, {"dim", 3, 6}};
    std::vector<ChordEvent> result;
    ChordEvent previous = degreeTriad(key, 0);
    for (int b = 0; b < bars; ++b) {
        const Tick begin = score.timeMap.barToTick(firstBar + b), end = score.timeMap.barToTick(firstBar + b + 1);
        long long weight[12] = {};
        long long total = 0;
        for (std::size_t t = 0; t < score.tracks.size(); ++t) {
            if (excluded.count(t) || score.tracks[t].channel == 9) continue;
            for (const auto& n : score.tracks[t].notes) {
                const Tick a = std::max(begin, n.start), z = std::min(end, n.end());
                if (z > a) { weight[theory::pc(n.pitch)] += z - a; total += z - a; }
            }
        }
        ChordEvent chosen = previous;
        if (total > 0) {
            long long best = -1;
            bool bestInKey = false;
            for (int root = 0; root < 12; ++root)
                for (const auto& s : shapes) {
                    const std::vector<int> pcs = {root, (root + s.third) % 12, (root + s.fifth) % 12};
                    const long long w = weight[pcs[0]] + weight[pcs[1]] + weight[pcs[2]];
                    const bool k = inKey(pcs);
                    // Strictly better weight wins; on equal weight an in-key triad beats an out-of-key one. Roots are
                    // visited low to high and shapes major, minor, diminished, so earlier candidates keep other ties.
                    if (w > best || (w == best && k && !bestInKey)) {
                        best = w;
                        bestInKey = k;
                        chosen = ChordEvent{};
                        chosen.root = root;
                        chosen.pitchClasses = pcs;
                        chosen.symbol = theory::spellPitchClass(root, theory::keyPrefersFlats(key.tonic, key.scale)) + s.suffix;
                    }
                }
            chosen.estimated = true;
        }
        previous = chosen;
        result.push_back(atBar(chosen, out, b));
    }
    return result;
}

std::vector<ChordEvent> chordsInside(const std::vector<ChordEvent>& chords, Tick begin, Tick end) {
    std::vector<ChordEvent> out;
    for (auto c : chords)
        if (c.start >= begin && c.start < end) {
            c.start -= begin;
            c.duration = std::min(c.duration, end - begin - c.start);
            out.push_back(c);
        }
    return out;
}

std::vector<ChordEvent> cyclePlan(const std::vector<ChordEvent>& plan, const TimeMap& tm, int bars) {
    std::vector<ChordEvent> out;
    if (plan.empty()) return out;
    for (int b = 0; b < bars; ++b) out.push_back(atBar(plan[static_cast<std::size_t>(b) % plan.size()], tm, b));
    return out;
}

FitTrack fitNotes(std::vector<Note>& notes, const Context& ctx, const std::string& track, std::vector<FitMove>& moves) {
    FitTrack report;
    report.track = track;
    report.notes = static_cast<int>(notes.size());
    const auto scale = scaleOf(ctx.key);
    std::map<Tick, std::multiset<int>> starting;
    for (const auto& n : notes) starting[n.start].insert(n.pitch);
    std::vector<std::size_t> order(notes.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) { return notes[a].start < notes[b].start; });
    for (const std::size_t i : order) {
        Note& n = notes[i];
        const ChordEvent* ch = isStrongBeat(ctx, n.start) ? ctx.chordAt(n.start) : nullptr;
        if (ch && ch->pitchClasses.empty()) ch = nullptr;
        if (ch) ++report.strong;
        auto allowed = [&](int p) {
            return ch ? tone(*ch, p) : std::find(scale.begin(), scale.end(), theory::pc(p)) != scale.end();
        };
        if (allowed(n.pitch)) continue;
        auto& here = starting[n.start];
        int to = -1;
        for (int d = 1; d <= 6 && to < 0; ++d)
            for (const int q : {n.pitch - d, n.pitch + d})
                if (q >= 0 && q <= 127 && allowed(q) && !here.count(q)) { to = q; break; }
        if (to < 0) continue;
        here.erase(here.find(n.pitch));
        here.insert(to);
        moves.push_back(FitMove{track, i, n.start, n.pitch, to, ch ? "chord" : "key"});
        n.pitch = to;
        ++report.moved;
    }
    return report;
}

std::string planText(const std::vector<ChordEvent>& plan) {
    std::string s;
    for (std::size_t i = 0; i < plan.size(); ++i) s += (i ? "," : "") + plan[i].symbol;
    return s;
}

std::string keyText(const KeySignature& key) {
    return theory::spellPitchClass(key.tonic, theory::keyPrefersFlats(key.tonic, key.scale)) + ":" + key.scale;
}

Json fitReportJson(const KeySignature& key, const std::string& keySource, const std::vector<ChordEvent>& plan,
                   const std::string& planSource, const TimeMap& tm, const std::vector<FitTrack>& tracks,
                   const std::vector<FitMove>& moves, const Json& parent) {
    JsonArray p, t, m;
    for (const auto& c : plan) {
        JsonArray pcs;
        for (int x : c.pitchClasses) pcs.emplace_back(x);
        p.emplace_back(JsonObject{{"bar", tm.tickToBar(c.start).bar}, {"symbol", c.symbol}, {"roman", c.roman}, {"root", c.root},
                                  {"pitch_classes", std::move(pcs)}, {"source", planSource}});
    }
    for (const auto& x : tracks)
        t.emplace_back(JsonObject{{"track", x.track}, {"fitted", x.fitted}, {"notes", x.notes}, {"strong", x.strong}, {"moved", x.moved}});
    for (const auto& x : moves)
        m.emplace_back(JsonObject{{"track", x.track}, {"index", static_cast<std::int64_t>(x.index)}, {"start", static_cast<std::int64_t>(x.start)},
                                  {"from", x.from}, {"to", x.to}, {"rule", x.rule}});
    return JsonObject{{"schema", kFitReportSchema},
                      {"key", JsonObject{{"tonic_pc", key.tonic}, {"scale", key.scale}, {"source", keySource}}},
                      {"plan", std::move(p)}, {"tracks", std::move(t)}, {"moves", std::move(m)}, {"parent", parent}};
}

}  // namespace mg::gen
