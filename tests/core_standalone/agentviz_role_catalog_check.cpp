// MG-467 role catalog view (Qt-free, every preset): the 20 role contracts in contract order with capabilities equal to
// the role, task-kind, coordinator and tool tables (independent oracle loops); a durable session on the memory store
// whose stored tasks give the four statuses (available, assigned, skipped, completed) plus contract only, each with a
// unique word and symbol and exact counts; the composer-session word mapping; a source that cannot be read gives
// "unknown" everywhere; unknown roles are counted apart; reading writes nothing; no percentages or estimates.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role_catalog_view.h"
#include "midigenesis/orchestration/role_tools.h"
#include "midigenesis/orchestration/session_service.h"
#include "midigenesis/orchestration/task_dag.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/session_record.h"
#include "midigenesis/workspace/store.h"

namespace {
int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::printf("FAIL %s\n", what);
        ++failures;
    }
}

using namespace mg;
using namespace mg::orch;

// Everything a write could change.
std::string storeDigest(ws::WorkspaceStore& store) {
    auto r = store.read().value();
    std::string d = std::to_string(r->maxSequence().value()) + "|";
    auto branches = r->branches().value();
    for (const auto& b : branches) d += b.name + "=" + (b.head ? b.head->str() : "-") + ";";
    auto sessions = r->sessions().value();
    for (const auto& s : sessions) {
        d += s.id.str() + ":" + std::string(ws::sessionStatusName(s.status)) + ";";
        auto tasks = r->tasks(s.id).value();
        for (const auto& t : tasks) d += t.id.str() + "/" + std::string(ws::taskStatusName(t.status)) + "/" + std::to_string(t.updatedAt.ms) + ";";
    }
    d += "|events=" + std::to_string(r->events(100000).value().size());
    return d;
}

const RoleCatalogEntry& entry(const RoleCatalog& c, const char* role) {
    static RoleCatalogEntry none;
    const auto* e = c.find(role);
    return e ? *e : none;
}
}  // namespace

