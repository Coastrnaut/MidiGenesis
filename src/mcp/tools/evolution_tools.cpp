// MG-193 evolution tools (contract: specs/193-mg-193-evolution-tools/contracts/evolution-tools.md).
// evolve.search runs a bounded, seeded multiobjective search whose genomes are region regenerations (per gene a registered
// strategy and a seed for one part and region) expressed as MGL transactions: every genome is evaluated by applying its
// transaction to a copy of the target (locks and base revision enforced by the transaction engine; refusals are rejected
// evaluations), ranked with the MG-274 multiobjective ranking on the stated objectives, varied by uniform recombination and
// one-gene mutation, and the best genomes are stored as workspace candidates through the same transaction path. Hard caps bound
// population, generations, evaluations and stored candidates; every evaluated individual carries its lineage; all draws come
// from the explicit seed, so a repeated request reproduces lineage and candidate revisions, and each stored candidate's
// transaction re-creates it exactly. Ranking, catalog mutation (MG-277), crossover (MG-278) and local refinement (MG-280) are
// read-only previews on copies. Nothing is written to disk. Toolservice layer: no Qt, no I/O.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/core/lanes.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/ranking.h"
#include "midigenesis/core/section_place.h"
#include "midigenesis/evolution/crossover_catalog.h"
#include "midigenesis/evolution/diversity_search.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/evolution/local_refinement.h"
#include "midigenesis/evolution/melody_guards.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/orchestration/state.h"
#include "../music_context.h"
#include "tool_support.h"

