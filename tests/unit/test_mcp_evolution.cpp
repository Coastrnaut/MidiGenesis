// MG-193 evolution tools. Acceptance: budget caps, lineage and deterministic replay. evolve.search runs a bounded, seeded
// search over region regenerations expressed as MGL transactions; the test checks the evaluation cap, the lineage structure,
// that the same request in a fresh workspace gives the same lineage and candidate revisions, and that each stored candidate is
// recreated exactly by applying its recorded transaction with candidate.create. Ranking and previews (mutation, crossover,
// refinement) are compared with library calls on copies; locked material and the project revision never change.
#include "mg_test_main.h"
#include <QtTest>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../support/mcp_workspace_fixture.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/ranking.h"
#include "midigenesis/core/region_locks.h"
#include "midigenesis/evolution/crossover_catalog.h"
#include "midigenesis/evolution/melody_guards.h"
#include "midigenesis/evolution/mutation_catalog.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mgl/transaction.h"

using namespace mg;
namespace mcp = mg::mcp;
using mgtest::args;

namespace {

const char* kDuo = R"(MGL 1
COMPOSITION "Duo study"
TEMPO 112
KEY D_MINOR
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
HARMONY main { i | VI | III | VII }
TRACK BASS { ROLE bass; ENGINE bass_octave; FOLLOW HARMONY; REGISTER D2..D3 }
TRACK LEAD { ROLE lead; ENGINE contour_arch }
)";

Json target(const mgtest::McpWorkspaceFixture::Opened& o) { return args({{"session_id", Json(o.session)}, {"project_id", Json(o.project)}}); }

Json with(Json j, std::initializer_list<std::pair<const char*, Json>> kv) {
    for (const auto& [k, v] : kv) j[k] = v;
    return j;
}

Json objectives() {
    return Json(JsonArray{args({{"metric", Json("pitch.range_semitones")}, {"sense", Json("more")}}),
                          args({{"metric", Json("texture.polyphony_mean")}, {"sense", Json("target")}, {"low", Json(0.2)}, {"high", Json(0.7)}})});
}

Json searchArgs(const mgtest::McpWorkspaceFixture::Opened& o, int population, int generations, int budget, int keep, int seed) {
    Json genes(JsonArray{args({{"track", Json("LEAD")}, {"section", Json("B")},
                               {"strategies", Json(JsonArray{Json("contour_arch"), Json("contour_wave"), Json("contour_ascending")})}}),
                         args({{"track", Json("BASS")}, {"from_bar", Json(1)}, {"to_bar", Json(4)},
                               {"strategies", Json(JsonArray{Json("bass_octave"), Json("bass_walking")})}})});
    // MG-622: these cases test budget, lineage, replay and locks with the wide contour engines (which the default melody
    // guards reject as range sweeps), so they run with the guards explicitly off (the pre-MG-622 behaviour).
    return with(target(o), {{"base_revision", Json(o.revision)}, {"genes", genes}, {"objectives", objectives()}, {"population", Json(population)},
                            {"generations", Json(generations)}, {"max_evaluations", Json(budget)}, {"keep", Json(keep)}, {"seed", Json(seed)},
                            {"guards", Json(false)}});
}

// Result without per-session candidate ids (those are minted randomly per session).
std::string replayView(Json r) {
    for (auto& s : r.mutObject().at("stored").mutArray()) s.mutObject().erase("candidate_id");
    return r.dump();
}

}  // namespace

class TestMcpEvolution : public QObject {
    Q_OBJECT
private slots:
    void toolsRegistered();
    void searchBudgetAndLineage();
    void deterministicReplay();
    void searchRespectsLocksAndRevision();
    void rankMatchesLibrary();
    void mutatePreview();
    void recombinePreview();
    void refinePreview();
    void geneTrackByStableId();  // MG-3580
    void refineKeep();  // MG-626
};

