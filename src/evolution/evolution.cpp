// MG-087..MG-091 batch candidates, selection, mutation, crossover and refinement.
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/core/preview_sound.h"
#include "midigenesis/core/provenance_rights.h"
#include "midigenesis/generators/pipeline.h"
#include "midigenesis/theory/low_tuning.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iterator>
#include <limits>
#include <map>
#include <numeric>
#include <set>

namespace mg::evo {

using theory::pc;

namespace {
double seconds(std::chrono::steady_clock::time_point t0) { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); }
std::size_t noteCount(const Composition& c) { std::size_t n = 0; for (auto& t : c.tracks) n += t.notes.size(); return n; }
bool pitched(const Track& t) { return t.role != TrackRole::Drums && t.role != TrackRole::Percussion; }
}  // namespace

// ---------------- MG-087 ----------------
BatchResult generateBatch(const gen::ComposeRequest& base, const BatchConfig& cfg, const ScoreFn& score, const std::atomic<bool>* cancel) {
    BatchResult r;
    auto t0 = std::chrono::steady_clock::now();
    std::size_t total = 0;
    for (int i = 0; i < cfg.count; ++i) {
        if (cancel && cancel->load()) { r.cancelled = true; r.log.push_back("cancelled after " + std::to_string(i) + " candidates"); break; }
        if (cfg.timeBudgetSeconds > 0 && seconds(t0) > cfg.timeBudgetSeconds) { r.budgetExhausted = true; r.log.push_back("time budget exhausted"); break; }
        gen::ComposeRequest req = base;
        req.seed = cfg.baseSeed + static_cast<std::uint64_t>(i) * 7919ull;
        gen::ComposeReport made;
        auto c = gen::composeSong(req, &made);
        if (!c) { r.log.push_back("candidate " + std::to_string(i) + " failed: " + c.error().message); continue; }
        total += noteCount(c.value());
        if (total > cfg.maxTotalNotes) { r.budgetExhausted = true; r.log.push_back("note budget exhausted"); break; }
        Candidate cand;
        cand.id = "c0-" + std::to_string(i);
        cand.seed = req.seed;
        cand.comp = std::move(c.value());
        cand.score = score ? score(cand.comp) : 0.0;
        cand.lineage = {"seed " + std::to_string(req.seed)};
        cand.engineSwaps = gen::engineSwaps(made);
        r.candidates.push_back(std::move(cand));
    }
    return r;
}

// ---------------- MG-088 ----------------
double genomeDistance(const Composition& a, const Composition& b) {
    auto key = [](const Composition& c) {
        std::set<std::uint64_t> s;
        for (const auto& t : c.tracks)
            for (const auto& n : t.notes) s.insert((static_cast<std::uint64_t>(t.role) << 56) ^ (static_cast<std::uint64_t>(n.start / 120) << 8) ^ static_cast<std::uint64_t>(n.pitch));
        return s;
    };
    auto ka = key(a), kb = key(b);
    if (ka.empty() && kb.empty()) return 0.0;
    std::vector<std::uint64_t> inter;
    std::set_intersection(ka.begin(), ka.end(), kb.begin(), kb.end(), std::back_inserter(inter));
    double uni = double(ka.size() + kb.size() - inter.size());
    return 1.0 - double(inter.size()) / uni;
}