namespace mg::mcp {

namespace {

using namespace support;

constexpr int kToolVersion = 1;
constexpr std::size_t kMaxIds = 256;
constexpr std::uint64_t kSeedRange = std::uint64_t{1} << 31;

const gen::GeneratorRegistry& registry() { return gen::GeneratorRegistry::builtin(); }

Result<Target> targetOf(const Json& a, ToolContext& ctx, const char* candidateKey = "candidate_id") {
    Json t = Json::object();
    t["session_id"] = a["session_id"];
    t["project_id"] = a["project_id"];
    if (a.contains(candidateKey)) t["candidate_id"] = a[candidateKey];
    return resolveTarget(t, ctx);
}

// ---------------- objectives ----------------

Result<std::vector<analysis::Objective>> objectivesFrom(const Json& a) {
    std::vector<analysis::Objective> out;
    const auto& list = a["objectives"].asArray();
    for (std::size_t i = 0; i < list.size(); ++i) {
        const Json& o = list[i];
        analysis::Objective ob;
        ob.metricId = o["metric"].asString();
        const auto* spec = analysis::findMetricSpec(ob.metricId);
        if (!spec || spec->family == "audio")
            return Error{"mcp.evaluate.unknown_metric", "objective " + std::to_string(i) + ": '" + ob.metricId + "' is not a registered symbolic metric"};
        const std::string sense = o["sense"].asString();
        ob.sense = sense == "more" ? analysis::ObjectiveSense::More : sense == "less" ? analysis::ObjectiveSense::Less : analysis::ObjectiveSense::Target;
        ob.weight = o["weight"].asDouble(1.0);
        ob.low = o["low"].asDouble(0.0);
        ob.high = o["high"].asDouble(1.0);
        if (ob.low > ob.high) return Error{"mcp.evaluate.bad_objective", "objective " + std::to_string(i) + ": low must not exceed high"};
        out.push_back(ob);
    }
    return out;
}

const analysis::MetricValue* findValue(const std::vector<analysis::MetricValue>& v, const std::string& id) {
    for (const auto& m : v)
        if (m.id == id) return &m;
    return nullptr;
}

Json objectiveValuesJson(const std::vector<analysis::Objective>& obs, const std::vector<analysis::MetricValue>& m) {
    JsonArray a;
    for (const auto& ob : obs) {
        Json e = Json::object();
        e["metric"] = Json(ob.metricId);
        if (auto v = analysis::objectiveValue(ob, findValue(m, ob.metricId)); v && std::isfinite(*v)) {
            e["value"] = Json(*v);  // kept for compatibility: the 0..1 satisfaction score
            e["score"] = Json(*v);  // MG-627: the same score under its own name
        }
        if (const auto* x = findValue(m, ob.metricId); x && !x->unknown && std::isfinite(x->value)) e["metric_value"] = Json(x->value);  // MG-627
        a.push_back(std::move(e));
    }
    return Json(std::move(a));
}

// Weighted mean of known objective values (0 when none known): the scalar used by refinement only.
double preference(const std::vector<analysis::Objective>& obs, const std::vector<analysis::MetricValue>& m) {
    double sum = 0.0, w = 0.0;
    for (const auto& ob : obs)
        if (auto v = analysis::objectiveValue(ob, findValue(m, ob.metricId)); v && std::isfinite(*v)) {
            sum += ob.weight * *v;
            w += ob.weight;
        }
    return w > 0.0 ? sum / w : 0.0;
}

Json objectiveSchema() {
    Json objective = objectSchema({{"metric", stringSchema(1, 64, "symbolic metric id (see metrics.catalog)", "^[a-z][a-z0-9_.]{0,63}$")},
                                   {"sense", enumSchema({"more", "less", "target"}, "preference on the 0..1 scale")},
                                   {"low", numberSchema(0, 1, "target band low (target only, default 0)")},
                                   {"high", numberSchema(0, 1, "target band high (target only, default 1)")},
                                   {"weight", numberSchema(0, 100, "weight (default 1)")}},
                                  {"metric", "sense"});
    Json s = Json::object();
    s["type"] = Json("array");
    s["minItems"] = Json(1);
    s["maxItems"] = Json(8);
    s["items"] = std::move(objective);
    return s;
}

JsonArray idList(const std::vector<StableId>& ids) {
    JsonArray a;
    for (std::size_t i = 0; i < ids.size() && i < kMaxIds; ++i) a.emplace_back(static_cast<std::int64_t>(ids[i]));
    return a;
}

// ---------------- MG-622 guards ----------------

struct GuardSettings {
    bool on = true;
    bool requireGate = false;
};
GuardSettings guardSettingsOf(const Json& a) { return {a["guards"].asBool(true), a["require_gate"].asBool(false)}; }

JsonArray stringList(const std::vector<std::string>& v) {
    JsonArray a;
    for (const auto& x : v) a.emplace_back(x);
    return a;
}

// Describes the guard table and the switches of this request (also when guards are off).
// MG-2122: bassStep (evolve.search) adds the bass guard to the note when guards are on.
Json guardsBlock(const GuardSettings& g, bool bassStep = false) {
    JsonArray bands;
    for (const auto& b : evo::defaultGuardBands()) {
        Json e = Json::object();
        e["id"] = Json(b.id);
        e["measure"] = Json(evo::guardMeasureName(b.measure));
        e["limit"] = Json(b.ceiling ? "ceiling" : "floor");
        e["bound"] = Json(b.bound);
        e["level"] = Json(evo::guardLevelName(b.level));
        JsonArray scopes;
        if (b.regionScope) scopes.emplace_back("region");
        if (b.songScope) scopes.emplace_back("song");
        e["scopes"] = Json(std::move(scopes));
        e["source"] = Json(clip(b.source));
        bands.push_back(std::move(e));
    }
    JsonArray objs;
    for (const auto& o : evo::defaultGuardObjectives()) {
        Json e = Json::object();
        e["metric"] = Json(o.objective.metricId);
        e["low"] = Json(o.objective.low);
        e["high"] = Json(o.objective.high);
        e["source"] = Json(clip(o.source));
        objs.push_back(std::move(e));
    }
    Json out = Json::object();
    out["version"] = Json(evo::kMelodyGuardsVersion);
    out["enabled"] = Json(g.on);
    out["require_gate"] = Json(g.requireGate);
    out["bands"] = Json(std::move(bands));
    out["objectives"] = Json(std::move(objs));
    std::string note = g.on ? "melody guards on symbolic metrics (heuristic bands, not calibrated), not judgements of musical quality; set guards false to turn them off"
                            : "melody guards are off for this request (guards: false)";
    if (g.on && bassStep)
        note += std::string("; bass guard ") + evo::kBassGuardsVersion +
                " on bass gene regions: a region keeping under half its notes is rejected (evolve.guard.bass_note_ratio), and a collapse "
                "(under half the notes, or one repeated pitch) raises evolve.guard_alarm.bass_collapse";
    out["note"] = Json(note);
    return out;
}

// The hard gate as evaluate.gate runs it: default configuration, locks checked against the opened project when the
// target is a candidate.
const Composition* lockReferenceOf(const Json& a, const Target& t, ToolContext& ctx) {
    if (!t.candidate) return nullptr;
    Session* s = ctx.workspace->session(a["session_id"].asString());
    return s ? &s->open.at(a["project_id"].asString()).project.score : nullptr;
}
analysis::GateResult gateOf(const Composition& c, const Composition* lockReference) {
    analysis::GateConfig cfg;
    cfg.lockReference = lockReference;
    return analysis::hardGate(c, cfg);
}
std::vector<std::string> gateErrorCodes(const analysis::GateResult& g) {
    std::vector<std::string> v;
    for (const auto& d : g.diagnostics)
        if (d.severity == Severity::Error && std::find(v.begin(), v.end(), d.code) == v.end()) v.push_back(d.code);
    return v;
}

// [from, to) ticks of MGL bars fromBar..toBar (1-based, inclusive): MGL bar 1 is the first section's first bar.
std::pair<Tick, Tick> barTicks(const Composition& c, int fromBar, int toBar) {
    const int offset = c.sections.empty() ? 0 : c.sections.front().startBar;
    return {c.timeMap.barToTick(offset + fromBar - 1), c.timeMap.barToTick(offset + toBar)};
}

// ---------------- evolve.search ----------------

struct Gene {
    std::string track;
    std::optional<std::string> section;
    int from = 0, to = 0;
    std::vector<std::string> strategies;
};

struct Allele {
    std::size_t strategy = 0;
    std::uint64_t seed = 0;
    bool operator==(const Allele&) const = default;
};
using Genome = std::vector<Allele>;

struct Individual {
    std::string id;
    int rejectedGene = -1;  // MG-627: gene index the refusal is attributed to, -1 when not attributable
    std::vector<std::string> parents;
    std::string operation;
    int generation = 0;
    Genome genome;
    bool accepted = false;
    std::string rejected;  // code
    std::vector<analysis::MetricValue> metrics;
    mgl::Transaction tx;
    std::vector<std::string> alarms;  // MG-622 soft guard alarms
    bool gatePassed = false;
    bool carriedOut = false;             // MG-4274: the edit was applied, so its swaps are known
    std::vector<gen::EngineSwap> swaps;  // MG-4274: regions that another engine wrote, or that are silent
};

// MG-4274: the swaps inside the region of one gene.
std::vector<gen::EngineSwap> swapsOfGene(const Gene& g, const std::vector<gen::EngineSwap>& swaps) {
    std::vector<gen::EngineSwap> out;
    for (const auto& s : swaps)
        if (s.track == g.track && (g.section ? s.section == *g.section : s.toBar >= g.from && s.fromBar <= g.to)) out.push_back(s);
    return out;
}

// The first swap of each engine that played (or of the silence). A long lineage uses it, so that the answer keeps its size limit.
std::vector<gen::EngineSwap> onePerPlayer(const std::vector<gen::EngineSwap>& swaps) {
    std::vector<gen::EngineSwap> out;
    for (const auto& s : swaps)
        if (std::none_of(out.begin(), out.end(), [&](const gen::EngineSwap& o) { return o.played == s.played; })) out.push_back(s);
    return out;
}

mgl::Transaction transactionOf(const std::vector<Gene>& genes, const Genome& g, const std::string& baseRevision) {
    mgl::Transaction tx;
    tx.baseRevision = baseRevision;
    for (std::size_t i = 0; i < genes.size(); ++i) {
        mgl::TxOp adjust;
        adjust.kind = mgl::TxOpKind::AdjustTrack;
        adjust.track = genes[i].track;
        adjust.engine = genes[i].strategies[g[i].strategy];
        mgl::TxOp regen;
        regen.kind = mgl::TxOpKind::RegeneratePhrase;
        regen.track = genes[i].track;
        regen.seed = g[i].seed;
        if (genes[i].section) regen.section = *genes[i].section;
        else {
            regen.from = genes[i].from;
            regen.to = genes[i].to;
        }
        tx.ops.push_back(adjust);
        tx.ops.push_back(regen);
    }
    return tx;
}

ToolOutcome search(const Json& a, ToolContext& ctx) {
    auto t = targetOf(a, ctx);
    if (!t.ok()) return fail(t.error());
    const std::string baseRevision = a["base_revision"].asString();
    if (baseRevision != t.value().revision)
        return fail("mgl.tx.stale_revision", "base_revision does not match the target's current revision; reload and retry", "/base_revision");
    auto obs = objectivesFrom(a);
    if (!obs.ok()) return errorOutcome(obs.error().code + ": " + obs.error().message, "/objectives");
    std::vector<Gene> genes;
    const auto& gl = a["genes"].asArray();
    for (std::size_t i = 0; i < gl.size(); ++i) {
        const Json& g = gl[i];
        const std::string path = "/genes/" + std::to_string(i);
        Gene gene;
        gene.track = g["track"].asString();
        const bool hasSection = g.contains("section"), hasBars = g.contains("from_bar") || g.contains("to_bar");
        if (hasSection == hasBars || (hasBars && (!g.contains("from_bar") || !g.contains("to_bar") || g["from_bar"].asInt() > g["to_bar"].asInt())))
            return fail("mcp.evolve.region", "give either section or from_bar <= to_bar", path);
        if (hasSection) {
            // A name that fits two sections is refused, "Chorus, bar 17" names one of them (MG-3561). A place is turned into its
            // bars, which the plan understands. A name that no section has is refused by the plan, as before.
            const Composition& song = t.value().project->score;
            gene.section = g["section"].asString();
            if (const auto at = findSection(song.sections, *gene.section); at.ok()) {
                const Section& s = song.sections[at.value()];
                if (s.label != *gene.section) {
                    gene.section.reset();
                    gene.from = s.startBar - song.sections.front().startBar + 1;
                    gene.to = gene.from + s.bars - 1;
                }
            } else if (at.error().code == "section.several") {
                return fail("mcp.evolve.region", at.error().message, path + "/section");
            }
        } else {
            gene.from = static_cast<int>(g["from_bar"].asInt());
            gene.to = static_cast<int>(g["to_bar"].asInt());
        }
        std::set<std::string> distinct;
        for (const auto& s : g["strategies"].asArray()) {
            if (!registry().contains(s.asString()) || !registry().enabled(s.asString()))
                return fail("mcp.evolve.unknown_strategy", "'" + s.asString() + "' is not an enabled registered strategy", path + "/strategies");
            if (distinct.insert(s.asString()).second) gene.strategies.push_back(s.asString());
        }
        genes.push_back(std::move(gene));
    }
    const GuardSettings gs = guardSettingsOf(a);
    const auto rankObjectives = evo::withGuardObjectives(obs.value(), gs.on);
    const int population = static_cast<int>(a["population"].asInt(8));
    const int generations = static_cast<int>(a["generations"].asInt(3));
    const int budget = static_cast<int>(a["max_evaluations"].asInt(24));
    const int keep = static_cast<int>(a["keep"].asInt(1));
    const std::int64_t seed = a["seed"].asInt();
    RandomStream rng(static_cast<std::uint64_t>(seed));
    const mgl::Project& base = *t.value().project;
    // MG-3580: a gene names its track by name or as "id:<n>". The plan knows tracks only by name, so a shared name is
    // refused (by name or by ID); an ID of a uniquely named track becomes that name; an unknown track is left as before.
    for (std::size_t gi = 0; gi < genes.size(); ++gi) {
        const auto lane = findLane(base.score, genes[gi].track);
        const std::string path = "/genes/" + std::to_string(gi) + "/track";
        if (!lane.ok() && lane.error().code == "lane.ambiguous") return fail("mcp.evolve.ambiguous_track", lane.error().message, path);
        if (!lane.ok()) continue;
        const std::string& name = base.score.tracks[lane.value()].name;
        std::size_t sharing = 0;
        for (const auto& tr : base.score.tracks) sharing += tr.name == name ? 1 : 0;
        if (sharing > 1)
            return fail("mcp.evolve.ambiguous_track", "track " + laneLabel(base.score, lane.value()) + " shares its name with another track, and the plan changes tracks by name", path);
        genes[gi].track = name;
    }
    const Composition* lockRef = lockReferenceOf(a, t.value(), ctx);
    // MG-622: the regenerated region of each gene (melodic tracks are guarded; others are skipped by the core check).
    std::vector<evo::GuardRegion> regions;
    std::map<std::string, int> regionGene;  // MG-627: guard region label -> gene index
    auto regionText = [&](const Gene& g) {
        return g.section ? "section " + *g.section : "bars " + std::to_string(g.from) + "-" + std::to_string(g.to);
    };
    for (std::size_t gi = 0; gi < genes.size(); ++gi) {
        const Gene& g = genes[gi];
        std::size_t ti = base.score.tracks.size();
        for (std::size_t k = 0; k < base.score.tracks.size(); ++k)
            if (base.score.tracks[k].name == g.track) { ti = k; break; }
        if (ti == base.score.tracks.size()) continue;
        evo::GuardRegion r;
        r.track = ti;
        if (g.section) {
            for (const auto& s : base.score.sections)
                if (s.label == *g.section) {
                    r.from = base.score.timeMap.barToTick(s.startBar);
                    r.to = base.score.timeMap.barToTick(s.startBar + s.bars);
                }
            r.label = g.track + " " + *g.section;
        } else {
            std::tie(r.from, r.to) = barTicks(base.score, g.from, g.to);
            r.label = g.track + " bars " + std::to_string(g.from) + "-" + std::to_string(g.to);
        }
        regionGene[r.label] = static_cast<int>(gi);
        if (r.to > r.from) regions.push_back(std::move(r));
    }

    std::vector<Individual> all;
    std::map<std::string, std::int64_t> rejectedCodes;
    std::map<std::pair<std::string, int>, std::int64_t> rejectedByGene;  // MG-627: (code, gene) -> count
    std::string stop;
    auto evaluate = [&](Individual ind) {
        ind.id = "i" + std::to_string(all.size());
        ind.tx = transactionOf(genes, ind.genome, baseRevision);
        mgl::Project copy = base;
        const auto receipt = mgl::applyTransaction(copy, ind.tx);
        ind.carriedOut = receipt.ok;
        ind.swaps = receipt.engineSwaps;
        if (receipt.ok && !orch::checkLocksBeforeSaving(base.score, copy.score).ok()) {
            ind.rejected = "locks.refused";  // MG-3558: turned down here, so the search can go on with others
            ++rejectedCodes[ind.rejected];
            ++rejectedByGene[{ind.rejected, ind.rejectedGene}];
        } else if (receipt.ok) {
            ind.accepted = true;
            ind.metrics = analysis::computeSymbolicMetrics(copy.score);
            std::string reject;
            if (gs.on) {
                // MG-2122: the bass guard joins the region step (reject codes reject, alarms go to guard_alarms).
                const auto rep = evo::mergeReports(evo::checkRegionGuards(copy.score, base.score, regions),
                                                   evo::checkBassRegionGuards(copy.score, base.score, regions));
                if (!rep.passed) {
                    reject = rep.rejectCodes().front();
                    for (const auto& f : rep.findings)
                        if (f.level == evo::GuardLevel::Reject && f.code == reject) {
                            if (auto it = regionGene.find(f.scope); it != regionGene.end()) ind.rejectedGene = it->second;
                            break;
                        }
                }
                ind.alarms = rep.alarmCodes();
            }
            const auto gate = gateOf(copy.score, lockRef);
            ind.gatePassed = gate.passed;
            if (reject.empty() && gs.requireGate && !gate.passed) {
                const auto codes = gateErrorCodes(gate);
                reject = codes.empty() ? "gate.failed" : codes.front();
            }
            if (!reject.empty()) {
                ind.accepted = false;
                ind.metrics.clear();
                ind.alarms.clear();
                ind.rejected = reject;
                ++rejectedCodes[reject];
                ++rejectedByGene[{reject, ind.rejectedGene}];
            }
        } else {
            ind.rejected = "mgl.tx.rejected";
            for (const auto& d : receipt.diagnostics)
                if (d.severity == mgl::Severity::Error) {
                    ind.rejected = d.code;
                    // MG-627: errors carry "/ops/<i>"; each gene contributes two operations (adjust, regenerate)
                    if (d.path.rfind("/ops/", 0) == 0) {
                        const std::string digits = d.path.substr(5, d.path.find('/', 5) == std::string::npos ? std::string::npos : d.path.find('/', 5) - 5);
                        if (!digits.empty() && digits.size() < 6 && std::all_of(digits.begin(), digits.end(), [](char ch) { return ch >= '0' && ch <= '9'; })) {
                            const int gi = std::stoi(digits) / 2;
                            if (gi < static_cast<int>(genes.size())) ind.rejectedGene = gi;
                        }
                    }
                    break;
                }
            ++rejectedCodes[ind.rejected];
            ++rejectedByGene[{ind.rejected, ind.rejectedGene}];
        }
        all.push_back(std::move(ind));
        return all.size() - 1;
    };
    // Rank order (indices into `all`) of the given accepted individuals.
    auto rankOrder = [&](const std::vector<std::size_t>& members) -> Result<std::vector<std::pair<std::size_t, int>>> {
        std::vector<analysis::RankCandidate> rc;
        for (auto m : members) rc.push_back({all[m].id, all[m].metrics});
        analysis::RankingOptions opt;
        opt.objectives = rankObjectives;
        auto r = analysis::rankCandidates(rc, opt);
        if (!r.ok()) return r.error();
        std::vector<std::pair<std::size_t, int>> out;
        for (const auto& x : r.value().ranked) out.emplace_back(members[x.index], x.front);
        return out;
    };
    auto canEvaluate = [&]() {
        if (static_cast<int>(all.size()) >= budget) { stop = "budget"; return false; }
        if (ctx.expired()) { stop = "deadline"; return false; }
        return true;
    };
    auto randomAllele = [&](const Gene& g) { return Allele{static_cast<std::size_t>(rng.below(g.strategies.size())), rng.below(kSeedRange)}; };

    std::vector<std::size_t> pop;
    for (int k = 0; k < population && canEvaluate(); ++k) {
        Individual ind;
        ind.operation = "initial";
        for (const auto& g : genes) ind.genome.push_back(randomAllele(g));
        const auto idx = evaluate(std::move(ind));
        if (all[idx].accepted) pop.push_back(idx);
    }
    int generationsDone = 0;
    for (int gen = 1; gen <= generations && stop.empty() && !pop.empty(); ++gen) {
        auto ranked = rankOrder(pop);
        if (!ranked.ok()) return fail(ranked.error());
        std::map<std::size_t, std::size_t> rankOf;
        for (std::size_t r = 0; r < ranked.value().size(); ++r) rankOf[ranked.value()[r].first] = r;
        auto tournament = [&]() {
            const std::size_t x = pop[static_cast<std::size_t>(rng.below(pop.size()))];
            const std::size_t y = pop[static_cast<std::size_t>(rng.below(pop.size()))];
            return rankOf[x] <= rankOf[y] ? x : y;
        };
        std::vector<std::size_t> offspring;
        bool complete = true;
        for (int k = 0; k < population; ++k) {
            if (!canEvaluate()) { complete = false; break; }
            Individual child;
            child.generation = gen;
            const std::size_t p1 = tournament();
            if (pop.size() >= 2 && rng.chance(0.5)) {
                const std::size_t p2 = tournament();
                child.operation = "recombination";
                child.parents = {all[p1].id, all[p2].id};
                for (std::size_t i = 0; i < genes.size(); ++i) child.genome.push_back(rng.chance(0.5) ? all[p1].genome[i] : all[p2].genome[i]);
            } else {
                child.operation = "mutation";
                child.parents = {all[p1].id};
                child.genome = all[p1].genome;
            }
            const std::size_t gi = static_cast<std::size_t>(rng.below(genes.size()));
            if (genes[gi].strategies.size() == 1 || rng.chance(0.7)) child.genome[gi].seed = rng.below(kSeedRange);
            else child.genome[gi].strategy = static_cast<std::size_t>(rng.below(genes[gi].strategies.size()));
            const auto idx = evaluate(std::move(child));
            if (all[idx].accepted) offspring.push_back(idx);
        }
        std::vector<std::size_t> uni = pop;
        uni.insert(uni.end(), offspring.begin(), offspring.end());
        auto r2 = rankOrder(uni);
        if (!r2.ok()) return fail(r2.error());
        pop.clear();
        for (const auto& [idx, front] : r2.value()) {
            (void)front;
            if (static_cast<int>(pop.size()) < population) pop.push_back(idx);
        }
        if (complete) generationsDone = gen;
        if (!complete) break;
    }
    if (stop.empty()) stop = "generations";
    if (pop.empty()) {
        if (stop == "deadline")  // MG-4285: the time ended the search, not the rejections
            return fail("mcp.tool.timeout", "the time limit ended the search before a version was accepted; nothing was stored; retry with a smaller search");
        std::string why;
        for (const auto& [key, n] : rejectedByGene) {
            why += (why.empty() ? "" : ", ") + key.first + " x" + std::to_string(n);
            if (key.second >= 0) {  // MG-627: name the failing gene, its track and region
                const Gene& g = genes[static_cast<std::size_t>(key.second)];
                why += " [gene " + std::to_string(key.second) + " " + g.track + " " + regionText(g) + "]";
            }
        }
        return fail("mcp.evolve.no_candidate", "no evaluation was accepted (" + why + "); nothing was stored");
    }
    auto finalRank = rankOrder(pop);
    if (!finalRank.ok()) return fail(finalRank.error());
    std::map<std::size_t, int> frontOf;
    for (const auto& [idx, front] : finalRank.value()) frontOf[idx] = front;

    // store the best `keep` distinct genomes (all or nothing)
    const std::string sid = a["session_id"].asString(), pid = a["project_id"].asString(), from = a["candidate_id"].asString("");
    std::vector<std::pair<std::size_t, const Candidate*>> stored;
    std::vector<Genome> keptGenomes;
    for (const auto& [idx, front] : finalRank.value()) {
        (void)front;
        if (static_cast<int>(stored.size()) >= keep) break;
        if (std::find(keptGenomes.begin(), keptGenomes.end(), all[idx].genome) != keptGenomes.end()) continue;
        auto c = ctx.workspace->createCandidate(sid, pid, all[idx].tx, from);
        if (!c.ok()) {
            for (const auto& s : stored) (void)ctx.workspace->discardCandidate(sid, s.second->id);
            return fail(c.error().code, c.error().message + " (no candidate was stored)");
        }
        keptGenomes.push_back(all[idx].genome);
        stored.emplace_back(idx, c.value());
    }

    const bool compact = a["compact"].asBool(false);  // MG-627: compact output omits the per-individual lineage
    std::size_t lineageSwaps = 0;  // MG-4274
    for (const auto& ind : all)
        for (const auto& g : genes) lineageSwaps += swapsOfGene(g, ind.swaps).size();
    JsonArray inds;
    for (const auto& ind : all) {
        if (compact) break;
        Json e = Json::object();
        e["id"] = Json(ind.id);
        JsonArray ps;
        for (const auto& p : ind.parents) ps.emplace_back(p);
        e["parents"] = Json(std::move(ps));
        e["operation"] = Json(ind.operation);
        e["generation"] = Json(ind.generation);
        JsonArray gj;
        for (std::size_t i = 0; i < genes.size(); ++i) {
            Json x = Json::object();
            x["track"] = Json(genes[i].track);
            x["strategy"] = Json(genes[i].strategies[ind.genome[i].strategy]);
            x["seed"] = Json(static_cast<std::int64_t>(ind.genome[i].seed));
            if (genes[i].section) x["section"] = Json(*genes[i].section);  // MG-627: the gene's region
            else {
                x["from_bar"] = Json(genes[i].from);
                x["to_bar"] = Json(genes[i].to);
            }
            if (ind.carriedOut) {  // MG-4274: `strategy` was asked for, these engines played
                const auto swaps = swapsOfGene(genes[i], ind.swaps);
                noteEngineSwaps(x, lineageSwaps > kMostEngineSwaps ? onePerPlayer(swaps) : swaps);
                x["engine_swap_count"] = Json(static_cast<std::int64_t>(swaps.size()));  // of all, also when the list is shortened
            }
            gj.push_back(std::move(x));
        }
        e["genome"] = Json(std::move(gj));
        if (ind.accepted) e["objectives"] = objectiveValuesJson(obs.value(), ind.metrics);
        else {
            e["rejected"] = Json(ind.rejected);
            if (ind.rejectedGene >= 0) e["rejected_gene"] = Json(ind.rejectedGene);  // MG-627
        }
        if (!ind.alarms.empty()) e["guard_alarms"] = Json(stringList(ind.alarms));
        inds.push_back(std::move(e));
    }
    JsonArray fin;
    std::vector<evo::Descriptor> descriptors;
    std::set<std::string> distinctGenomes;
    for (std::size_t r = 0; r < finalRank.value().size(); ++r) {
        const auto idx = finalRank.value()[r].first;
        Json e = Json::object();
        e["id"] = Json(all[idx].id);
        e["rank"] = Json(static_cast<std::int64_t>(r));
        e["front"] = Json(frontOf[idx]);
        fin.push_back(std::move(e));
        evo::Descriptor d;
        bool complete = true;
        for (const auto& ob : obs.value()) {
            auto v = analysis::objectiveValue(ob, findValue(all[idx].metrics, ob.metricId));
            if (!v) { complete = false; break; }
            d.push_back(*v);
        }
        if (complete) descriptors.push_back(std::move(d));
        std::string key;
        for (const auto& al : all[idx].genome) key += std::to_string(al.strategy) + ":" + std::to_string(al.seed) + ";";
        distinctGenomes.insert(key);
    }
    double meanNearest = 0.0;
    if (descriptors.size() >= 2) {
        for (std::size_t i = 0; i < descriptors.size(); ++i) {
            double best = std::numeric_limits<double>::infinity();
            for (std::size_t j = 0; j < descriptors.size(); ++j)
                if (i != j) best = std::min(best, evo::descriptorDistance(descriptors[i], descriptors[j]));
            meanNearest += best;
        }
        meanNearest /= static_cast<double>(descriptors.size());
    }
    JsonArray st;
    for (const auto& [idx, cand] : stored) {
        Json e = Json::object();
        e["individual"] = Json(all[idx].id);
        e["candidate_id"] = Json(cand->id);
        e["revision"] = Json(cand->revision);
        e["transaction"] = Json(mgl::transactionToJson(all[idx].tx).dump());
        e["gate_passed"] = Json(all[idx].gatePassed);
        e["gate_range_check_version"] = Json(static_cast<std::int64_t>(analysis::kRangeCheckVersion));  // MG-4139
        addHeard(e, cand->notes);
        noteEngineSwaps(e, cand->engineSwaps);
        noteDroppedNotes(e, cand->droppedNotes);
        st.push_back(std::move(e));
    }
    Json rep = Json::object();
    rep["evaluations"] = Json(static_cast<std::int64_t>(all.size()));
    std::int64_t rejected = 0;
    for (const auto& [code, n] : rejectedCodes) rejected += n;
    rep["rejected"] = Json(rejected);
    rep["generations"] = Json(generationsDone);
    rep["stop_reason"] = Json(stop);
    Json bud = Json::object();
    bud["population"] = Json(population);
    bud["generations"] = Json(generations);
    bud["max_evaluations"] = Json(budget);
    bud["keep"] = Json(keep);
    rep["budget"] = std::move(bud);
    Json div = Json::object();
    div["mean_nearest"] = Json(std::isfinite(meanNearest) ? meanNearest : 0.0);
    div["distinct_genomes"] = Json(static_cast<std::int64_t>(distinctGenomes.size()));
    Json replay = Json::object();
    replay["seed"] = Json(seed);
    replay["deterministic"] = Json(stop != "deadline");
    replay["note"] = Json("the same request on the same target reproduces lineage and candidate revisions; each transaction re-creates its candidate");
    Json r = Json::object();
    r["revision"] = Json(t.value().revision);
    r["individuals"] = Json(std::move(inds));
    r["compact"] = Json(compact);
    r["individuals_omitted"] = Json(compact ? static_cast<std::int64_t>(all.size()) : std::int64_t{0});
    r["population_final"] = Json(std::move(fin));
    r["stored"] = Json(std::move(st));
    r["report"] = std::move(rep);
    r["diversity"] = std::move(div);
    r["replay"] = std::move(replay);
    r["guards"] = guardsBlock(gs, true);
    r["note"] = Json("individuals are ordered on the stated objectives only; this is not a judgement of musical quality");
    return ok(std::move(r));
}

// ---------------- evolve.rank ----------------

ToolOutcome rank(const Json& a, ToolContext& ctx) {
    auto obs = objectivesFrom(a);
    if (!obs.ok()) return errorOutcome(obs.error().code + ": " + obs.error().message, "/objectives");
    const GuardSettings gs = guardSettingsOf(a);
    std::vector<analysis::RankCandidate> rc;
    std::vector<std::optional<bool>> gates;
    const Composition* projectScore = nullptr;
    {
        auto t = targetOf(a, ctx, "none");
        if (t.ok()) projectScore = &t.value().project->score;
    }
    if (a["include_project"].asBool(true)) {
        auto t = targetOf(a, ctx, "none");
        if (!t.ok()) return fail(t.error());
        rc.push_back({"project", analysis::computeSymbolicMetrics(t.value().project->score)});
        gates.emplace_back(gateOf(t.value().project->score, nullptr).passed);
    }
    for (const auto& c : a["candidates"].isArray() ? a["candidates"].asArray() : JsonArray{}) {
        Json x = Json::object();
        x["session_id"] = a["session_id"];
        x["project_id"] = a["project_id"];
        x["candidate_id"] = c;
        auto t = resolveTarget(x, ctx);
        if (!t.ok()) return fail(t.error());
        rc.push_back({c.asString(), analysis::computeSymbolicMetrics(t.value().project->score)});
        gates.emplace_back(gateOf(t.value().project->score, projectScore).passed);
    }
    if (rc.empty()) return fail("mcp.evolve.nothing_to_rank", "include the project or give candidates", "/candidates");
    analysis::RankingOptions opt;
    opt.objectives = obs.value();
    opt.unknownPolicy = a["unknown_policy"].asString("incomparable") == "pessimistic" ? analysis::UnknownPolicy::Pessimistic : analysis::UnknownPolicy::Incomparable;
    auto guarded = evo::rankWithGuards(rc, gates, opt, gs.on, gs.requireGate);
    if (!guarded.ok()) return fail(guarded.error());
    const auto* r = &guarded.value().library;
    JsonArray ranked;
    for (const auto& g : guarded.value().ranked) {
        const auto& x = g.ranked;
        Json e = Json::object();
        e["id"] = Json(x.id);
        e["rank"] = Json(static_cast<std::int64_t>(g.rank));
        e["front"] = Json(x.front);
        if (std::isfinite(x.crowding)) e["crowding"] = Json(x.crowding);
        e["boundary"] = Json(!std::isfinite(x.crowding));
        if (x.preferenceScore) e["preference"] = Json(*x.preferenceScore);
        e["dominated_by"] = Json(static_cast<std::int64_t>(x.dominatedBy));
        e["values"] = objectiveValuesJson(obs.value(), rc[x.index].metrics);
        JsonArray u;
        for (const auto& id : x.unknownObjectives) u.emplace_back(id);
        e["unknown_objectives"] = Json(std::move(u));
        e["eligible"] = Json(g.eligible);
        e["guard_findings"] = Json(stringList(g.guard.codes()));
        e["gate_passed"] = Json(g.gatePassed.value_or(false));
        e["gate_range_check_version"] = Json(static_cast<std::int64_t>(analysis::kRangeCheckVersion));  // MG-4139
        ranked.push_back(std::move(e));
    }
    JsonArray fronts;
    for (const auto& f : r->fronts) {
        JsonArray ids;
        for (auto i : f) ids.emplace_back(rc[i].id);
        fronts.emplace_back(std::move(ids));
    }
    JsonArray archive;
    for (auto i : r->archive) archive.emplace_back(rc[i].id);
    Json out = Json::object();
    out["ranked"] = Json(std::move(ranked));
    out["fronts"] = Json(std::move(fronts));
    out["archive"] = Json(std::move(archive));
    out["policy"] = Json(analysis::unknownPolicyName(r->policy));
    out["guards"] = guardsBlock(gs);
    out["note"] = Json("a ranking on the stated objectives only; it is not a judgement of musical quality");
    return ok(std::move(out));
}

// ---------------- previews ----------------

evo::MutationTarget regionOf(const Json& a) {
    evo::MutationTarget t;
    t.track = static_cast<int>(a["track"].asInt(-1));
    t.startBar = static_cast<int>(a["start_bar"].asInt(1)) - 1;
    t.bars = static_cast<int>(a["bars"].asInt(0));
    return t;
}

ToolOutcome mutate(const Json& a, ToolContext& ctx) {
    auto t = targetOf(a, ctx);
    if (!t.ok()) return fail(t.error());
    Composition copy = t.value().project->score;
    RandomStream rng(static_cast<std::uint64_t>(a["seed"].asInt()));
    auto r = evo::applyMutation(copy, a["op"].asString(), regionOf(a), rng);
    if (!r.ok()) return fail(r.error());
    const auto& m = r.value();
    Json rep = Json::object();
    rep["op"] = Json(m.opId);
    rep["track"] = Json(m.track);
    rep["region_start"] = Json(static_cast<std::int64_t>(m.regionStart));
    rep["region_end"] = Json(static_cast<std::int64_t>(m.regionEnd));
    rep["parameter"] = Json(m.parameter);
    rep["changed"] = Json(idList(m.changedNotes));
    rep["added"] = Json(idList(m.addedNotes));
    rep["removed"] = Json(idList(m.removedNotes));
    rep["changed_count"] = Json(static_cast<std::int64_t>(m.changedNotes.size()));
    rep["added_count"] = Json(static_cast<std::int64_t>(m.addedNotes.size()));
    rep["removed_count"] = Json(static_cast<std::int64_t>(m.removedNotes.size()));
    rep["changed_chords"] = Json(static_cast<std::int64_t>(m.changedChords.size()));
    rep["description"] = Json(clip(m.description));
    Json out = Json::object();
    out["revision"] = Json(t.value().revision);
    out["report"] = std::move(rep);
    out["note"] = Json("preview on a copy: nothing was changed; locked material is never changed by catalog operators");
    return ok(std::move(out));
}

ToolOutcome recombine(const Json& a, ToolContext& ctx) {
    auto ta = targetOf(a, ctx, "candidate_a");
    if (!ta.ok()) return fail(ta.error());
    auto tb = targetOf(a, ctx, "candidate_b");
    if (!tb.ok()) return fail(tb.error());
    auto kind = evo::crossoverKindFromName(a["kind"].asString());
    if (!kind.ok()) return fail(kind.error());
    evo::CrossoverOptions opt;
    opt.track = static_cast<int>(a["track"].asInt(-1));
    RandomStream rng(static_cast<std::uint64_t>(a["seed"].asInt()));
    auto r = evo::crossoverWithProvenance(ta.value().project->score, "a", tb.value().project->score, "b", kind.value(), rng, opt);
    if (!r.ok()) return fail(r.error());
    const auto& c = r.value();
    JsonArray spans;
    for (std::size_t i = 0; i < c.spans.size() && i < 64; ++i) {
        const auto& s = c.spans[i];
        Json e = Json::object();
        e["unit"] = Json(clip(s.unit, 64));
        e["start_bar"] = Json(s.startBar + 1);
        e["bars"] = Json(s.bars);
        e["parent"] = Json(std::string(1, s.parent));
        e["track"] = Json(s.track);
        e["source_start_bar"] = Json(s.sourceStartBar + 1);
        spans.push_back(std::move(e));
    }
    std::int64_t fromA = 0, fromB = 0, repaired = 0, chordsA = 0, chordsB = 0;
    for (const auto& n : c.noteOrigins) {
        (n.parent == 'B' ? fromB : fromA)++;
        repaired += n.repaired ? 1 : 0;
    }
    for (const auto& ch : c.chordOrigins) (ch.parent == 'B' ? chordsB : chordsA)++;
    JsonArray repairs;
    for (std::size_t i = 0; i < c.repairs.size() && i < 50; ++i) repairs.emplace_back(clip(c.repairs[i]));
    Json origins = Json::object();
    origins["a"] = Json(fromA);
    origins["b"] = Json(fromB);
    origins["repaired"] = Json(repaired);
    Json chords = Json::object();
    chords["a"] = Json(chordsA);
    chords["b"] = Json(chordsB);
    Json out = Json::object();
    out["kind"] = Json(evo::crossoverKindName(c.kind));
    out["spans"] = Json(std::move(spans));
    out["origins"] = std::move(origins);
    out["chords"] = std::move(chords);
    out["repairs"] = Json(std::move(repairs));
    out["transpose"] = Json(c.transpose);
    std::int64_t notes = 0;
    for (const auto& tr : c.child.tracks) notes += static_cast<std::int64_t>(tr.notes.size());
    out["notes"] = Json(notes);
    out["note"] = Json("preview on copies: the child is based on version a (its form, time map, key and locked material are kept); nothing was changed");
    return ok(std::move(out));
}

// The evolve.refine run; MG-626: `bestOut` (optional) receives the best state for evolve.refine_keep.
ToolOutcome refineRun(const Json& a, ToolContext& ctx, Composition* bestOut) {
    auto t = targetOf(a, ctx);
    if (!t.ok()) return fail(t.error());
    auto obs = objectivesFrom(a);
    if (!obs.ok()) return errorOutcome(obs.error().code + ": " + obs.error().message, "/objectives");
    auto method = evo::refinementMethodFromName(a["method"].asString());
    if (!method.ok()) return fail(method.error());
    evo::RefinementConfig cfg;
    cfg.method = method.value();
    cfg.region = regionOf(a);
    for (const auto& o : a["ops"].isArray() ? a["ops"].asArray() : JsonArray{}) {
        if (!evo::findMutationOp(o.asString())) return fail("mutation.unknown_op", "unknown mutation operator '" + o.asString() + "'", "/ops");
        cfg.ops.push_back(o.asString());
    }
    cfg.iterations = static_cast<int>(a["iterations"].asInt(20));
    cfg.beamWidth = 2;
    cfg.beamExpansions = 2;
    cfg.seed = static_cast<std::uint64_t>(a["seed"].asInt());
    const GuardSettings gs = guardSettingsOf(a);
    const auto objectives = evo::withGuardObjectives(obs.value(), gs.on);
    const Composition* lockRef = lockReferenceOf(a, t.value(), ctx);
    const evo::ScoreFn score = [objectives](const Composition& c) { return preference(objectives, analysis::computeSymbolicMetrics(c)); };
    const evo::ObjectivesFn vec = [objectives](const Composition& c) {
        const auto m = analysis::computeSymbolicMetrics(c);
        std::vector<double> v;
        for (const auto& ob : objectives) {
            auto x = analysis::objectiveValue(ob, findValue(m, ob.metricId));
            v.push_back(x && std::isfinite(*x) ? *x : 0.0);
        }
        return v;
    };
    const Composition& start = t.value().project->score;
    if (gs.requireGate) {
        const auto g = gateOf(start, lockRef);
        if (!g.passed) {
            std::string codes;
            for (const auto& c : gateErrorCodes(g)) codes += (codes.empty() ? "" : ", ") + c;
            return fail("mcp.evolve.gate_failed", "the start state fails the hard gate (" + codes + "); fix those errors first or set require_gate false");
        }
    }
    // MG-622: song-scope guards, plus the region when a melodic track is named.
    std::vector<evo::GuardRegion> regions;
    if (cfg.region.track >= 0 && static_cast<std::size_t>(cfg.region.track) < start.tracks.size()) {
        evo::GuardRegion gr;
        gr.track = static_cast<std::size_t>(cfg.region.track);
        gr.from = start.timeMap.barToTick(std::max(0, cfg.region.startBar));
        gr.to = cfg.region.bars > 0 ? start.timeMap.barToTick(std::max(0, cfg.region.startBar) + cfg.region.bars) : start.endTick() + 1;
        gr.label = ai::SentTrackNames(start).at(gr.track) + " region";
        regions.push_back(std::move(gr));
    }
    auto guardOf = [&start, regions](const Composition& c) {
        return evo::mergeReports(evo::checkSongGuards(analysis::computeSymbolicMetrics(c)), evo::checkRegionGuards(c, start, regions));
    };
    evo::GuardReport startGuard;
    if (gs.on) startGuard = guardOf(start);
    evo::ConstraintFn constraint;
    if (gs.on || gs.requireGate)
        constraint = [gs, startGuard, guardOf, lockRef](const Composition& c) {
            if (gs.on && !evo::newHardFindings(startGuard, guardOf(c)).empty()) return false;
            if (gs.requireGate && !gateOf(c, lockRef).passed) return false;
            return true;
        };
    auto r = evo::refine(start, cfg, score, vec, constraint);
    if (!r.ok()) return fail(r.error());
    const auto& res = r.value();
    std::map<StableId, Note> before;
    for (const auto& tr : start.tracks)
        for (const auto& n : tr.notes) before[n.id] = n;
    std::int64_t changed = 0, added = 0;
    std::set<StableId> seen;
    for (const auto& tr : res.best.tracks)
        for (const auto& n : tr.notes) {
            seen.insert(n.id);
            auto it = before.find(n.id);
            if (it == before.end()) ++added;
            else if (!(it->second == n)) ++changed;
        }
    std::int64_t removed = 0;
    for (const auto& [id, n] : before) removed += seen.count(id) ? 0 : 1;
    // lock audit: every locked note of the start state is present, unchanged, in the best state
    bool lockedUnchanged = true;
    std::map<StableId, const Note*> after;
    for (const auto& tr : res.best.tracks)
        for (const auto& n : tr.notes) after[n.id] = &n;
    for (const auto& tr : start.tracks)
        for (const auto& n : tr.notes)
            if (n.locked || tr.locked) {
                auto it = after.find(n.id);
                if (it == after.end() || !(*it->second == n)) lockedUnchanged = false;
            }
    JsonArray traj;
    for (std::size_t i = 0; i < res.bestTrajectory.size() && i < 100; ++i) traj.emplace_back(std::isfinite(res.bestTrajectory[i]) ? res.bestTrajectory[i] : 0.0);
    Json out = Json::object();
    out["revision"] = Json(t.value().revision);
    out["method"] = Json(res.method);
    out["initial_score"] = Json(res.initialScore);
    out["best_score"] = Json(res.bestScore);
    out["proposals"] = Json(res.proposals);
    out["accepted"] = Json(res.accepted);
    out["rejected_by_operator"] = Json(res.rejectedByOperator);
    out["rejected_by_constraint"] = Json(res.rejectedByConstraint);
    out["stop_reason"] = Json(res.stopReason);
    out["front_size"] = Json(static_cast<std::int64_t>(res.front.size()));
    out["changed_notes"] = Json(changed);
    out["added_notes"] = Json(added);
    out["removed_notes"] = Json(removed);
    out["locked_notes_unchanged"] = Json(lockedUnchanged);
    out["trajectory"] = Json(std::move(traj));
    out["best_guard_findings"] = Json(stringList(gs.on ? guardOf(res.best).codes() : std::vector<std::string>{}));
    out["best_gate_passed"] = Json(gateOf(res.best, lockRef).passed);
    out["best_gate_range_check_version"] = Json(static_cast<std::int64_t>(analysis::kRangeCheckVersion));  // MG-4139
    out["guards"] = guardsBlock(gs);
    out["note"] = Json("preview on a copy; scores are weighted means of the stated objectives, not judgements of musical quality");
    if (bestOut) *bestOut = res.best;
    return ok(std::move(out));
}

ToolOutcome refinePreview(const Json& a, ToolContext& ctx) { return refineRun(a, ctx, nullptr); }

// MG-626 (MCP trial P1): the same deterministic refinement as evolve.refine, then its best state is kept as a session
// candidate (origin evolve_refine; the request is its replay). Refused with nothing stored when the run changed nothing
// or when locked material would change. MG-1507: the request names the operator set it was made for. Another one, or none,
// is refused: the same request would give other notes than the candidate it is meant to re-create.
ToolOutcome refineKeep(const Json& a, ToolContext& ctx) {
    const std::string operators = a["operators_version"].asString("");
    if (operators != evo::kMutationCatalogVersion)
        return fail("mcp.evolve.operators_version",
                    (operators.empty() ? std::string("the request names no operators_version")
                                       : "the request was made for operators_version " + operators + ", which this version does not have") +
                        "; give " + evo::kMutationCatalogVersion + " to start a new refinement. An older request cannot be repeated; "
                        "the songs made so far stay valid. Nothing was stored", "/operators_version");
    Composition best;
    ToolOutcome o = refineRun(a, ctx, &best);
    if (o.isError) return o;
    auto t = targetOf(a, ctx);
    if (!t.ok()) return fail(t.error());
    const mgl::Project& start = *t.value().project;
    if (o.structured["changed_notes"].asInt() + o.structured["added_notes"].asInt() + o.structured["removed_notes"].asInt() == 0)
        return fail("mcp.evolve.no_change", "the refinement accepted no change; nothing was stored");
    if (!o.structured["locked_notes_unchanged"].asBool(false))
        return fail("mcp.evolve.locked", lockRefusal("the refined state would change locked material; nothing was stored."));
    if (const auto st = orch::checkLocksBeforeSaving(start.score, best); !st.ok())  // MG-3558
        return fail("mcp.evolve.locked", lockRefusal(clip(st.error().message)));
    Json replay = a;  // compact request: the same request on the same target re-creates this candidate
    auto c = ctx.workspace->storeCandidate(a["session_id"].asString(), a["project_id"].asString(), mgl::Project{start.plan, std::move(best)},
                                           a["candidate_id"].asString(""), "evolve_refine", replay.dump());
    if (!c.ok()) return fail(c.error().code, c.error().message + " (no candidate was stored)");
    o.structured["candidate_id"] = Json(c.value()->id);
    o.structured["candidate_revision"] = Json(c.value()->revision);
    o.structured["replay"] = Json(c.value()->replay);
    o.structured["note"] = Json("the best state is kept as a temporary session candidate (its plan is the starting plan; notes are refined); "
                                "the same request on the same target re-creates it; scores are not judgements of musical quality");
    return o;
}

ToolOutcome operators(const Json&, ToolContext&) {
    JsonArray muts;
    for (const auto& m : evo::mutationCatalog()) {
        Json e = Json::object();
        e["id"] = Json(m.id);
        e["family"] = Json(evo::mutationFamilyName(m.family));
        e["version"] = Json(m.version);
        e["description"] = Json(clip(m.description));
        e["changes"] = Json(clip(m.changes));
        e["preserves"] = Json(clip(m.preserves));
        e["pitched"] = Json(m.pitched);
        muts.push_back(std::move(e));
    }
    JsonArray kinds;
    for (auto k : evo::crossoverKinds()) kinds.emplace_back(evo::crossoverKindName(k));
    JsonArray methods;
    for (auto m : {evo::RefinementMethod::HillClimb, evo::RefinementMethod::Beam, evo::RefinementMethod::Annealing, evo::RefinementMethod::Pareto})
        methods.emplace_back(evo::refinementMethodName(m));
    Json out = Json::object();
    out["catalog_version"] = Json(evo::kMutationCatalogVersion);
    out["mutations"] = Json(std::move(muts));
    out["crossover_kinds"] = Json(std::move(kinds));
    out["refinement_methods"] = Json(std::move(methods));
    return ok(std::move(out));
}

std::vector<std::string> mutationIds() {
    std::vector<std::string> v;
    for (const auto& m : evo::mutationCatalog()) v.push_back(m.id);
    return v;
}

Json targetSchema() {
    return objectSchema({{"session_id", parse(kSessionIdSchema)}, {"project_id", parse(kProjectIdSchema)}, {"candidate_id", parse(kCandidateIdSchema)}},
                        {"session_id", "project_id"});
}

// MG-622 switches shared by evolve.search, evolve.rank and evolve.refine.
void addGuardSwitches(Json& s) {
    s["properties"]["guards"] = parse(R"J({"type":"boolean","description":"melody guards (default true): hard bands reject or demote degenerate melodies (interval entropy below 0.5, a regenerated region wider than 36 semitones), soft bands only raise alarms (stepwise above 0.75, range above two octaves, a regenerated region keeping under half its notes), and guard target bands are added to the objectives; false restores the unguarded behaviour"})J");
    s["properties"]["require_gate"] = parse(R"J({"type":"boolean","description":"require the hard validation gate to pass (default false): search rejects failing individuals, rank lists failing versions last, refine refuses failing states"})J");
}

Json parseS(const std::string& text) { return Json::parse(text).value(); }

// Output schema of the guards block.
const char* kGuardsOut = R"J({"type":"object","required":["version","enabled","require_gate","bands","objectives","note"],"properties":{
  "version":{"type":"string"},"enabled":{"type":"boolean"},"require_gate":{"type":"boolean"},"note":{"type":"string"},
  "bands":{"type":"array","items":{"type":"object","required":["id","measure","limit","bound","level","scopes","source"],"properties":{
    "id":{"type":"string"},"measure":{"type":"string"},"limit":{"type":"string","enum":["floor","ceiling"]},"bound":{"type":"number"},
    "level":{"type":"string","enum":["reject","alarm"]},"scopes":{"type":"array","items":{"type":"string"}},"source":{"type":"string"}}}},
  "objectives":{"type":"array","items":{"type":"object","required":["metric","low","high","source"],"properties":{
    "metric":{"type":"string"},"low":{"type":"number"},"high":{"type":"number"},"source":{"type":"string"}}}}}})J";