void TestMcpEvolution::toolsRegistered() {
    const auto reg = mcp::builtinRegistry();
    const auto* ops = reg.find("evolve.operators");
    QVERIFY(ops && ops->sideEffect == mcp::SideEffect::ReadOnly && ops->capabilities == std::vector<std::string>{"catalog.read"});
    for (const char* n : {"evolve.rank", "evolve.mutate", "evolve.recombine", "evolve.refine"}) {
        const auto* t = reg.find(n);
        QVERIFY2(t, n);
        QCOMPARE(t->sideEffect, mcp::SideEffect::ReadOnly);
        QVERIFY(t->capabilities == std::vector<std::string>{"score.read"});
    }
    const auto* s = reg.find("evolve.search");
    QVERIFY(s);
    QCOMPARE(s->sideEffect, mcp::SideEffect::CandidateWrite);
    QVERIFY((s->capabilities == std::vector<std::string>{"candidate.write", "score.read"}));
    mgtest::McpWorkspaceFixture f({});
    auto r = f.call("evolve.operators", Json::object());
    QVERIFY2(!r.isError, r.text.c_str());
    QCOMPARE(r.structured["mutations"].size(), evo::mutationCatalogSize());
    QCOMPARE(r.structured["crossover_kinds"].size(), evo::crossoverKinds().size());
}

void TestMcpEvolution::searchBudgetAndLineage() {
    struct Case { int population, generations, budget; };
    for (const Case c : {Case{4, 2, 7}, Case{3, 1, 64}, Case{6, 3, 5}, Case{2, 2, 64}}) {
        mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
        const auto o = f.open("duo.mgl");
        auto r = f.call("evolve.search", searchArgs(o, c.population, c.generations, c.budget, 2, 11));
        QVERIFY2(!r.isError, r.text.c_str());
        const Json& rep = r.structured["report"];
        const std::int64_t evals = rep["evaluations"].asInt();
        QVERIFY(evals <= c.budget);
        QVERIFY(evals <= c.population * (c.generations + 1));
        QCOMPARE(static_cast<std::int64_t>(r.structured["individuals"].size()), evals);
        const std::string stop = rep["stop_reason"].asString();
        QVERIFY2(stop == "budget" || stop == "generations", stop.c_str());
        if (stop == "budget") QCOMPARE(evals, static_cast<std::int64_t>(c.budget));
        if (stop == "generations") QCOMPARE(rep["generations"].asInt(), static_cast<std::int64_t>(c.generations));
        // lineage
        std::set<std::string> seen;
        for (const auto& ind : r.structured["individuals"].asArray()) {
            const std::string op = ind["operation"].asString();
            QVERIFY2(op == "initial" || op == "mutation" || op == "recombination", op.c_str());
            const auto& parents = ind["parents"].asArray();
            if (op == "initial") QCOMPARE(parents.size(), std::size_t{0});
            if (op == "mutation") QCOMPARE(parents.size(), std::size_t{1});
            if (op == "recombination") QCOMPARE(parents.size(), std::size_t{2});
            for (const auto& p : parents) QVERIFY2(seen.count(p.asString()), ("parent not earlier: " + p.asString()).c_str());
            QCOMPARE(ind["genome"].size(), std::size_t{2});
            seen.insert(ind["id"].asString());
        }
        QVERIFY(!r.structured["stored"].asArray().empty());
        QVERIFY(r.structured["stored"].size() <= 2);
        // project unchanged; stored candidates exist
        auto* s = f.ws()->session(o.session);
        QCOMPARE(mgl::revisionOf(s->open.at(o.project).project), o.revision);
        for (const auto& st : r.structured["stored"].asArray()) QVERIFY(s->candidates.count(st["candidate_id"].asString()));
    }
    // schema caps
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    QVERIFY(f.call("evolve.search", searchArgs(o, 17, 1, 10, 1, 1)).isError);
    QVERIFY(f.call("evolve.search", searchArgs(o, 4, 9, 10, 1, 1)).isError);
    QVERIFY(f.call("evolve.search", searchArgs(o, 4, 1, 65, 1, 1)).isError);
    QVERIFY(f.call("evolve.search", searchArgs(o, 4, 1, 10, 5, 1)).isError);
    QCOMPARE(f.ws()->session(o.session)->candidates.size(), std::size_t{0});
}