std::vector<std::size_t> select(const std::vector<Candidate>& pop, const SelectionConfig& cfg) {
    std::vector<std::size_t> order(pop.size());
    std::iota(order.begin(), order.end(), 0);
    std::stable_sort(order.begin(), order.end(), [&](std::size_t x, std::size_t y) { return pop[x].score > pop[y].score; });
    std::size_t want = std::min<std::size_t>(static_cast<std::size_t>(std::max(0, cfg.survivors)), pop.size());
    std::vector<std::size_t> chosen;
    for (std::size_t i = 0; i < std::min<std::size_t>(static_cast<std::size_t>(std::max(0, cfg.elites)), want); ++i) chosen.push_back(order[i]);
    std::vector<bool> taken(pop.size(), false);
    for (auto i : chosen) taken[i] = true;
    while (chosen.size() < want) {
        double bestVal = -1e18;
        std::size_t best = pop.size();
        for (std::size_t k : order) {
            if (taken[k]) continue;
            double d = 1.0;
            if (cfg.diversityWeight > 0 && !chosen.empty()) { d = 1e9; for (auto s : chosen) d = std::min(d, genomeDistance(pop[k].comp, pop[s].comp)); }
            double v = pop[k].score + (cfg.diversityWeight > 0 ? cfg.diversityWeight * d : 0.0);
            if (v > bestVal + 1e-15) { bestVal = v; best = k; }
        }
        if (best == pop.size()) break;
        taken[best] = true;
        chosen.push_back(best);
    }
    return chosen;
}

// ---------------- MG-089 ----------------
std::string mutationName(Mutation m) {
    switch (m) {
        case Mutation::Phrase: return "phrase";
        case Mutation::Rhythm: return "rhythm";
        case Mutation::Chord: return "chord";
        case Mutation::Octave: return "octave";
        case Mutation::Arrangement: return "arrangement";
        default: return "instrumentation";
    }
}