void addRegion(Json& s) {
    s["properties"]["track"] = intSchema(-1, 255, "track index, -1 = automatic (seeded among eligible tracks; default)");
    s["properties"]["start_bar"] = intSchema(1, 100000, "first bar of the region, 1-based (default 1)");
    s["properties"]["bars"] = intSchema(0, 1000, "bars in the region, 0 = whole piece (default)");
}

Json opIdSchema() {
    const auto ids = mutationIds();
    return ids.size() <= 256 ? enumSchema(ids, "mutation operator (see evolve.operators)")
                             : stringSchema(1, 64, "mutation operator (see evolve.operators)", "^[a-z][a-z0-9_.]{0,63}$");
}

}  // namespace

void registerEvolutionTools(ToolRegistry& r) {
    addTool(r, "evolve.operators", "List evolution operators",
            "Lists the mutation catalog (id, family, version, what changes, what is preserved), the crossover kinds and the local "
            "refinement methods available to the evolution tools. Read only.",
            objectSchema({}, {}),
            parse(R"({"type":"object","required":["catalog_version","mutations","crossover_kinds","refinement_methods"],"properties":{
              "catalog_version":{"type":"string"},"crossover_kinds":{"type":"array","items":{"type":"string"}},
              "refinement_methods":{"type":"array","items":{"type":"string"}},
              "mutations":{"type":"array","items":{"type":"object","required":["id","family","version","description","changes","preserves","pitched"],"properties":{
                "id":{"type":"string"},"family":{"type":"string"},"version":{"type":"integer"},"description":{"type":"string"},"changes":{"type":"string"},
                "preserves":{"type":"string"},"pitched":{"type":"boolean"}}}}}})"),
            {"catalog.read"}, SideEffect::ReadOnly, operators);

    Json rin = objectSchema({{"session_id", parse(kSessionIdSchema)}, {"project_id", parse(kProjectIdSchema)},
                             {"include_project", parse(R"J({"type":"boolean","description":"rank the opened project too (default true)"})J")},
                             {"objectives", objectiveSchema()},
                             {"unknown_policy", enumSchema({"incomparable", "pessimistic"}, "how unknown objective values compare (default incomparable)")}},
                            {"session_id", "project_id", "objectives"});
    Json cands = Json::object();
    cands["type"] = Json("array");
    cands["maxItems"] = Json(16);
    cands["items"] = parse(kCandidateIdSchema);
    rin["properties"]["candidates"] = std::move(cands);
    addGuardSwitches(rin);
    addTool(r, "evolve.rank", "Rank versions on objectives",
            "Ranks the opened project and up to 16 of its candidates on stated objectives (more, less or a target band of symbolic "
            "metrics) by Pareto fronts, crowding distance and a weighted preference inside a front, with an explicit unknown policy and "
            "a diversity archive. Melody guards are on by default: versions whose melody has interval entropy below 0.5 (and, with "
            "require_gate, versions failing the hard gate) are listed after every eligible version, and guard target bands are added to "
            "the objectives (guards false turns this off). values give per objective score (0..1 satisfaction; value is the same score, "
            "kept for compatibility) and metric_value (the metric's value). A ranking on those objectives only, not a judgement of "
            "musical quality. Read only.",
            std::move(rin),
            parseS(std::string(R"({"type":"object","required":["ranked","fronts","archive","policy","guards","note"],"properties":{"guards":)") + kGuardsOut + R"(,
              "ranked":{"type":"array","items":{"type":"object","required":["id","rank","front","boundary","dominated_by","values","unknown_objectives","eligible","guard_findings","gate_passed","gate_range_check_version"],"properties":{
                "eligible":{"type":"boolean"},"guard_findings":{"type":"array","items":{"type":"string"}},"gate_passed":{"type":"boolean"},"gate_range_check_version":{"type":"integer","minimum":1},
                "id":{"type":"string"},"rank":{"type":"integer"},"front":{"type":"integer"},"crowding":{"type":"number"},"boundary":{"type":"boolean"},
                "preference":{"type":"number"},"dominated_by":{"type":"integer"},"values":{"type":"array","items":{"type":"object","required":["metric"],"properties":{
                  "metric":{"type":"string"},"value":{"type":"number"},"score":{"type":"number","minimum":0,"maximum":1},"metric_value":{"type":"number"}}}},
                "unknown_objectives":{"type":"array","items":{"type":"string"}}}}},
              "fronts":{"type":"array","items":{"type":"array","items":{"type":"string"}}},"archive":{"type":"array","items":{"type":"string"}},
              "policy":{"type":"string"},"note":{"type":"string"}}})"),
            {"score.read"}, SideEffect::ReadOnly, rank);

    Json min = targetSchema();
    min["properties"]["op"] = opIdSchema();
    min["properties"]["seed"] = music::seedSchema();
    addRegion(min);
    min["required"].push(Json("op"));
    min["required"].push(Json("seed"));
    addTool(r, "evolve.mutate", "Preview a catalog mutation",
            "Applies one mutation catalog operator (motif, rhythm, harmony, arrangement or expression family) to a copy of an opened "
            "project or candidate in a region with an explicit seed and reports exactly what changed (region, parameter, changed, added "
            "and removed note ids, at most 256 each). Locked material is never changed. Preview only: nothing is stored.",
            std::move(min),
            parse(R"({"type":"object","required":["revision","report","note"],"properties":{"revision":{"type":"string"},"note":{"type":"string"},
              "report":{"type":"object","required":["op","track","region_start","region_end","parameter","changed","added","removed","changed_count","added_count","removed_count","changed_chords","description"],
                "properties":{"op":{"type":"string"},"track":{"type":"integer"},"region_start":{"type":"integer"},"region_end":{"type":"integer"},"parameter":{"type":"integer"},
                "changed":{"type":"array","items":{"type":"integer"}},"added":{"type":"array","items":{"type":"integer"}},"removed":{"type":"array","items":{"type":"integer"}},
                "changed_count":{"type":"integer"},"added_count":{"type":"integer"},"removed_count":{"type":"integer"},"changed_chords":{"type":"integer"},"description":{"type":"string"}}}}})"),
            {"score.read"}, SideEffect::ReadOnly, mutate);

    std::vector<std::string> kinds;
    for (auto k : evo::crossoverKinds()) kinds.push_back(evo::crossoverKindName(k));
    Json cin = objectSchema({{"session_id", parse(kSessionIdSchema)}, {"project_id", parse(kProjectIdSchema)}, {"candidate_a", parse(kCandidateIdSchema)},
                             {"candidate_b", parse(kCandidateIdSchema)}, {"kind", enumSchema(kinds, "crossover kind")},
                             {"track", intSchema(-1, 255, "track of version a for phrase, rhythm and motif crossover (-1 = automatic)")},
                             {"seed", music::seedSchema()}},
                            {"session_id", "project_id", "kind", "seed"});
    addTool(r, "evolve.recombine", "Preview a recombination",
            "Recombines version a (the project or candidate_a) with version b (the project or candidate_b) by section, phrase, rhythm, "
            "harmonic or motif crossover with alignment and repair, and reports provenance spans, note origins per parent, repairs and "
            "the tonic transposition. The child keeps version a's form, time map, key and locked material. Preview only: nothing is stored.",
            std::move(cin),
            parse(R"({"type":"object","required":["kind","spans","origins","chords","repairs","transpose","notes","note"],"properties":{
              "kind":{"type":"string"},"transpose":{"type":"integer"},"notes":{"type":"integer"},"note":{"type":"string"},
              "spans":{"type":"array","items":{"type":"object","required":["unit","start_bar","bars","parent","track","source_start_bar"],"properties":{
                "unit":{"type":"string"},"start_bar":{"type":"integer"},"bars":{"type":"integer"},"parent":{"type":"string"},"track":{"type":"integer"},"source_start_bar":{"type":"integer"}}}},
              "origins":{"type":"object","required":["a","b","repaired"],"properties":{"a":{"type":"integer"},"b":{"type":"integer"},"repaired":{"type":"integer"}}},
              "chords":{"type":"object","required":["a","b"],"properties":{"a":{"type":"integer"},"b":{"type":"integer"}}},
              "repairs":{"type":"array","items":{"type":"string"}}}})"),
            {"score.read"}, SideEffect::ReadOnly, recombine);

    Json fin = targetSchema();
    fin["properties"]["method"] = enumSchema({"hill_climb", "beam", "annealing", "pareto"}, "refinement method");
    fin["properties"]["objectives"] = objectiveSchema();
    Json ops = Json::object();
    ops["type"] = Json("array");
    ops["maxItems"] = Json(16);
    ops["items"] = opIdSchema();
    fin["properties"]["ops"] = std::move(ops);
    fin["properties"]["iterations"] = intSchema(1, 100, "proposal budget (default 20)");
    fin["properties"]["seed"] = music::seedSchema();
    addRegion(fin);
    addGuardSwitches(fin);
    for (const char* k : {"method", "objectives", "seed"}) fin["required"].push(Json(k));
    addTool(r, "evolve.refine", "Preview a local refinement",
            "Refines a region of a copy of an opened project or candidate with mutation catalog proposals (hill climbing, beam, simulated "
            "annealing or Pareto acceptance) against the weighted mean of stated objectives, within a proposal budget of at most 100, and "
            "reports scores, accepted and rejected proposals, the stop reason and how many notes changed. Locked material and material "
            "outside the region are never changed. Melody guards are on by default: guard target bands join the objectives and a "
            "state that adds a hard guard violation (interval entropy below 0.5, a region wider than 36 semitones) is refused; with "
            "require_gate every accepted state passes the hard gate (guards false turns the guards off). Preview only: nothing is stored.",
            std::move(fin),
            parseS(std::string(R"({"type":"object","required":["revision","method","initial_score","best_score","proposals","accepted","rejected_by_operator","rejected_by_constraint","stop_reason","front_size","changed_notes","added_notes","removed_notes","locked_notes_unchanged","trajectory","best_guard_findings","best_gate_passed","best_gate_range_check_version","guards","note"],"properties":{"guards":)") + kGuardsOut + R"(,
              "best_guard_findings":{"type":"array","items":{"type":"string"}},"best_gate_passed":{"type":"boolean"},"best_gate_range_check_version":{"type":"integer","minimum":1},
              "locked_notes_unchanged":{"type":"boolean"},
              "revision":{"type":"string"},"method":{"type":"string"},"initial_score":{"type":"number"},"best_score":{"type":"number"},"proposals":{"type":"integer"},
              "accepted":{"type":"integer"},"rejected_by_operator":{"type":"integer"},"rejected_by_constraint":{"type":"integer"},"stop_reason":{"type":"string"},
              "front_size":{"type":"integer"},"changed_notes":{"type":"integer"},"added_notes":{"type":"integer"},"removed_notes":{"type":"integer"},
              "trajectory":{"type":"array","items":{"type":"number"}},"note":{"type":"string"}}})"),
            {"score.read"}, SideEffect::ReadOnly, refinePreview);
    {  // MG-626: keep the refinement's best state as a candidate
        Json keepIn = r.find("evolve.refine")->inputSchema;
        // Not in `required`: the schema check would refuse a request without it with no word about the reason (refineKeep says it).
        keepIn["properties"]["operators_version"] =
            stringSchema(1, 32, std::string("always give this: the set of mutation operators the request is for, now ") + evo::kMutationCatalogVersion,
                         "^[a-z0-9.]{1,32}$");
        Json keepOut = r.find("evolve.refine")->outputSchema;
        keepOut["properties"]["candidate_id"] = parse(R"({"type":"string","pattern":"^c_[0-9a-f]{32}$"})");
        keepOut["properties"]["candidate_revision"] = parse(R"({"type":"string","maxLength":67})");
        keepOut["properties"]["replay"] = parse(R"({"type":"string","description":"the request that re-creates this candidate"})");
        for (const char* k : {"candidate_id", "candidate_revision", "replay"}) keepOut["required"].push(Json(k));
        addTool(r, "evolve.refine_keep", "Refine and keep the best as a candidate",
                "Runs exactly the refinement of evolve.refine (same input, same deterministic result) and keeps its best state as "
                "a temporary session candidate, so it can be compared, exported or handed to the person. Locked material and "
                "material outside the region never change; a run that changes nothing or would change locked material stores "
                "nothing. The project and its file are never changed.",
                std::move(keepIn), std::move(keepOut), {"candidate.write", "score.read"}, SideEffect::CandidateWrite, refineKeep);
    }

    Json strategies = Json::object();
    strategies["type"] = Json("array");
    strategies["minItems"] = Json(1);
    strategies["maxItems"] = Json(8);
    strategies["items"] = stringSchema(1, 64, "registered strategy id (see engines.search)", "^[a-z][a-z0-9_]{0,63}$");
    Json gene = objectSchema({{"track", stringSchema(1, 64, "track name in the plan, or id:<n> when names repeat")}, {"section", stringSchema(1, 64, "section to regenerate (or from_bar/to_bar)")},
                              {"from_bar", intSchema(1, 100000, "first bar (1-based, inclusive)")}, {"to_bar", intSchema(1, 100000, "last bar (1-based, inclusive)")},
                              {"strategies", strategies}},
                             {"track", "strategies"});
    Json genes = Json::object();
    genes["type"] = Json("array");
    genes["minItems"] = Json(1);
    genes["maxItems"] = Json(4);
    genes["items"] = std::move(gene);
    Json sin = targetSchema();
    sin["properties"]["base_revision"] = parse(kRevisionSchema);
    sin["properties"]["genes"] = std::move(genes);
    sin["properties"]["objectives"] = objectiveSchema();
    sin["properties"]["population"] = intSchema(2, 16, "population size (default 8)");
    sin["properties"]["generations"] = intSchema(1, 8, "generations (default 3)");
    sin["properties"]["max_evaluations"] = intSchema(1, 64, "hard evaluation budget including rejected evaluations (default 24)");
    sin["properties"]["keep"] = intSchema(1, 4, "best distinct individuals stored as candidates (default 1)");
    sin["properties"]["seed"] = music::seedSchema();
    addGuardSwitches(sin);
    sin["properties"]["compact"] = parse(R"J({"type":"boolean","description":"omit the per-individual lineage (individuals is empty, individuals_omitted counts them; default false)"})J");
    for (const char* k : {"base_revision", "genes", "objectives", "seed"}) sin["required"].push(Json(k));
    const auto withSwaps = [](Json out) {  // MG-4274: in each gene and in each stored candidate
        Json& gene = out["properties"]["individuals"]["items"]["properties"]["genome"]["items"];
        gene = withEngineSwaps(gene);
        Json& kept = out["properties"]["stored"]["items"];
        kept = withDroppedNotes(withEngineSwaps(kept));
        return out;
    };
    addTool(r, "evolve.search", "Run a bounded evolutionary search",
            "Searches region regenerations of an opened project (or candidate): each gene names a part, a section or bar range and 1..8 "
            "strategies; a genome picks a strategy and seed per gene, is applied as an MGL transaction to a copy (locks and base revision "
            "enforced), ranked on stated objectives and varied within hard caps (population <= 16, generations <= 8, evaluations <= 64). "
            "Returns the lineage (compact omits it) and stores the best keep <= 4 distinct genomes as candidates, each with its "
            "transaction. Melody guards are on by default (reject regenerated regions with interval entropy below 0.5 or wider than 36 "
            "semitones; guards false turns them off); require_gate rejects gate failures. Genome entries name their region; a refusal "
            "names its gene (rejected_gene; with no accepted evaluation the error names gene, track and region). Objective score is the "
            "0..1 satisfaction (value: same, kept), metric_value the metric. Deterministic; nothing is written to disk.",
            std::move(sin),
            withSwaps(parseS(std::string(R"({"type":"object","required":["revision","individuals","individuals_omitted","compact","population_final","stored","report","diversity","replay","guards","note"],"properties":{"guards":)") + kGuardsOut + R"(,
              "revision":{"type":"string"},"note":{"type":"string"},"compact":{"type":"boolean"},"individuals_omitted":{"type":"integer","minimum":0},
              "individuals":{"type":"array","items":{"type":"object","required":["id","parents","operation","generation","genome"],"properties":{
                "id":{"type":"string"},"parents":{"type":"array","items":{"type":"string"}},"operation":{"type":"string","enum":["initial","mutation","recombination"]},
                "generation":{"type":"integer"},"genome":{"type":"array","items":{"type":"object","required":["track","strategy","seed"],"properties":{
                  "track":{"type":"string"},"strategy":{"type":"string"},"seed":{"type":"integer"},"section":{"type":"string"},"from_bar":{"type":"integer"},"to_bar":{"type":"integer"}}}},
                "objectives":{"type":"array","items":{"type":"object","required":["metric"],"properties":{
                  "metric":{"type":"string"},"value":{"type":"number"},"score":{"type":"number","minimum":0,"maximum":1},"metric_value":{"type":"number"}}}},
                "rejected":{"type":"string"},"rejected_gene":{"type":"integer","minimum":0},"guard_alarms":{"type":"array","items":{"type":"string"}}}}},
              "population_final":{"type":"array","items":{"type":"object","required":["id","rank","front"],"properties":{"id":{"type":"string"},"rank":{"type":"integer"},"front":{"type":"integer"}}}},
              "stored":{"type":"array","items":{"type":"object","required":["individual","candidate_id","revision","transaction","gate_passed","gate_range_check_version"],"properties":{
                "heard":{"type":"array","maxItems":20,"description":"what now sounds different and why; tell the person","items":{"type":"string"}},
                "gate_passed":{"type":"boolean"},"gate_range_check_version":{"type":"integer","minimum":1},"individual":{"type":"string"},"candidate_id":{"type":"string","pattern":"^c_[0-9a-f]{32}$"},"revision":{"type":"string"},"transaction":{"type":"string"}}}},
              "report":{"type":"object","required":["evaluations","rejected","generations","stop_reason","budget"],"properties":{
                "evaluations":{"type":"integer","minimum":0,"maximum":64},"rejected":{"type":"integer"},"generations":{"type":"integer"},
                "stop_reason":{"type":"string","enum":["budget","generations","deadline"]},"budget":{"type":"object"}}},
              "diversity":{"type":"object","required":["mean_nearest","distinct_genomes"],"properties":{"mean_nearest":{"type":"number"},"distinct_genomes":{"type":"integer"}}},
              "replay":{"type":"object","required":["seed","deterministic","note"],"properties":{"seed":{"type":"integer"},"deterministic":{"type":"boolean"},"note":{"type":"string"}}}}})")),
            {"candidate.write", "score.read"}, SideEffect::CandidateWrite, search);
    (void)kToolVersion;
}

}  // namespace mg::mcp
