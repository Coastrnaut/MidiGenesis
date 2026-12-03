// Qt-free MG-477 agent filters check (mg_core only; every preset including core-only): two sessions over the shared
// 20-bar mode fixture (32 durable tasks), some reassigned by the person to explicit tracks and to provider profiles (one
// configured, one not configured on this computer), some moved through the lifecycle. Records come from durable
// records only; visible records and every facet count equal a brute-force oracle written independently here over a
// fixed matrix and 300 generated filters; summaries; provider labels never substitute a profile; filtering writes no
// event; a damaged session is a note and is not counted; 512 records with five facets are filtered within 50 ms.
#include "mg_test_main.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/orchestration/agent_filters.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/task_assignment.h"
#include "session_mode_fixture.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::orch;

namespace {

std::size_t events(ws::WorkspaceStore& s) { return s.read().value()->events(100000).value().size(); }

constexpr const char* kUnconfigured = "pp_00000000deadbeef";

// The oracle's own reading of a record's values (independent of AgentRecord::values).
std::vector<std::string> oracleValues(const AgentRecord& r, AgentFacet f) {
    switch (f) {
        case AgentFacet::Role: return {r.role};
        case AgentFacet::Section: return {r.region.song ? std::string() : r.region.label};
        case AgentFacet::Track: return r.tracks.empty() ? std::vector<std::string>{std::string()} : r.tracks;
        case AgentFacet::Status: return {std::string(taskStateName(r.state))};
        case AgentFacet::Provider: return {r.providerProfile};
    }
    return {};
}

bool oracleMatch(const AgentRecord& r, const std::map<AgentFacet, std::set<std::string>>& f) {
    for (const auto& [facet, sel] : f) {
        if (sel.empty()) continue;
        bool any = false;
        for (const auto& v : oracleValues(r, facet)) any = any || sel.count(v) > 0;
        if (!any) return false;
    }
    return true;
}

std::map<AgentFacet, std::set<std::string>> asMap(const AgentFilter& f) {
    std::map<AgentFacet, std::set<std::string>> m;
    for (auto facet : allAgentFacets()) m[facet] = f.of(facet);
    return m;
}

// Compares one filter's result with the oracle; returns the number of differences.
int compareWithOracle(const std::vector<AgentRecord>& recs, const AgentFilter& filter, const ai::ProviderProfileRegistry& reg, std::size_t& valuesChecked) {
    int diffs = 0;
    const auto res = applyAgentFilter(recs, filter, &reg);
    const auto m = asMap(filter);
    std::vector<std::string> want, got;
    for (const auto& r : recs)
        if (oracleMatch(r, m)) want.push_back(r.task.str());
    for (const auto& r : res.visible) got.push_back(r.task.str());
    if (want != got) ++diffs;
    if (res.total != recs.size()) ++diffs;
    for (auto facet : allAgentFacets()) {
        const auto& fc = res.facets[static_cast<std::size_t>(facet)];
        if (fc.facet != facet) ++diffs;
        std::set<std::string> present;
        for (const auto& r : recs)
            for (const auto& v : oracleValues(r, facet)) present.insert(v);
        for (const auto& v : filter.of(facet)) present.insert(v);
        std::set<std::string> listed;
        for (const auto& fv : fc.values) {
            listed.insert(fv.value);
            auto alt = m;
            alt[facet] = {fv.value};
            std::size_t n = 0;
            for (const auto& r : recs) n += oracleMatch(r, alt) ? 1 : 0;
            if (n != fv.count) {
                ++diffs;
                std::fprintf(stderr, "count mismatch %s=%s: %zu vs oracle %zu\n", std::string(agentFacetName(facet)).c_str(), fv.value.c_str(), fv.count, n);
            }
            if (fv.selected != (filter.of(facet).count(fv.value) > 0)) ++diffs;
            if (fv.label.empty()) ++diffs;
            ++valuesChecked;
        }
        if (listed != present || listed.size() != fc.values.size()) ++diffs;
    }
    return diffs;
}

}  // namespace