MutationResult mutate(Composition& c, Mutation m, RandomStream& rng, int earlyNotes) {
    std::vector<std::size_t> eligible;
    for (std::size_t i = 0; i < c.tracks.size(); ++i) {
        const auto& t = c.tracks[i];
        if (t.locked) continue;
        bool needsPitch = m != Mutation::Rhythm && m != Mutation::Arrangement;
        if (needsPitch && !pitched(t)) continue;
        if (std::none_of(t.notes.begin(), t.notes.end(), [](const Note& n) { return !n.locked; }) && m != Mutation::Instrumentation) continue;
        eligible.push_back(i);
    }
    if (m == Mutation::Chord) {
        std::vector<std::size_t> ch;
        for (std::size_t i = 0; i < c.chords.size(); ++i) if (!c.chords[i].locked) ch.push_back(i);
        if (ch.empty()) return {false, "no unlocked chords"};
        bool minor = c.key.scale == "minor" || c.key.scale == "aeolian" || c.key.scale == "dorian";
        for (int attempt = 0; attempt < 16; ++attempt) {
            std::size_t k = ch[static_cast<std::size_t>(rng.below(ch.size()))];
            std::vector<std::string> romans = {c.chords[k].roman};
            theory::SubstitutionOptions opt; opt.probability = 1.0; opt.tritone = true;
            auto rec = theory::substitute(romans, {false}, minor, opt, rng);
            if (rec.empty()) continue;
            auto chord = theory::romanToChord(romans[0], c.key);
            if (!chord) continue;
            auto& e = c.chords[k];
            std::string from = e.roman;
            e.roman = romans[0];
            e.root = chord.value().root;
            e.symbol = chord.value().symbol(theory::keyPrefersFlats(c.key.tonic, c.key.scale));
            e.pitchClasses = chord.value().pitchClasses();
            return {true, "chord " + from + " -> " + e.roman + " (" + rec[0].rule + ")"};
        }
        return {false, "no applicable substitution"};
    }
    if (eligible.empty()) return {false, "only locked material eligible"};
    std::size_t ti = eligible[static_cast<std::size_t>(rng.below(eligible.size()))];
    Track& t = c.tracks[ti];
    int sec = c.sections.empty() ? -1 : static_cast<int>(rng.below(c.sections.size()));
    Tick a = sec < 0 ? 0 : c.timeMap.barToTick(c.sections[static_cast<std::size_t>(sec)].startBar);
    Tick b = sec < 0 ? c.endTick() : c.timeMap.barToTick(c.sections[static_cast<std::size_t>(sec)].startBar + c.sections[static_cast<std::size_t>(sec)].bars);
    const OwnedBars bars = ownedBars(c, a, b, earlyNotes);  // MG-5404
    const auto& inst = theory::roleRangeInSong(c, t.role, t.program);  // MG-3547
    switch (m) {
        case Mutation::Phrase: {
            gen::StrategyInput in;
            in.startBar = sec < 0 ? 0 : c.sections[static_cast<std::size_t>(sec)].startBar;
            in.ctx = gen::contextFromComposition(c, in.startBar);  // MG-1645, MG-1663
            in.role = t.role;
            in.bars = sec < 0 ? std::max(1, c.totalBars()) : c.sections[static_cast<std::size_t>(sec)].bars;
            int lo = 127, hi = 0; for (auto& n : t.notes) { lo = std::min(lo, n.pitch); hi = std::max(hi, n.pitch); }
            in.low = std::max(inst.low, lo - 2); in.high = std::min(inst.high, std::max(hi + 2, in.low + 12));
            std::string strat = gen::GeneratorRegistry::builtin().contains(t.engine) ? t.engine : "contour_arch";
            auto notes = gen::GeneratorRegistry::builtin().run(strat, in, rng.substream("phrase"));
            if (!notes || notes.value().empty()) return {false, "phrase regeneration produced nothing"};
            std::vector<Note> kept;
            for (auto& n : t.notes) if (n.locked || !bars.contains(n)) kept.push_back(n);
            std::vector<Note> fresh = std::move(notes).take();
            fitBesideKept(fresh, kept, bars);  // only at an early first note
            for (auto n : fresh) { n.id = c.allocateId(); kept.push_back(n); }
            t.notes = std::move(kept);
            t.sortEvents();
            return {true, "regenerated " + t.name + " in section " + std::to_string(sec) + " with " + strat, t.name, in.startBar + 1, in.startBar + in.bars};
        }
        case Mutation::Rhythm: {
            Tick step = c.timeMap.ticksPerBeat(0) / 4;
            int changed = 0;
            Tick songEnd = c.timeMap.barToTick(std::max(1, c.totalBars()));
            for (auto& n : t.notes) {
                if (n.locked || !bars.contains(n) || !rng.chance(0.3)) continue;
                Tick s = n.start + (rng.chance(0.5) ? step : -step);
                if (s < a || s + n.duration > songEnd || s >= b) continue;
                n.start = s; ++changed;
            }
            if (!changed) return {false, "no rhythm change possible"};
            t.sortEvents();
            return {true, "shifted " + std::to_string(changed) + " onsets in " + t.name};
        }
        case Mutation::Octave: {
            int dir = rng.chance(0.5) ? 12 : -12, changed = 0;
            for (int pass = 0; pass < 2 && !changed; ++pass, dir = -dir)
                for (auto& n : t.notes)
                    if (!n.locked && bars.contains(n) && n.pitch + dir >= inst.low && n.pitch + dir <= inst.high) { n.pitch += dir; ++changed; }
            if (!changed) return {false, "octave shift would leave the instrument range"};
            return {true, "octave shift of " + std::to_string(changed) + " notes in " + t.name};
        }
        case Mutation::Arrangement: {
            std::size_t before = t.notes.size();
            t.notes.erase(std::remove_if(t.notes.begin(), t.notes.end(), [&](const Note& n) { return !n.locked && bars.contains(n) && rng.chance(0.5); }), t.notes.end());
            if (t.notes.size() == before) return {false, "nothing to thin"};
            return {true, "thinned " + t.name + " by " + std::to_string(before - t.notes.size()) + " notes in section " + std::to_string(sec)};
        }
        case Mutation::Instrumentation: {
            std::vector<int> programs;
            for (const auto& p : theory::instruments()) if (p.role == t.role && p.program != t.program) programs.push_back(p.program);
            if (programs.empty()) programs.push_back((t.program + 1) % 128);
            int prev = t.program;
            chooseSound(c, t, programs[static_cast<std::size_t>(rng.below(programs.size()))]);
            return {true, "program " + std::to_string(prev) + " -> " + std::to_string(t.program) + " on " + t.name};
        }
        default: return {false, "unsupported"};
    }
}