void TestMcpEvolution::deterministicReplay() {
    std::string first;
    std::vector<std::pair<std::string, std::string>> stored;  // transaction, revision
    for (int run = 0; run < 2; ++run) {
        mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
        const auto o = f.open("duo.mgl");
        auto r = f.call("evolve.search", searchArgs(o, 4, 2, 10, 2, 2026));
        QVERIFY2(!r.isError, r.text.c_str());
        QVERIFY(r.structured["replay"]["deterministic"].asBool());
        const std::string view = replayView(r.structured);
        if (run == 0) {
            first = view;
            for (const auto& st : r.structured["stored"].asArray()) stored.emplace_back(st["transaction"].asString(), st["revision"].asString());
        } else {
            QCOMPARE(view, first);
        }
        // replay each stored candidate from its recorded transaction
        for (const auto& [tx, rev] : stored) {
            auto c = f.call("candidate.create", with(target(o), {{"transaction", Json(tx)}}));
            QVERIFY2(!c.isError, c.text.c_str());
            QCOMPARE(c.structured["revision"].asString(), rev);
        }
    }
    // a different seed explores differently
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    auto other = f.call("evolve.search", searchArgs(o, 4, 2, 10, 2, 7));
    QVERIFY(replayView(other.structured) != first);
}

void TestMcpEvolution::searchRespectsLocksAndRevision() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    auto* s = f.ws()->session(o.session);
    auto stale = f.call("evolve.search", with(searchArgs(o, 3, 1, 6, 1, 1), {{"base_revision", Json("r1-" + std::string(64, '0'))}}));
    QVERIFY2(stale.isError && stale.text.find("stale") != std::string::npos, stale.text.c_str());
    auto unknown = searchArgs(o, 3, 1, 6, 1, 1);
    unknown["genes"].mutArray()[0]["strategies"] = Json(JsonArray{Json("no_such_strategy")});
    auto u = f.call("evolve.search", unknown);
    QVERIFY(u.isError && u.text.find("mcp.evolve.unknown_strategy") != std::string::npos);
    // lock LEAD: every evaluation is rejected by the transaction engine, nothing stored
    auto& proj = s->open.at(o.project);
    for (auto& t : proj.project.score.tracks)
        if (t.name == "LEAD") t.locked = true;
    proj.revision = mgl::revisionOf(proj.project);
    auto locked = f.call("evolve.search", with(searchArgs(o, 3, 1, 6, 1, 1), {{"base_revision", Json(proj.revision)}}));
    QVERIFY(locked.isError);
    QVERIFY2(locked.text.find("mcp.evolve.no_candidate") != std::string::npos && locked.text.find("mgl.tx.locked_track") != std::string::npos,
             locked.text.c_str());
    QCOMPARE(s->candidates.size(), std::size_t{0});

    // MG-3558: a region lock on the searched bars turns every evaluation down while the search runs; nothing is stored
    for (auto& t : proj.project.score.tracks) t.locked = false;
    RegionLock keep;
    keep.id = "rl1";
    keep.start = 0;
    keep.end = 4 * 1920;
    keep.reason = "keep the opening";
    QVERIFY(setRegionLocks(proj.project.score, {keep}).ok());
    proj.revision = mgl::revisionOf(proj.project);
    auto region = f.call("evolve.search", with(searchArgs(o, 3, 1, 6, 1, 1), {{"base_revision", Json(proj.revision)}}));
    QVERIFY2(region.isError && region.text.find("mcp.evolve.no_candidate") != std::string::npos && region.text.find("locks.refused x") != std::string::npos,
             region.text.c_str());
    QCOMPARE(s->candidates.size(), std::size_t{0});

    // MG-3561: where two sections have one name, the name alone is refused before the search; a place names one of them
    {
        mgtest::McpWorkspaceFixture two({{"duo.mgl", kDuo}});
        const auto ot = two.open("duo.mgl");
        auto place = searchArgs(ot, 3, 1, 6, 1, 1);
        place["genes"].mutArray()[0]["section"] = Json("B, bar 5");
        const auto placed = two.call("evolve.search", place);
        QVERIFY2(!placed.isError, placed.text.c_str());
        auto& tp = two.ws()->session(ot.session)->open.at(ot.project);
        tp.project.score.sections[0].label = "B";
        tp.revision = mgl::revisionOf(tp.project);
        const std::size_t stored = two.ws()->session(ot.session)->candidates.size();
        const auto both = two.call("evolve.search", with(searchArgs(ot, 3, 1, 6, 1, 1), {{"base_revision", Json(tp.revision)}}));
        QVERIFY2(both.isError && both.text.find("mcp.evolve.region") != std::string::npos && both.text.find("B, bar 1; B, bar 5") != std::string::npos, both.text.c_str());
        QCOMPARE(two.ws()->session(ot.session)->candidates.size(), stored);
    }

    // candidate store with one free slot: a search keeping two candidates is refused and stores nothing
    mgtest::McpWorkspaceFixture g({{"duo.mgl", kDuo}});
    const auto og = g.open("duo.mgl");
    auto* sg = g.ws()->session(og.session);
    const std::size_t limit = g.ws()->limits().maxCandidates;
    for (std::size_t i = 0; i + 1 < limit; ++i) {
        auto c = g.call("arrangement.apply", with(target(og), {{"base_revision", Json(og.revision)},
                                                               {"changes", Json(JsonArray{args({{"track", Json("BASS")}, {"velocity_offset", Json(static_cast<int>(i % 20) + 1)}})})}}));
        QVERIFY2(!c.isError, c.text.c_str());
    }
    QCOMPARE(sg->candidates.size(), limit - 1);
    auto full = g.call("evolve.search", searchArgs(og, 4, 1, 8, 2, 3));
    QVERIFY2(full.isError && full.text.find("no candidate was stored") != std::string::npos, full.text.c_str());
    QCOMPARE(sg->candidates.size(), limit - 1);
}