MG_TEST_MAIN(agent_filters_check) {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    auto song = ws::WorkspaceService::create(store, "filters", ids).take();
    auto person = ws::DocumentBridge::attach(song).take();
    CHECK(person.edit(mgtest::modeSong(), "seed").ok());
    CHECK(song.createBranch("collab-draft", ws::BranchKind::Draft, "main", ws::Actor::user()).ok());
    SessionService sessions(store, ids, mgtest::StepClock{});

    // Empty workspace.
    {
        auto none = loadAgentRecords(sessions);
        CHECK(none.ok() && none.value().records.empty() && none.value().notes.empty());
        const auto r = applyAgentFilter(none.value().records, AgentFilter{});
        CHECK(r.summary() == "Showing 0 of 0 tasks; no role tasks yet");
    }

    const auto sid = mgtest::createModeSession(sessions, ws::SessionMode::Guided, "main").take();
    const auto cid = mgtest::createModeSession(sessions, ws::SessionMode::Collaborative, "collab-draft").take();

    // The person narrows scopes and chooses providers (MG-360 reassignment).
    ai::ProviderProfileRegistry reg;
    auto local = ai::makeProviderProfile(ai::ProviderKind::LocalCompatible, "http://127.0.0.1:1234/v1", "local-test-model", {}, "Local test server");
    CHECK(local.ok());
    CHECK(reg.add(local.value()).ok());
    const std::string localId = local.value().id;
    AssignmentService assign(store, ids, mgtest::StepClock{});
    auto reassign = [&](const ws::SessionId& s, const std::string& key, std::vector<std::string> tracks, std::string profile) -> Status {
        const auto v = sessions.load(s).take();
        const auto* t = v.task(key);
        TaskAssignment a = t->assignment;
        a.scope.tracks = std::move(tracks);
        a.providerProfile = std::move(profile);
        auto r = assign.reassign(t->record.id, t->assignmentVersion, a, TaskActor::user(), "fixture");
        if (!r.ok()) return r.error();
        return okStatus();
    };
    CHECK(reassign(sid, "bass@s01", {"Bass"}, localId).ok());
    CHECK(reassign(sid, "bass@s02", {"Bass"}, kUnconfigured).ok());
    CHECK(reassign(cid, "rhythm@s03", {"Drums", "Bass"}, localId).ok());
    for (const char* k : {"form@song", "harmony@song"}) {
        CHECK(mgtest::moveTask(sessions, sid, k, TaskState::Ready, TaskActor::systemActor()).ok());
        CHECK(mgtest::moveTask(sessions, sid, k, TaskState::Running, TaskActor::systemActor()).ok());
    }
    CHECK(mgtest::moveTask(sessions, sid, "form@song", TaskState::Succeeded, TaskActor::systemActor()).ok());
    CHECK(mgtest::moveTask(sessions, sid, "harmony@song", TaskState::Failed, TaskActor::systemActor()).ok());
    CHECK(mgtest::moveTask(sessions, cid, "form@song", TaskState::Cancelled, TaskActor::user()).ok());

    const std::size_t before = events(store);
    auto loaded = loadAgentRecords(sessions);
    CHECK(loaded.ok());
    const auto& recs = loaded.value().records;
    CHECK(recs.size() == 32 && loaded.value().notes.empty());
    // Sessions by creation time, tasks in queue order.
    for (std::size_t i = 0; i < 16; ++i) CHECK(recs[i].session == sid && recs[i + 16].session == cid);
    for (std::size_t i = 1; i < 16; ++i) CHECK(recs[i - 1].queue <= recs[i].queue);
    // Field values from durable records.
    const AgentRecord* b1 = nullptr;
    for (const auto& r : recs)
        if (r.session == sid && r.key == "bass@s01") b1 = &r;
    CHECK(b1 && b1->role == "bass_specialist" && b1->roleTitle != b1->role && b1->tracks == std::vector<std::string>{"Bass"});
    CHECK(b1->providerProfile == localId && !b1->region.song && b1->region.label == "intro" && b1->region.fromBar == 1 && b1->region.toBar == 4);
    CHECK(b1->text().find("intro bars 1-4") != std::string::npos && b1->text().find("queued") != std::string::npos);
    for (const auto& r : recs)
        if (r.session == cid && r.key == "rhythm@s03") CHECK((r.tracks == std::vector<std::string>{"Bass", "Drums"}));
    for (const auto& r : recs)
        if (r.session == sid && r.key == "harmony@song") CHECK(r.state == TaskState::Failed && r.regionText() == "whole song");

    // Fixed matrix and generated filters against the oracle.
    std::size_t valuesChecked = 0;
    int diffs = 0;
    int filters = 0;
    std::vector<AgentFilter> matrix(10);
    matrix[1].of(AgentFacet::Role) = {"bass_specialist"};
    matrix[2].of(AgentFacet::Role) = {"bass_specialist", "rhythm_specialist"};
    matrix[3].of(AgentFacet::Role) = {"bass_specialist"};
    matrix[3].of(AgentFacet::Section) = {"verse"};
    matrix[4].of(AgentFacet::Status) = {"failed", "cancelled"};
    matrix[5].of(AgentFacet::Provider) = {kUnconfigured};
    matrix[6].of(AgentFacet::Track) = {"Bass"};
    matrix[7].of(AgentFacet::Track) = {""};
    matrix[8].of(AgentFacet::Section) = {""};
    matrix[8].of(AgentFacet::Status) = {"queued"};
    matrix[9].of(AgentFacet::Role) = {"reviewer"};
    matrix[9].of(AgentFacet::Track) = {"Bass"};  // no match
    for (const auto& f : matrix) {
        diffs += compareWithOracle(recs, f, reg, valuesChecked);
        ++filters;
    }
    // Specific expectations.
    {
        auto r = applyAgentFilter(recs, matrix[0], &reg);
        CHECK(r.visible.size() == 32 && r.summary() == "Showing 32 of 32 tasks");
        r = applyAgentFilter(recs, matrix[2], &reg);
        CHECK(r.visible.size() == 12);  // 3 sections x 2 roles x 2 sessions
        r = applyAgentFilter(recs, matrix[3], &reg);
        CHECK(r.visible.size() == 2);
        r = applyAgentFilter(recs, matrix[5], &reg);
        CHECK(r.visible.size() == 1 && r.visible[0].key == "bass@s02");
        r = applyAgentFilter(recs, matrix[6], &reg);
        CHECK(r.visible.size() == 3);
        r = applyAgentFilter(recs, matrix[9], &reg);
        CHECK(r.visible.empty() && r.summary() == "Showing 0 of 32 tasks; clear the filters to see all tasks");
        // The selected value with no records stays listed with count 0.
        AgentFilter gone;
        gone.of(AgentFacet::Provider) = {"pp_1111111111111111"};
        r = applyAgentFilter(recs, gone, &reg);
        bool listed = false;
        for (const auto& fv : r.facets[static_cast<std::size_t>(AgentFacet::Provider)].values)
            if (fv.value == "pp_1111111111111111") listed = fv.count == 0 && fv.selected;
        CHECK(listed && r.visible.empty());
        // Facet value order: whole song first, then sections by bar; offline first; "All tracks" first.
        const auto& sec = r.facets[static_cast<std::size_t>(AgentFacet::Section)].values;
        CHECK(sec.size() == 4 && sec[0].value.empty() && sec[0].label == "Whole song" && sec[1].value == "intro" && sec[3].value == "chorus");
        const auto& prov = r.facets[static_cast<std::size_t>(AgentFacet::Provider)].values;
        CHECK(prov.front().value == "offline");
        const auto& trk = r.facets[static_cast<std::size_t>(AgentFacet::Track)].values;
        CHECK(trk.front().value.empty() && trk.front().label == "All tracks");
        const auto& st = r.facets[static_cast<std::size_t>(AgentFacet::Status)].values;
        CHECK(st.front().value == "queued");
    }
    // Generated filters: up to two values per facet from the value universe (plus an absent value).
    std::map<AgentFacet, std::vector<std::string>> universe;
    for (auto facet : allAgentFacets()) {
        std::set<std::string> s;
        for (const auto& r : recs)
            for (const auto& v : oracleValues(r, facet)) s.insert(v);
        universe[facet].assign(s.begin(), s.end());
        universe[facet].push_back("absent-value");
    }
    std::uint32_t rng = 12345;
    auto next = [&] { rng = rng * 1664525u + 1013904223u; return rng >> 8; };
    for (int i = 0; i < 300; ++i) {
        AgentFilter f;
        for (auto facet : allAgentFacets()) {
            const auto& u = universe[facet];
            const std::uint32_t n = next() % 4;  // 0..3: 0 = no selection, 3 counts as 1
            for (std::uint32_t k = 0; k < (n == 3 ? 1u : n); ++k) f.of(facet).insert(u[next() % u.size()]);
        }
        diffs += compareWithOracle(recs, f, reg, valuesChecked);
        ++filters;
    }
    std::printf("oracle: %d filters, %zu facet values checked, %d differences\n", filters, valuesChecked, diffs);
    CHECK(diffs == 0);

    // Toggle and clear.
    AgentFilter t;
    t.toggle(AgentFacet::Role, "reviewer");
    CHECK(!t.empty() && t.of(AgentFacet::Role).count("reviewer"));
    t.toggle(AgentFacet::Role, "reviewer");
    CHECK(t.empty());
    t.toggle(AgentFacet::Status, "queued");
    t.clear();
    CHECK(t.empty());

    // Provider labels: never another profile.
    CHECK(providerLabel("offline", &reg) == "Offline (native algorithms)");
    CHECK(providerLabel(localId, &reg) == "Local test server (local-test-model)");
    CHECK(providerLabel(kUnconfigured, &reg) == std::string("profile ") + kUnconfigured + " (not configured on this computer)");
    CHECK(providerLabel(localId, nullptr).find("not configured") != std::string::npos);
    CHECK(agentFacetValueLabel(AgentFacet::Status, "waiting_approval") == "waiting for approval");
    CHECK(agentFacetValueLabel(AgentFacet::Role, "bass_specialist") == findRoleProfile("bass_specialist")->title);
    CHECK(agentFacetName(AgentFacet::Provider) == "provider" && agentFacetTitle(AgentFacet::Track) == "Track");

    // Nothing written by loading and filtering.
    CHECK(events(store) == before);
    // A read-only store (second instance) gives the same records and counts and writes nothing (T012).
    {
        store.setReadOnly(true);
        auto ro = loadAgentRecords(sessions);
        CHECK(ro.ok() && ro.value().records.size() == recs.size());
        const auto a = applyAgentFilter(recs, matrix[3], &reg);
        const auto b = applyAgentFilter(ro.value().records, matrix[3], &reg);
        CHECK(a.visible.size() == b.visible.size() && a.summary() == b.summary());
        for (auto facet : allAgentFacets()) {
            const auto& fa = a.facets[static_cast<std::size_t>(facet)].values;
            const auto& fb = b.facets[static_cast<std::size_t>(facet)].values;
            CHECK(fa.size() == fb.size());
            for (std::size_t i = 0; i < fa.size(); ++i) CHECK(fa[i].value == fb[i].value && fa[i].count == fb[i].count);
        }
        store.setReadOnly(false);
        CHECK(events(store) == before);
    }

    // A damaged session is a note and is not counted.
    {
        auto rd = store.read().take();
        auto rows = rd->tasks(cid).take();
        rd.reset();
        auto tx = store.write().take();
        auto row = rows.front();
        row.scope = "{}";
        CHECK(tx->updateTask(row).ok());
        CHECK(tx->commit().ok());
        auto again = loadAgentRecords(sessions).take();
        CHECK(again.records.size() == 16 && again.notes.size() == 1 && again.notes[0].find(cid.str()) != std::string::npos);
    }

    // 512 records with five facets.
    {
        std::vector<AgentRecord> big;
        while (big.size() < 512)
            for (const auto& r : recs)
                if (big.size() < 512) big.push_back(r);
        AgentFilter f;
        f.of(AgentFacet::Role) = {"bass_specialist", "rhythm_specialist", "reviewer"};
        f.of(AgentFacet::Section) = {"intro", "verse", ""};
        f.of(AgentFacet::Track) = {"Bass", ""};
        f.of(AgentFacet::Status) = {"queued", "failed"};
        f.of(AgentFacet::Provider) = {"offline", localId};
        const auto t0 = std::chrono::steady_clock::now();
        const auto r = applyAgentFilter(big, f, &reg);
        const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::printf("timing: 512 records, 5 facets, %zu visible, %.3f ms\n", r.visible.size(), ms);
        CHECK(r.total == 512);
#ifdef NDEBUG  // timing bounds hold for optimized builds; the Debug core build checks structure only
        CHECK(ms < 50.0);
#endif
    }

    std::printf("agent_filters_check: OK\n");
    return 0;
}