// ---------------- MG-090 ----------------
Result<CrossoverResult> crossover(const Composition& a, const Composition& b, RandomStream& rng, int earlyNotes) {
    using R = Result<CrossoverResult>;
    if (a.sections.size() != b.sections.size() || a.tracks.size() != b.tracks.size()) return R::fail("crossover.incompatible", "parents differ in form or track count");
    for (std::size_t i = 0; i < a.sections.size(); ++i)
        if (a.sections[i].startBar != b.sections[i].startBar || a.sections[i].bars != b.sections[i].bars) return R::fail("crossover.incompatible", "parents have different section boundaries");
    for (std::size_t i = 0; i < a.tracks.size(); ++i)
        if (a.tracks[i].role != b.tracks[i].role) return R::fail("crossover.incompatible", "track roles do not align");
    if (a.timeMap.ticksPerBar(0) != b.timeMap.ticksPerBar(0)) return R::fail("crossover.incompatible", "meters differ");
    CrossoverResult out;
    out.child = a;
    for (auto& t : out.child.tracks) t.notes.clear();
    out.child.chords.clear();
    for (std::size_t s = 0; s < a.sections.size(); ++s) {
        bool fromB = rng.chance(0.5);
        out.fromB.push_back(fromB);
        const Composition& p = fromB ? b : a;
        keepImportOrigin(out.child, p);  // MG-4036
        Tick s0 = a.timeMap.barToTick(a.sections[s].startBar), s1 = a.timeMap.barToTick(a.sections[s].startBar + a.sections[s].bars);
        const OwnedBars bars = ownedBars(p, s0, s1, earlyNotes);  // MG-5404: a section brings its early first notes along
        out.log.push_back("section " + a.sections[s].label + " from parent " + (fromB ? "B" : "A"));
        for (std::size_t ti = 0; ti < p.tracks.size(); ++ti)
            for (auto n : p.tracks[ti].notes) {
                if (!bars.contains(n)) continue;
                n.duration = std::min(n.duration, s1 - n.start);  // repair: clip at the section boundary
                auto& written = out.child.tracks[ti].notes;
                if (bars.earlyForFirst(n))  // the same pitch of the section before ends where this one starts
                    for (auto& w : written)
                        if (w.pitch == n.pitch && w.start < n.start && w.end() > n.start) w.duration = n.start - w.start;
                written.push_back(n);
            }
        for (auto ch : p.chords) {
            if (ch.start < s0 || ch.start >= s1) continue;
            ch.duration = std::min(ch.duration, s1 - ch.start);
            out.child.chords.push_back(ch);
        }
    }
    out.child.nextId = 1;
    for (auto& t : out.child.tracks) {
        t.id = out.child.allocateId();
        for (auto& n : t.notes) n.id = out.child.allocateId();
        t.sortEvents();
    }
    std::stable_sort(out.child.chords.begin(), out.child.chords.end(), [](const ChordEvent& x, const ChordEvent& y) { return x.start < y.start; });
    out.child.metadata["lineage"] = "crossover";
    return out;
}

std::vector<gen::EngineSwap> crossedEngineSwaps(const Candidate& a, const Candidate& b, const CrossoverResult& crossed) {
    auto swaps = a.engineSwaps;
    for (std::size_t s = 0; s < crossed.fromB.size() && s < a.comp.sections.size(); ++s) {
        const auto& sec = a.comp.sections[s];  // the parents have the same sections
        if (crossed.fromB[s]) gen::writeOverEngineSwaps(swaps, "", sec.startBar + 1, sec.startBar + sec.bars, b.engineSwaps);
    }
    return swaps;
}