MG_TEST_MAIN(agentviz_role_catalog_check) {
    // ---- US1: contracts and capabilities, no session ----
    const auto& profiles = builtinRoleProfiles();
    check(profiles.size() == 20, "20 built-in profiles");
    const RoleCatalog none = buildRoleCatalog(nullptr);
    check(none.entries.size() == 20, "20 entries");
    std::size_t runnable = 0;
    for (std::size_t i = 0; i < profiles.size() && i < none.entries.size(); ++i) {
        const auto& p = profiles[i];
        const auto& e = none.entries[i];
        check(e.id == p.id && e.title == p.title && e.stage == p.stage, "contract order and fields");
        check(e.responsibilities == p.responsibilities && e.outputs == p.outputs && e.inputs == p.inputs && e.limits == p.limits,
              "contract lists");
        // Oracle: independent loops over the tables.
        std::vector<std::string> kinds;
        for (auto k : allTaskKinds())
            if (roleForTaskKind(k) == p.id) kinds.emplace_back(taskKindName(k));
        const auto stage = coordinatorStage(p.id);
        check(e.capability.taskKinds == kinds, "task kinds oracle");
        check(e.capability.coordinatorStage.has_value() == stage.has_value(), "coordinator oracle");
        if (stage) check(*e.capability.coordinatorStage == sessionStageName(*stage), "coordinator stage name");
        check(e.capability.toolCount == roleToolNames(p.id).size(), "tool count oracle");
        check(e.capability.proposesChanges == p.proposesChanges && e.capability.mayUseProvider == p.mayUseProvider, "flags");
        const bool isRunnable = !kinds.empty() || stage.has_value();
        check(e.capability.runnable == isRunnable, "runnable");
        check(e.status == (isRunnable ? RoleCatalogStatus::Available : RoleCatalogStatus::ContractOnly), "no-session status");
        check(e.total == 0 && e.countsText() == "no task", "no tasks");
        if (isRunnable) ++runnable;
        check(!capabilityText(e.capability).empty(), "capability text");
        if (!p.mayUseProvider) check(capabilityText(e.capability).find("never consults a model provider") != std::string::npos, "offline-only wording");
    }
    check(runnable == 19, "19 runnable roles (MG-1589: the five opt-in specialists have the proposal stage; the coordinator stays contract only)");
    check(entry(none, "coordinator").status == RoleCatalogStatus::ContractOnly, "coordinator contract only");
    check(none.text().find("contract only") != std::string::npos, "text names contract only");

    // Cues: unique words and symbols for the six statuses, every colour token exists in all three themes.
    {
        std::set<std::string> words, symbols;
        for (auto s : {RoleCatalogStatus::Available, RoleCatalogStatus::Assigned, RoleCatalogStatus::Skipped, RoleCatalogStatus::Completed,
                       RoleCatalogStatus::ContractOnly, RoleCatalogStatus::Unknown}) {
            const auto w = roleCatalogStatusWord(s);
            const auto cue = vizCue(w);
            check(cue.word == w, "cue word");
            words.emplace(w);
            symbols.emplace(cue.symbol);
            for (const char* theme : {"light", "dark", "high-contrast"}) check(vizThemeColor(theme, cue.colorToken).has_value(), "token colour exists");
        }
        check(words.size() == 6 && symbols.size() == 6, "unique words and symbols");
        // MG-468 onwards: no two words of the whole cue table share a symbol; every token exists in every theme.
        std::set<std::string> allSymbols;
        const auto all = vizCueWords();
        for (auto w : all) {
            allSymbols.emplace(vizCue(w).symbol);
            for (const char* theme : {"light", "dark", "high-contrast"}) check(vizThemeColor(theme, vizCue(w).colorToken).has_value(), "cue token exists");
        }
        check(allSymbols.size() == all.size(), "no shared symbols across the cue table");
        check(!vizThemeColor("light", "noSuchToken").has_value() && !vizThemeColor("sepia", "statusAccepted").has_value(), "missing token");
        check(containsPercentOrEstimate("40% done") && containsPercentOrEstimate("ETA 3 min") && !containsPercentOrEstimate("1 running of 3"),
              "percent guard");
    }

    // ---- US2: four statuses from a stored session ----
    ws::MemoryWorkspaceStore store;
    auto workspace = ws::WorkspaceService::create(store, "role catalog");
    check(workspace.ok(), "workspace");
    if (!workspace.ok()) return 1;
    auto& service = workspace.value();
    SessionService sessions(store);
    DurableSessionConfig cfg;
    cfg.branch = "main";
    cfg.brief = "private brief text that must never appear";
    auto first = sessions.create(cfg, planSongDag({{"verse", 1, 8}}).value(), TaskActor::user());
    check(first.ok(), "session created");
    if (!first.ok()) return 1;
    const auto sid = first.value().record.id;
    auto id = [&](const char* key) { return first.value().task(key)->record.id; };
    const auto sys = TaskActor::systemActor();
    check(sessions.transition(id("form@song"), TaskState::Queued, 0, TaskState::Ready, sys, "").ok(), "form ready");
    check(sessions.transition(id("form@song"), TaskState::Ready, 1, TaskState::Running, sys, "").ok(), "form running");
    check(sessions.transition(id("form@song"), TaskState::Running, 2, TaskState::Succeeded, sys, "").ok(), "form succeeded");
    check(sessions.transition(id("harmony@song"), TaskState::Queued, 0, TaskState::Ready, sys, "").ok(), "harmony ready");
    check(sessions.transition(id("harmony@song"), TaskState::Ready, 1, TaskState::Running, sys, "").ok(), "harmony running");
    check(sessions.transition(id("bass@s01"), TaskState::Queued, 0, TaskState::Cancelled, TaskActor::user(), "not needed").ok(), "bass cancelled");

    auto sources = roleCatalogSources(service);
    check(sources.ok() && sources.value().size() == 2, "None + one session");
    if (sources.ok() && sources.value().size() == 2) {
        check(sources.value()[0].kind == RoleCatalogSourceKind::None, "first source none");
        check(sources.value()[1].kind == RoleCatalogSourceKind::Session && sources.value()[1].session == sid, "session source");
        const std::string before = storeDigest(store);
        const RoleCatalog cat = roleCatalogFor(service, sources.value()[1]);
        check(storeDigest(store) == before, "reading writes nothing");
        check(cat.problemCode.empty(), "no problem");
        check(entry(cat, "form_specialist").status == RoleCatalogStatus::Completed, "form completed");
        check(entry(cat, "harmony_specialist").status == RoleCatalogStatus::Assigned, "harmony assigned");
        check(entry(cat, "harmony_specialist").countsText() == "1 running of 1", "harmony counts");
        check(entry(cat, "bass_specialist").status == RoleCatalogStatus::Skipped, "bass skipped");
        check(entry(cat, "melody_specialist").status == RoleCatalogStatus::Assigned, "melody (queued motif) assigned");
        check(entry(cat, "melody_specialist").countsText() == "1 queued of 1", "melody counts");
        check(entry(cat, "music_theorist").status == RoleCatalogStatus::Available, "theorist available");
        check(entry(cat, "coordinator").status == RoleCatalogStatus::ContractOnly, "coordinator contract only");
        check(cat.countWithStatus(RoleCatalogStatus::Completed) == 1 && cat.countWithStatus(RoleCatalogStatus::Skipped) == 1, "status counts");
        const std::string text = cat.text();
        for (const char* w : {"available", "assigned", "skipped", "completed", "contract only"}) check(text.find(w) != std::string::npos, "text word");
        check(text.find(sid.str()) != std::string::npos, "source named");
        check(!containsPercentOrEstimate(text), "no percent in text");
        check(text.find("private brief") == std::string::npos, "brief never shown");
        check(entry(cat, "form_specialist").line().find(std::string(vizCue("completed").symbol)) == 0, "line starts with symbol");
    }

    // Pure rules: mixed and attention states, unknown roles.
    {
        std::vector<RoleWorkItem> w = {{"form_specialist", "succeeded", "t1"}, {"form_specialist", "cancelled", "t2"},
                                       {"bass_specialist", "failed", "t3"},    {"rhythm_specialist", "interrupted", "t4"},
                                       {"orchestrator", "uncertain", "t5"},   {"expression_specialist", "skipped", "t6"},
                                       {"expression_specialist", "cancelled", "t7"}, {"ghost_role", "running", "t8"},
                                       {"ghost_role", "queued", "t9"}};
        const auto c = buildRoleCatalog(&w);
        check(entry(c, "form_specialist").status == RoleCatalogStatus::Completed, "succeeded + cancelled -> completed");
        check(entry(c, "form_specialist").countsText() == "1 succeeded, 1 cancelled of 2", "mixed counts in lifecycle order");
        check(entry(c, "bass_specialist").status == RoleCatalogStatus::Assigned, "failed -> assigned");
        check(entry(c, "rhythm_specialist").status == RoleCatalogStatus::Assigned, "interrupted -> assigned");
        check(entry(c, "orchestrator").status == RoleCatalogStatus::Assigned, "uncertain -> assigned");
        check(entry(c, "expression_specialist").status == RoleCatalogStatus::Skipped, "skipped + cancelled -> skipped");
        check(c.unknownRoles.size() == 1 && c.unknownRoles[0].first == "ghost_role" && c.unknownRoles[0].second == 2, "unknown role counted apart");
        check(c.text().find("ghost_role") != std::string::npos, "unknown role in text");
        std::vector<RoleWorkItem> contract = {{"percussion_specialist", "running", "t1"}};
        check(entry(buildRoleCatalog(&contract), "percussion_specialist").status == RoleCatalogStatus::Assigned, "assigned contract-only role is assigned");
    }

    // ---- US3: two sessions, composer record, failed source ----
    {
        auto second = sessions.create(cfg, planSongDag({{"chorus", 1, 4}}).value(), TaskActor::user());
        check(second.ok(), "second session");
        ws::SessionRecord rec;
        rec.origin = "brief";
        rec.status = "running";
        rec.tasks = {{"harmonic_analyst", "approved"}, {"music_theorist", "skipped"}, {"transition_specialist", "waiting_review"},
                     {"independent_critic", "done"},   {"revision_specialist", "mystery"}};
        check(ws::saveDraft(service, "main", ws::kSessionDraftKey, ws::sessionRecordToJson(rec).dump()).ok(), "composer record saved");
        auto items = roleWorkFromComposerSession(rec);
        check(items.size() == 5 && items[0].state == "succeeded" && items[1].state == "skipped" && items[2].state == "waiting_approval" &&
                  items[3].state == "succeeded" && items[4].state == "unknown status",
              "composer word mapping");
        auto src = roleCatalogSources(service);
        check(src.ok() && src.value().size() == 4, "None + 2 sessions + composer");
        if (src.ok() && src.value().size() == 4 && second.ok()) {
            check(src.value()[1].session == second.value().record.id && src.value()[2].session == sid, "newest session first");
            check(src.value()[3].kind == RoleCatalogSourceKind::ComposerSession, "composer source last");
            const auto older = roleCatalogFor(service, src.value()[2]);
            check(entry(older, "form_specialist").status == RoleCatalogStatus::Completed, "older session statuses");
            const auto newer = roleCatalogFor(service, src.value()[1]);
            check(entry(newer, "form_specialist").status == RoleCatalogStatus::Assigned, "newer session: form queued");
            const auto comp = roleCatalogFor(service, src.value()[3]);
            check(entry(comp, "harmonic_analyst").status == RoleCatalogStatus::Completed, "composer approved -> completed");
            check(entry(comp, "music_theorist").status == RoleCatalogStatus::Skipped, "composer skipped");
            check(entry(comp, "transition_specialist").status == RoleCatalogStatus::Assigned, "composer waiting -> assigned");
            check(entry(comp, "revision_specialist").status == RoleCatalogStatus::Assigned, "unknown word -> assigned");
            check(entry(comp, "revision_specialist").countsText().find("unknown status") != std::string::npos, "unknown word named");
        }
        RoleCatalogSource missing;
        missing.kind = RoleCatalogSourceKind::Session;
        missing.session = ws::processIdGenerator().next<ws::IdKind::Session>().value();
        const auto failed = roleCatalogFor(service, missing);
        check(!failed.problemCode.empty(), "missing session -> problem");
        check(failed.entries.size() == 20 && failed.countWithStatus(RoleCatalogStatus::Unknown) == 20, "every status unknown");
        check(failed.text().find(failed.problemCode) != std::string::npos, "problem named");
    }

    if (failures == 0) std::printf("agentviz_role_catalog_check: OK (20 roles, 19 runnable, 6 cues)\n");
    return failures == 0 ? 0 : 1;
}
