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
#include <utility>
#include <vector>

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/ranking.h"
#include "midigenesis/evolution/crossover_catalog.h"
#include "midigenesis/evolution/diversity_search.h"
#include "midigenesis/evolution/evolution.h"
#include "midigenesis/evolution/local_refinement.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/state.h"
#include "music_context.h"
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
        if (auto v = analysis::objectiveValue(ob, findValue(m, ob.metricId)); v && std::isfinite(*v)) e["value"] = Json(*v);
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
    std::vector<std::string> parents;
    std::string operation;
    int generation = 0;
    Genome genome;
    bool accepted = false;
    std::string rejected;  // code
    std::vector<analysis::MetricValue> metrics;
    mgl::Transaction tx;
};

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
        if (hasSection) gene.section = g["section"].asString();
        else {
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
    const int population = static_cast<int>(a["population"].asInt(8));
    const int generations = static_cast<int>(a["generations"].asInt(3));
    const int budget = static_cast<int>(a["max_evaluations"].asInt(24));
    const int keep = static_cast<int>(a["keep"].asInt(1));
    const std::int64_t seed = a["seed"].asInt();
    RandomStream rng(static_cast<std::uint64_t>(seed));
    const mgl::Project& base = *t.value().project;

    std::vector<Individual> all;
    std::map<std::string, std::int64_t> rejectedCodes;
    std::string stop;
    auto evaluate = [&](Individual ind) {
        ind.id = "i" + std::to_string(all.size());
        ind.tx = transactionOf(genes, ind.genome, baseRevision);
        mgl::Project copy = base;
        const auto receipt = mgl::applyTransaction(copy, ind.tx);
        if (receipt.ok) {
            ind.accepted = true;
            ind.metrics = analysis::computeSymbolicMetrics(copy.score);
        } else {
            ind.rejected = "mgl.tx.rejected";
            for (const auto& d : receipt.diagnostics)
                if (d.severity == mgl::Severity::Error) { ind.rejected = d.code; break; }
            ++rejectedCodes[ind.rejected];
        }
        all.push_back(std::move(ind));
        return all.size() - 1;
    };
    // Rank order (indices into `all`) of the given accepted individuals.
    auto rankOrder = [&](const std::vector<std::size_t>& members) -> Result<std::vector<std::pair<std::size_t, int>>> {
        std::vector<analysis::RankCandidate> rc;
        for (auto m : members) rc.push_back({all[m].id, all[m].metrics});
        analysis::RankingOptions opt;
        opt.objectives = obs.value();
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
        std::string why;
        for (const auto& [code, n] : rejectedCodes) why += (why.empty() ? "" : ", ") + code + " x" + std::to_string(n);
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

    JsonArray inds;
    for (const auto& ind : all) {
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
            gj.push_back(std::move(x));
        }
        e["genome"] = Json(std::move(gj));
        if (ind.accepted) e["objectives"] = objectiveValuesJson(obs.value(), ind.metrics);
        else e["rejected"] = Json(ind.rejected);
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
    r["population_final"] = Json(std::move(fin));
    r["stored"] = Json(std::move(st));
    r["report"] = std::move(rep);
    r["diversity"] = std::move(div);
    r["replay"] = std::move(replay);
    r["note"] = Json("individuals are ordered on the stated objectives only; this is not a judgement of musical quality");
    return ok(std::move(r));
}

// ---------------- evolve.rank ----------------

ToolOutcome rank(const Json& a, ToolContext& ctx) {
    auto obs = objectivesFrom(a);
    if (!obs.ok()) return errorOutcome(obs.error().code + ": " + obs.error().message, "/objectives");
    std::vector<analysis::RankCandidate> rc;
    if (a["include_project"].asBool(true)) {
        auto t = targetOf(a, ctx, "none");
        if (!t.ok()) return fail(t.error());
        rc.push_back({"project", analysis::computeSymbolicMetrics(t.value().project->score)});
    }
    for (const auto& c : a["candidates"].isArray() ? a["candidates"].asArray() : JsonArray{}) {
        Json x = Json::object();
        x["session_id"] = a["session_id"];
        x["project_id"] = a["project_id"];
        x["candidate_id"] = c;
        auto t = resolveTarget(x, ctx);
        if (!t.ok()) return fail(t.error());
        rc.push_back({c.asString(), analysis::computeSymbolicMetrics(t.value().project->score)});
    }
    if (rc.empty()) return fail("mcp.evolve.nothing_to_rank", "include the project or give candidates", "/candidates");
    analysis::RankingOptions opt;
    opt.objectives = obs.value();
    opt.unknownPolicy = a["unknown_policy"].asString("incomparable") == "pessimistic" ? analysis::UnknownPolicy::Pessimistic : analysis::UnknownPolicy::Incomparable;
    auto r = analysis::rankCandidates(rc, opt);
    if (!r.ok()) return fail(r.error());
    JsonArray ranked;
    for (const auto& x : r.value().ranked) {
        Json e = Json::object();
        e["id"] = Json(x.id);
        e["rank"] = Json(static_cast<std::int64_t>(x.rank));
        e["front"] = Json(x.front);
        if (std::isfinite(x.crowding)) e["crowding"] = Json(x.crowding);
        e["boundary"] = Json(!std::isfinite(x.crowding));
        if (x.preferenceScore) e["preference"] = Json(*x.preferenceScore);
        e["dominated_by"] = Json(static_cast<std::int64_t>(x.dominatedBy));
        e["values"] = objectiveValuesJson(obs.value(), rc[x.index].metrics);
        JsonArray u;
        for (const auto& id : x.unknownObjectives) u.emplace_back(id);
        e["unknown_objectives"] = Json(std::move(u));
        ranked.push_back(std::move(e));
    }
    JsonArray fronts;
    for (const auto& f : r.value().fronts) {
        JsonArray ids;
        for (auto i : f) ids.emplace_back(rc[i].id);
        fronts.emplace_back(std::move(ids));
    }
    JsonArray archive;
    for (auto i : r.value().archive) archive.emplace_back(rc[i].id);
    Json out = Json::object();
    out["ranked"] = Json(std::move(ranked));
    out["fronts"] = Json(std::move(fronts));
    out["archive"] = Json(std::move(archive));
    out["policy"] = Json(analysis::unknownPolicyName(r.value().policy));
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
    const auto objectives = obs.value();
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
    auto r = evo::refine(start, cfg, score, vec);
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
    out["note"] = Json("preview on a copy; scores are weighted means of the stated objectives, not judgements of musical quality");
    if (bestOut) *bestOut = res.best;
    return ok(std::move(out));
}

ToolOutcome refinePreview(const Json& a, ToolContext& ctx) { return refineRun(a, ctx, nullptr); }

// MG-626 (MCP trial P1): the same deterministic refinement as evolve.refine, then its best state is kept as a session
// candidate (origin evolve_refine; the request is its replay). Refused with nothing stored when the run changed nothing
// or when locked material would change.
ToolOutcome refineKeep(const Json& a, ToolContext& ctx) {
    Composition best;
    ToolOutcome o = refineRun(a, ctx, &best);
    if (o.isError) return o;
    auto t = targetOf(a, ctx);
    if (!t.ok()) return fail(t.error());
    const mgl::Project& start = *t.value().project;
    if (o.structured["changed_notes"].asInt() + o.structured["added_notes"].asInt() + o.structured["removed_notes"].asInt() == 0)
        return fail("mcp.evolve.no_change", "the refinement accepted no change; nothing was stored");
    if (!o.structured["locked_notes_unchanged"].asBool(false) || !orch::lockViolations(start.score, best).empty())
        return fail("mcp.evolve.locked", "the refined state would change locked material; nothing was stored");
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
    addTool(r, "evolve.rank", "Rank versions on objectives",
            "Ranks the opened project and up to 16 of its candidates on stated objectives (more, less or a target band of symbolic "
            "metrics) by Pareto fronts, crowding distance and a weighted preference inside a front, with an explicit unknown policy and "
            "a diversity archive. A ranking on those objectives only, not a judgement of musical quality. Read only.",
            std::move(rin),
            parse(R"({"type":"object","required":["ranked","fronts","archive","policy","note"],"properties":{
              "ranked":{"type":"array","items":{"type":"object","required":["id","rank","front","boundary","dominated_by","values","unknown_objectives"],"properties":{
                "id":{"type":"string"},"rank":{"type":"integer"},"front":{"type":"integer"},"crowding":{"type":"number"},"boundary":{"type":"boolean"},
                "preference":{"type":"number"},"dominated_by":{"type":"integer"},"values":{"type":"array","items":{"type":"object"}},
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
    for (const char* k : {"method", "objectives", "seed"}) fin["required"].push(Json(k));
    addTool(r, "evolve.refine", "Preview a local refinement",
            "Refines a region of a copy of an opened project or candidate with mutation catalog proposals (hill climbing, beam, simulated "
            "annealing or Pareto acceptance) against the weighted mean of stated objectives, within a proposal budget of at most 100, and "
            "reports scores, accepted and rejected proposals, the stop reason and how many notes changed. Locked material and material "
            "outside the region are never changed. Preview only: nothing is stored.",
            std::move(fin),
            parse(R"({"type":"object","required":["revision","method","initial_score","best_score","proposals","accepted","rejected_by_operator","rejected_by_constraint","stop_reason","front_size","changed_notes","added_notes","removed_notes","locked_notes_unchanged","trajectory","note"],"properties":{
              "locked_notes_unchanged":{"type":"boolean"},
              "revision":{"type":"string"},"method":{"type":"string"},"initial_score":{"type":"number"},"best_score":{"type":"number"},"proposals":{"type":"integer"},
              "accepted":{"type":"integer"},"rejected_by_operator":{"type":"integer"},"rejected_by_constraint":{"type":"integer"},"stop_reason":{"type":"string"},
              "front_size":{"type":"integer"},"changed_notes":{"type":"integer"},"added_notes":{"type":"integer"},"removed_notes":{"type":"integer"},
              "trajectory":{"type":"array","items":{"type":"number"}},"note":{"type":"string"}}})"),
            {"score.read"}, SideEffect::ReadOnly, refinePreview);
    {  // MG-626: keep the refinement's best state as a candidate
        Json keepIn = r.find("evolve.refine")->inputSchema;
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
    Json gene = objectSchema({{"track", stringSchema(1, 64, "track name in the plan")}, {"section", stringSchema(1, 64, "section to regenerate (or from_bar/to_bar)")},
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
    for (const char* k : {"base_revision", "genes", "objectives", "seed"}) sin["required"].push(Json(k));
    addTool(r, "evolve.search", "Run a bounded evolutionary search",
            "Searches region regenerations of an opened project (or candidate): each gene names a part, a section or bar range and 1..8 "
            "allowed strategies; a genome picks a strategy and a seed per gene and is evaluated by applying its MGL transaction to a copy "
            "(locks and base revision enforced), ranked on stated objectives, varied by recombination and mutation, within hard caps "
            "(population <= 16, generations <= 8, evaluations <= 64). Returns the full lineage and stores the best keep <= 4 distinct "
            "genomes as candidates through the same transactions (each returned for exact replay). Deterministic from the seed; nothing "
            "is written to disk and the project is unchanged.",
            std::move(sin),
            parse(R"({"type":"object","required":["revision","individuals","population_final","stored","report","diversity","replay","note"],"properties":{
              "revision":{"type":"string"},"note":{"type":"string"},
              "individuals":{"type":"array","items":{"type":"object","required":["id","parents","operation","generation","genome"],"properties":{
                "id":{"type":"string"},"parents":{"type":"array","items":{"type":"string"}},"operation":{"type":"string","enum":["initial","mutation","recombination"]},
                "generation":{"type":"integer"},"genome":{"type":"array","items":{"type":"object","required":["track","strategy","seed"],"properties":{
                  "track":{"type":"string"},"strategy":{"type":"string"},"seed":{"type":"integer"}}}},
                "objectives":{"type":"array","items":{"type":"object"}},"rejected":{"type":"string"}}}},
              "population_final":{"type":"array","items":{"type":"object","required":["id","rank","front"],"properties":{"id":{"type":"string"},"rank":{"type":"integer"},"front":{"type":"integer"}}}},
              "stored":{"type":"array","items":{"type":"object","required":["individual","candidate_id","revision","transaction"],"properties":{
                "individual":{"type":"string"},"candidate_id":{"type":"string","pattern":"^c_[0-9a-f]{32}$"},"revision":{"type":"string"},"transaction":{"type":"string"}}}},
              "report":{"type":"object","required":["evaluations","rejected","generations","stop_reason","budget"],"properties":{
                "evaluations":{"type":"integer","minimum":0,"maximum":64},"rejected":{"type":"integer"},"generations":{"type":"integer"},
                "stop_reason":{"type":"string","enum":["budget","generations","deadline"]},"budget":{"type":"object"}}},
              "diversity":{"type":"object","required":["mean_nearest","distinct_genomes"],"properties":{"mean_nearest":{"type":"number"},"distinct_genomes":{"type":"integer"}}},
              "replay":{"type":"object","required":["seed","deterministic","note"],"properties":{"seed":{"type":"integer"},"deterministic":{"type":"boolean"},"note":{"type":"string"}}}}})"),
            {"candidate.write", "score.read"}, SideEffect::CandidateWrite, search);
    (void)kToolVersion;
}

}  // namespace mg::mcp