// ---------------- MG-091 ----------------
NoteDelta noteDelta(const Composition& before, const Composition& after) {
    struct Placed { std::string track; const Note* note; };
    std::map<StableId, Placed> was, now;
    for (const auto& t : before.tracks)
        for (const auto& n : t.notes) was[n.id] = {t.name, &n};
    for (const auto& t : after.tracks)
        for (const auto& n : t.notes) now[n.id] = {t.name, &n};
    NoteDelta d;
    std::map<std::string, NoteDelta::Track> per;
    auto at = [&](const std::string& name) -> NoteDelta::Track& { auto& t = per[name]; t.name = name; return t; };
    for (const auto& [id, p] : was) {
        auto it = now.find(id);
        if (it == now.end()) { ++d.removed; ++at(p.track).removed; }
        else if (it->second.track != p.track || !(*it->second.note == *p.note)) { ++d.changed; ++at(it->second.track).changed; }
    }
    for (const auto& [id, p] : now)
        if (!was.count(id)) { ++d.added; ++at(p.track).added; }
    for (auto& [name, t] : per) d.perTrack.push_back(t);
    return d;
}

namespace {
// MG-2312: check, repair once, check again. Returns false when the song still breaks a rule (log line in `why`).
bool passRules(const std::vector<RuleContract>& rules, Candidate& c, EvolutionReport& rep, std::string& why) {
    ++rep.verified;
    auto firstFail = [&](std::vector<Counterexample>& out) -> const RuleContract* {
        for (const auto& r : rules) {
            if (!r.check) continue;
            out = r.check(c.comp);
            if (!out.empty()) return &r;
        }
        return nullptr;
    };
    std::vector<Counterexample> cx;
    const RuleContract* bad = firstFail(cx);
    if (!bad) return true;
    if (bad->repair) {
        Composition before = c.comp;
        const bool changed = bad->repair(c.comp) && !(c.comp.tracks == before.tracks);
        if (changed) {
            std::vector<Counterexample> cx2;
            const RuleContract* still = firstFail(cx2);
            if (!still) {
                ++rep.repaired;
                c.lineage.push_back("repaired by rule " + bad->id);
                return true;
            }
            bad = still;
            cx = std::move(cx2);
        } else {
            c.comp = std::move(before);
        }
    }
    ++rep.rejected;
    c.lineage.push_back("rejected by rule " + bad->id);
    const auto& e = cx.front();
    why = c.id + " rejected: rule " + bad->id + ": bar " + std::to_string(e.bar) + ", track " + e.track + ", note " + std::to_string(e.note) + ": " + e.what;
    return false;
}
constexpr double kRejectedScore = std::numeric_limits<double>::lowest();
}  // namespace