void TestMcpEvolution::rankMatchesLibrary() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    auto* s = f.ws()->session(o.session);
    auto sr = f.call("evolve.search", searchArgs(o, 4, 1, 8, 3, 5));
    QVERIFY2(!sr.isError, sr.text.c_str());
    JsonArray cands;
    std::vector<analysis::RankCandidate> lib;
    lib.push_back({"project", analysis::computeSymbolicMetrics(s->open.at(o.project).project.score)});
    for (const auto& st : sr.structured["stored"].asArray()) {
        const std::string cid = st["candidate_id"].asString();
        cands.emplace_back(cid);
        lib.push_back({cid, analysis::computeSymbolicMetrics(s->candidates.at(cid).project.score)});
    }
    // MG-622: guards false gives exactly the library ranking on the stated objectives.
    auto r = f.call("evolve.rank", with(target(o), {{"candidates", Json(cands)}, {"objectives", objectives()}, {"guards", Json(false)}}));
    QVERIFY2(!r.isError, r.text.c_str());
    QVERIFY(!r.structured["guards"]["enabled"].asBool(true));
    analysis::RankingOptions opt;
    opt.objectives.resize(2);
    opt.objectives[0].metricId = "pitch.range_semitones";
    opt.objectives[1].metricId = "texture.polyphony_mean";
    opt.objectives[1].sense = analysis::ObjectiveSense::Target;
    opt.objectives[1].low = 0.2;
    opt.objectives[1].high = 0.7;
    auto expected = analysis::rankCandidates(lib, opt);
    QVERIFY(expected.ok());
    const auto& ranked = r.structured["ranked"].asArray();
    QCOMPARE(ranked.size(), expected.value().ranked.size());
    for (std::size_t i = 0; i < ranked.size(); ++i) {
        QCOMPARE(ranked[i]["id"].asString(), expected.value().ranked[i].id);
        QCOMPARE(ranked[i]["front"].asInt(), static_cast<std::int64_t>(expected.value().ranked[i].front));
    }
    QVERIFY(r.structured["note"].asString().find("stated objectives") != std::string::npos);
    // MG-622: guards on (default) gives the guarded core ranking (guard objectives added, guard-failing versions last).
    auto guarded = f.call("evolve.rank", with(target(o), {{"candidates", Json(cands)}, {"objectives", objectives()}}));
    QVERIFY2(!guarded.isError, guarded.text.c_str());
    auto expectedGuarded = evo::rankWithGuards(lib, {}, opt, true, false);
    QVERIFY(expectedGuarded.ok());
    const auto& gr = guarded.structured["ranked"].asArray();
    QCOMPARE(gr.size(), expectedGuarded.value().ranked.size());
    for (std::size_t i = 0; i < gr.size(); ++i) {
        QCOMPARE(gr[i]["id"].asString(), expectedGuarded.value().ranked[i].ranked.id);
        QCOMPARE(gr[i]["eligible"].asBool(), expectedGuarded.value().ranked[i].eligible);
    }
    auto bad = f.call("evolve.rank", with(target(o), {{"candidates", Json(JsonArray{Json("c_" + std::string(32, '0'))})}, {"objectives", objectives()}}));
    QVERIFY(bad.isError && bad.text.find("mcp.workspace.unknown_candidate") != std::string::npos);
}