EvolutionReport evolve(const gen::ComposeRequest& base, const EvolutionConfig& cfg, const ScoreFn& score, const std::atomic<bool>* cancel) {
    EvolutionReport rep;
    auto t0 = std::chrono::steady_clock::now();
    if (cancel && cancel->load()) { rep.stopReason = "cancelled"; return rep; }
    BatchConfig bc; bc.count = cfg.population; bc.baseSeed = cfg.seed;
    BatchResult first = generateBatch(base, bc, score, cancel);
    auto pop = std::move(first.candidates);
    if (pop.empty()) { rep.stopReason = cancel && cancel->load() ? "cancelled" : "empty"; return rep; }
    if (!cfg.rules.empty())  // MG-2312: the first batch is verified too
        for (auto& c : pop) {
            const std::size_t before = c.lineage.size();
            std::string why;
            if (!passRules(cfg.rules, c, rep, why)) { c.score = kRejectedScore; rep.lineageLog.push_back(why); }
            else if (c.lineage.size() != before) c.score = score ? score(c.comp) : 0.0;
        }
    auto bestOf = [&](const std::vector<Candidate>& v) { return *std::max_element(v.begin(), v.end(), [](const Candidate& x, const Candidate& y) { return x.score < y.score; }); };
    rep.best = bestOf(pop);
    double initial = rep.best.score;
    rep.bestPerGeneration.push_back(rep.best.score);
    RandomStream rng(cfg.seed ^ 0x5eed);
    int stagnant = 0;
    rep.stopReason = first.cancelled ? "cancelled" : "generations";  // MG-4674: also with 0 generations a part of the first set is no result
    const Mutation ops[] = {Mutation::Phrase, Mutation::Rhythm, Mutation::Chord, Mutation::Octave, Mutation::Arrangement, Mutation::Instrumentation};
    for (int g = 1; !first.cancelled && g <= cfg.generations; ++g) {
        if (cancel && cancel->load()) { rep.stopReason = "cancelled"; break; }
        if (cfg.timeBudgetSeconds > 0 && seconds(t0) > cfg.timeBudgetSeconds) { rep.stopReason = "budget"; break; }
        auto keep = select(pop, cfg.selection);
        // MG-2312 T009: every song rejected and no elite kept leaves no parent; the best by score (rejected) carries on,
        // so the run continues and its report says the best does not pass. Runs without rules are unchanged.
        if (keep.empty() && !cfg.rules.empty())
            keep.push_back(static_cast<std::size_t>(std::max_element(pop.begin(), pop.end(), [](const Candidate& x, const Candidate& y) {
                                                        return x.score < y.score;
                                                    }) - pop.begin()));
        std::vector<Candidate> next;
        for (auto i : keep) next.push_back(pop[i]);
        int child = 0;
        while (static_cast<int>(next.size()) < cfg.population) {
            if (cancel && cancel->load()) { rep.stopReason = "cancelled"; break; }  // MG-4674: not only between generations
            const Candidate& p1 = next[static_cast<std::size_t>(rng.below(std::min<std::size_t>(next.size(), keep.size())))];
            Candidate c;
            c.generation = g;
            c.id = "c" + std::to_string(g) + "-" + std::to_string(child++);
            c.seed = p1.seed;
            c.comp = p1.comp;
            c.engineSwaps = p1.engineSwaps;
            c.lineage = {"parent " + p1.id};
            if (keep.size() > 1 && rng.chance(cfg.crossoverRate)) {
                const Candidate& p2 = next[static_cast<std::size_t>(rng.below(keep.size()))];
                auto x = crossover(p1.comp, p2.comp, rng, cfg.earlyNotes);
                if (x) {
                    c.engineSwaps = crossedEngineSwaps(p1, p2, x.value());
                    c.comp = std::move(x.value().child);
                    c.lineage.push_back("crossover with " + p2.id);
                }
            }
            if (rng.chance(cfg.mutationRate)) {
                Mutation m = ops[rng.below(6)];
                auto r = mutate(c.comp, m, rng, cfg.earlyNotes);
                if (!r.rewrittenTrack.empty()) gen::writeOverEngineSwaps(c.engineSwaps, r.rewrittenTrack, r.fromBar, r.toBar, {});
                c.lineage.push_back(r.applied ? "mutation " + mutationName(m) + ": " + r.description : "mutation " + mutationName(m) + " rejected");
            }
            std::string why;
            const bool pass = cfg.rules.empty() || passRules(cfg.rules, c, rep, why);  // MG-2312
            c.score = !pass ? kRejectedScore : score ? score(c.comp) : 0.0;
            rep.lineageLog.push_back(c.id + " <- " + c.lineage.front());
            if (!pass) rep.lineageLog.push_back(why);
            next.push_back(std::move(c));
        }
        if (rep.stopReason == "cancelled") break;
        pop = std::move(next);
        Candidate b = bestOf(pop);
        rep.generationsRun = g;
        if (b.score > rep.best.score + 1e-12) {
            RefinementTraceEntry e;  // MG-2312: what the new best changed against the previous best
            e.generation = g;
            e.from = rep.best.id;
            e.to = b.id;
            e.operations = b.lineage;
            e.delta = noteDelta(rep.best.comp, b.comp);
            e.scoreBefore = rep.best.score;
            e.scoreAfter = b.score;
            rep.trace.push_back(std::move(e));
            rep.best = b;
            stagnant = 0;
        } else ++stagnant;
        rep.bestPerGeneration.push_back(rep.best.score);
        if (stagnant >= cfg.stagnationLimit) { rep.stopReason = "stagnation"; break; }
    }
    rep.improved = rep.best.score > initial + 1e-12;
    if (!cfg.rules.empty()) rep.bestPassesRules = rep.best.score != kRejectedScore;
    return rep;
}

}  // namespace mg::evo