void TestMcpEvolution::mutatePreview() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    auto* s = f.ws()->session(o.session);
    auto& proj = s->open.at(o.project);
    // lock the first LEAD note: it must never be reported as changed
    StableId lockedId = 0;
    for (auto& t : proj.project.score.tracks)
        if (t.name == "LEAD" && !t.notes.empty()) { t.notes.front().locked = true; lockedId = t.notes.front().id; }
    proj.revision = mgl::revisionOf(proj.project);
    const std::string rev = proj.revision;
    int applied = 0;
    for (const auto& info : evo::mutationCatalog()) {
        auto r = f.call("evolve.mutate", with(target(o), {{"op", Json(info.id)}, {"seed", Json(3)}}));
        Composition copy = proj.project.score;
        RandomStream rng(3);
        auto lib = evo::applyMutation(copy, info.id, evo::MutationTarget{}, rng);
        QCOMPARE(r.isError, !lib.ok());
        if (!lib.ok()) {
            QVERIFY2(r.text.find(lib.error().code) != std::string::npos, r.text.c_str());
            continue;
        }
        ++applied;
        QCOMPARE(r.structured["report"]["changed_count"].asInt(), static_cast<std::int64_t>(lib.value().changedNotes.size()));
        QCOMPARE(r.structured["report"]["added_count"].asInt(), static_cast<std::int64_t>(lib.value().addedNotes.size()));
        for (const auto& id : r.structured["report"]["changed"].asArray()) QVERIFY(id.asInt() != static_cast<std::int64_t>(lockedId));
        QCOMPARE(r.structured["revision"].asString(), rev);
    }
    QVERIFY(applied > 0);
    QCOMPARE(mgl::revisionOf(proj.project), rev);
    QVERIFY(f.call("evolve.mutate", with(target(o), {{"op", Json("no.such_op")}, {"seed", Json(1)}})).isError);
}

void TestMcpEvolution::recombinePreview() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    auto* s = f.ws()->session(o.session);
    auto c = f.call("generator.apply", with(target(o), {{"base_revision", Json(o.revision)}, {"track", Json("LEAD")}, {"strategy", Json("contour_wave")},
                                                        {"seed", Json(4)}, {"section", Json("A")}}));
    QVERIFY2(!c.isError, c.text.c_str());
    const std::string cid = c.structured["candidate_id"].asString();
    for (auto kind : evo::crossoverKinds()) {
        const std::string name = evo::crossoverKindName(kind);
        auto r = f.call("evolve.recombine", with(target(o), {{"candidate_b", Json(cid)}, {"kind", Json(name)}, {"seed", Json(8)}}));
        RandomStream rng(8);
        auto lib = evo::crossoverWithProvenance(s->open.at(o.project).project.score, "a", s->candidates.at(cid).project.score, "b", kind, rng);
        QCOMPARE(r.isError, !lib.ok());
        if (!lib.ok()) continue;
        QCOMPARE(r.structured["spans"].size(), std::min<std::size_t>(64, lib.value().spans.size()));
        std::int64_t fromB = 0;
        for (const auto& n : lib.value().noteOrigins) fromB += n.parent == 'B' ? 1 : 0;
        QCOMPARE(r.structured["origins"]["b"].asInt(), fromB);
        QCOMPARE(r.structured["transpose"].asInt(), std::int64_t{lib.value().transpose});
    }
    QCOMPARE(mgl::revisionOf(s->open.at(o.project).project), o.revision);
}

void TestMcpEvolution::refinePreview() {
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    auto o = f.open("duo.mgl");
    {
        // lock the first two LEAD notes: refinement must leave them unchanged
        auto& proj = f.ws()->session(o.session)->open.at(o.project);
        for (auto& t : proj.project.score.tracks)
            if (t.name == "LEAD")
                for (std::size_t i = 0; i < t.notes.size() && i < 2; ++i) t.notes[i].locked = true;
        proj.revision = mgl::revisionOf(proj.project);
        o.revision = proj.revision;
    }
    for (const char* method : {"hill_climb", "annealing", "pareto", "beam"}) {
        Json a = with(target(o), {{"method", Json(method)}, {"objectives", objectives()}, {"iterations", Json(12)}, {"seed", Json(5)}, {"track", Json(1)}});
        auto r = f.call("evolve.refine", a);
        QVERIFY2(!r.isError, (std::string(method) + " " + r.text).c_str());
        QVERIFY(r.structured["proposals"].asInt() <= 12);
        QVERIFY2(r.structured["locked_notes_unchanged"].asBool(), method);
        QVERIFY(r.structured["trajectory"].size() <= 100);
        auto again = f.call("evolve.refine", a);
        QCOMPARE(again.structured.dump(), r.structured.dump());
    }
    QVERIFY(f.call("evolve.refine", with(target(o), {{"method", Json("hill_climb")}, {"objectives", objectives()}, {"iterations", Json(101)}, {"seed", Json(1)}})).isError);
    QCOMPARE(mgl::revisionOf(f.ws()->session(o.session)->open.at(o.project).project), o.revision);
}

// MG-626: evolve.refine_keep runs exactly the evolve.refine refinement and keeps the best state as a session candidate;
// evolve.refine stays a read-only preview. The server only runs it with the candidate.write grant (declared capability).
void TestMcpEvolution::refineKeep() {
    const auto reg = mcp::builtinRegistry();
    const auto* keep = reg.find("evolve.refine_keep");
    QVERIFY(keep);
    QCOMPARE(keep->sideEffect, mcp::SideEffect::CandidateWrite);
    QVERIFY((keep->capabilities == std::vector<std::string>{"candidate.write", "score.read"}));
    // the input of evolve.refine and one field more: the operator set (MG-1507)
    Json withOperators = reg.find("evolve.refine")->inputSchema;
    withOperators["properties"]["operators_version"] = keep->inputSchema["properties"]["operators_version"];
    QVERIFY(withOperators["properties"]["operators_version"]["description"].asString().find(evo::kMutationCatalogVersion) != std::string::npos);
    QCOMPARE(keep->inputSchema.dump(), withOperators.dump());
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    auto o = f.open("duo.mgl");
    {
        auto& proj = f.ws()->session(o.session)->open.at(o.project);
        for (auto& t : proj.project.score.tracks)
            if (t.name == "LEAD")
                for (std::size_t i = 0; i < t.notes.size() && i < 2; ++i) t.notes[i].locked = true;
        proj.revision = mgl::revisionOf(proj.project);
        o.revision = proj.revision;
    }
    Json a = with(target(o), {{"method", Json("hill_climb")}, {"objectives", objectives()}, {"iterations", Json(20)}, {"seed", Json(5)}, {"track", Json(1)}});
    const Json previewRequest = a;
    auto preview = f.call("evolve.refine", a);
    QVERIFY2(!preview.isError, preview.text.c_str());
    a["operators_version"] = Json(evo::kMutationCatalogVersion);
    auto kept = f.call("evolve.refine_keep", a);
    QVERIFY2(!kept.isError, kept.text.c_str());
    // the report equals the preview's report
    for (const char* k : {"best_score", "initial_score", "accepted", "changed_notes", "added_notes", "removed_notes", "locked_notes_unchanged", "trajectory"})
        QCOMPARE(kept.structured[k].dump(), preview.structured[k].dump());
    const std::string cid = kept.structured["candidate_id"].asString();
    auto* s = f.ws()->session(o.session);
    QVERIFY(s->candidates.count(cid));
    const auto& cand = s->candidates.at(cid);
    QCOMPARE(cand.origin, std::string("evolve_refine"));
    QCOMPARE(cand.revision, kept.structured["candidate_revision"].asString());
    QCOMPARE(mgl::revisionOf(cand.project), cand.revision);
    // the stored request names its operator set and re-creates the candidate as it stands
    const Json replay = Json::parse(kept.structured["replay"].asString()).value();
    QCOMPARE(replay["operators_version"].asString(), std::string(evo::kMutationCatalogVersion));
    const auto replayed = f.call("evolve.refine_keep", replay);
    QVERIFY2(!replayed.isError, replayed.text.c_str());
    QCOMPARE(replayed.structured["candidate_revision"].asString(), kept.structured["candidate_revision"].asString());
    // a request for another operator set, or one that names none, is refused with the reason and stores nothing
    const std::size_t candidates = s->candidates.size();
    Json first = replay, unnamed = previewRequest;
    first["operators_version"] = Json("mg.mutations.v1");
    for (const Json& old : {first, unnamed}) {
        const auto refused = f.call("evolve.refine_keep", old);
        QVERIFY(refused.isError);
        QVERIFY2(refused.text.find("mcp.evolve.operators_version") != std::string::npos, refused.text.c_str());
        QVERIFY2(refused.text.find("stay valid") != std::string::npos, refused.text.c_str());
    }
    QCOMPARE(s->candidates.size(), candidates);
    // locked notes kept exactly
    std::map<StableId, Note> locked;
    for (const auto& t : s->open.at(o.project).project.score.tracks)
        for (const auto& n : t.notes)
            if (n.locked) locked[n.id] = n;
    QVERIFY(!locked.empty());
    std::size_t found = 0;
    for (const auto& t : cand.project.score.tracks)
        for (const auto& n : t.notes)
            if (auto it = locked.find(n.id); it != locked.end()) found += (it->second == n) ? 1 : 0;
    QCOMPARE(found, locked.size());
    // deterministic: same request, same revision; the opened project is unchanged
    auto again = f.call("evolve.refine_keep", a);
    QVERIFY(!again.isError);
    QCOMPARE(again.structured["candidate_revision"].asString(), kept.structured["candidate_revision"].asString());
    QCOMPARE(mgl::revisionOf(s->open.at(o.project).project), o.revision);
    // a run that can change nothing (every note of the track locked) is refused and stores nothing
    const std::size_t stored = s->candidates.size();
    {
        auto& proj = f.ws()->session(o.session)->open.at(o.project);
        for (auto& t : proj.project.score.tracks)
            if (t.name == "LEAD")
                for (auto& n : t.notes) n.locked = true;
        proj.revision = mgl::revisionOf(proj.project);
        o.revision = proj.revision;
    }
    auto none = f.call("evolve.refine_keep", with(target(o), {{"method", Json("hill_climb")}, {"objectives", objectives()}, {"iterations", Json(20)}, {"seed", Json(5)}, {"track", Json(1)}, {"operators_version", Json(evo::kMutationCatalogVersion)}}));
    QVERIFY(none.isError);
    QVERIFY2(none.text.find("mcp.evolve.no_change") != std::string::npos, none.text.c_str());
    QCOMPARE(s->candidates.size(), stored);
}

// MG-3580: a gene names its track by name or as "id:<n>". A name two tracks share is refused (by name and by ID), never
// the first match; the ID of a uniquely named track works like its name. Written, not run (BUILD-1000).
void TestMcpEvolution::geneTrackByStableId() {
    auto geneArgs = [](const mgtest::McpWorkspaceFixture::Opened& o, const std::string& revision, const std::string& track) {
        Json genes(JsonArray{args({{"track", Json(track)}, {"section", Json("B")},
                                   {"strategies", Json(JsonArray{Json("contour_arch"), Json("contour_wave")})}})});
        return with(target(o), {{"base_revision", Json(revision)}, {"genes", genes}, {"objectives", objectives()}, {"population", Json(4)},
                                {"generations", Json(1)}, {"max_evaluations", Json(10)}, {"keep", Json(1)}, {"seed", Json(1)}, {"guards", Json(false)}});
    };
    {
        mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
        const auto o = f.open("duo.mgl");
        auto& proj = f.ws()->session(o.session)->open.at(o.project);
        StableId leadId = 0;
        for (const auto& t : proj.project.score.tracks)
            if (t.name == "LEAD") leadId = t.id;
        QVERIFY(leadId != 0);
        auto byId = f.call("evolve.search", geneArgs(o, o.revision, "id:" + std::to_string(leadId)));
        QVERIFY2(!byId.isError, byId.text.c_str());
        QVERIFY(byId.text.find("ambiguous_track") == std::string::npos);
    }
    mgtest::McpWorkspaceFixture f({{"duo.mgl", kDuo}});
    const auto o = f.open("duo.mgl");
    auto& proj = f.ws()->session(o.session)->open.at(o.project);
    StableId leadId = 0;
    for (auto& t : proj.project.score.tracks)
        if (t.name == "LEAD") { t.name = "BASS"; leadId = t.id; }
    proj.revision = mgl::revisionOf(proj.project);
    const std::size_t before = f.ws()->session(o.session)->candidates.size();
    for (const std::string& ref : {std::string("BASS"), "id:" + std::to_string(leadId)}) {
        auto r = f.call("evolve.search", geneArgs(o, proj.revision, ref));
        QVERIFY2(r.isError, ref.c_str());
        QVERIFY2(r.text.find("mcp.evolve.ambiguous_track") != std::string::npos, r.text.c_str());
    }
    QCOMPARE(f.ws()->session(o.session)->candidates.size(), before);
}

MG_QTEST_MAIN(test_mcp_evolution, TestMcpEvolution)
#include "test_mcp_evolution.moc"
