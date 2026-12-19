// MG-1599 (CAP-0219): role screen facts before a run. Argument: ac1 | ac2 | ac3 | ac4 (empty = all).
//  ac1 one effective pitch range table, overridden roles included (source "override"), bad override refused;
//  ac2 every role's tool set listed from the run settings before any request; tools off lists no tools;
//  ac3 every runnable role shows a stored example, every contract-only role shows "none";
//  ac4 the task graph difference after a section change lists the new section's tasks; same sections: "No difference".
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/orchestration/role.h"
#include "midigenesis/orchestration/role_catalog_view.h"
#include "midigenesis/orchestration/role_screen.h"

using namespace mg;
using namespace mg::orch;

namespace {
int fails = 0;
void expect(bool ok, const std::string& what) {
    if (!ok) {
        ++fails;
        std::fprintf(stderr, "FAIL: %s\n", what.c_str());
    }
}

void ac1() {
    Composition song;
    Track lead;
    lead.role = TrackRole::Lead;
    lead.program = 80;
    Track bass;
    bass.role = TrackRole::Bass;
    bass.program = 33;
    song.tracks = {lead, bass};
    std::map<TrackRole, std::pair<int, int>> ov{{TrackRole::Pad, {48, 72}}, {TrackRole::Bass, {28, 55}}};
    auto rows = effectiveRoleRanges(song, ov);
    expect(rows.ok(), "ranges ok");
    if (!rows.ok()) return;
    expect(rows.value().size() == 3, "three roles (lead, bass, pad)");
    int overrides = 0;
    for (const auto& r : rows.value()) {
        if (r.role == TrackRole::Pad) expect(r.low == 48 && r.high == 72 && r.source == "override", "pad override row");
        if (r.role == TrackRole::Bass) expect(r.low == 28 && r.high == 55 && r.source == "override", "bass override wins");
        if (r.role == TrackRole::Lead) expect(r.source == "usual" && r.low < r.high, "lead usual range");
        overrides += r.source == "override" ? 1 : 0;
    }
    expect(overrides == 2, "two override rows");
    const std::string text = roleRangeTableText(rows.value());
    expect(text.find("pad: 48..72 (override)") != std::string::npos, "table text names the override: " + text);
    auto bad = effectiveRoleRanges(song, {{TrackRole::Pad, {80, 60}}});
    expect(!bad.ok() && bad.error().code == "orch.roles.range", "low above high refused");
    auto empty = effectiveRoleRanges(Composition{}, {});
    expect(empty.ok() && roleRangeTableText(empty.value()) == "No roles in this song", "empty song line");
}

void ac2() {
    std::vector<std::string> ids;
    for (const auto& p : builtinRoleProfiles()) ids.push_back(p.id);
    auto on = roleToolListing(ids, true);
    expect(on.ok() && on.value().size() == 20, "20 roles listed");
    int withTools = 0;
    if (on.ok())
        for (const auto& r : on.value()) withTools += r.tools.empty() ? 0 : 1;
    expect(withTools > 0, "some roles have tools");
    const std::string text = on.ok() ? roleToolListingText(on.value()) : std::string();
    expect(text.find("lead_composer: ") != std::string::npos, "text lists the lead composer");
    auto off = roleToolListing(ids, false);
    int named = 0;
    if (off.ok())
        for (const auto& r : off.value()) named += static_cast<int>(r.tools.size());
    expect(off.ok() && named == 0, "tools off names no tool");
    expect(off.ok() && roleToolListingText(off.value()).find("tools off") != std::string::npos, "tools off text");
    auto unknown = roleToolListing({"nobody"}, true);
    expect(!unknown.ok() && unknown.error().code == "orch.roles.unknown", "unknown role refused");
}

void ac3() {
    int runnable = 0, contractOnly = 0;
    for (const auto& p : builtinRoleProfiles()) {
        auto ex = roleExampleOutput(p.id);
        expect(ex.ok(), "example for " + p.id);
        if (!ex.ok()) continue;
        if (roleCapability(p).runnable) {
            ++runnable;
            expect(!ex.value().empty() && ex.value() != "none", "runnable role shows an example: " + p.id);
        } else {
            ++contractOnly;
            expect(ex.value() == "none", "contract-only role shows none: " + p.id);
        }
    }
    expect(runnable > 0, "some runnable roles");
    std::fprintf(stdout, "runnable %d, contract-only %d\n", runnable, contractOnly);
    expect(!roleExampleOutput("nobody").ok(), "unknown role refused");
}

void ac4() {
    auto two = planSongDag({{"A", 1, 8}, {"B", 9, 16}});
    auto three = planSongDag({{"A", 1, 8}, {"B", 9, 16}, {"C", 17, 24}});
    expect(two.ok() && three.ok(), "plans");
    if (!two.ok() || !three.ok()) return;
    const TaskGraphDiff d = diffTaskGraphs(two.value(), three.value());
    expect(d.added.size() == 4, "four tasks added for the new section (" + std::to_string(d.added.size()) + ")");
    expect(d.removed.empty(), "nothing removed");
    const std::string text = taskGraphDiffText(d);
    expect(text.find("added: ") != std::string::npos, "difference text: " + text);
    std::fprintf(stdout, "%s", text.c_str());
    expect(taskGraphDiffText(diffTaskGraphs(two.value(), two.value())) == "No difference", "same sections: No difference");
    const TaskGraphDiff back = diffTaskGraphs(three.value(), two.value());
    expect(back.removed.size() == 4 && back.added.empty(), "reverse difference removes the four tasks");
}
}  // namespace

MG_TEST_MAIN_ARGS(role_screen_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    if (which.empty() || which == "ac1") ac1();
    if (which.empty() || which == "ac2") ac2();
    if (which.empty() || which == "ac3") ac3();
    if (which.empty() || which == "ac4") ac4();
    if (fails) return 1;
    std::printf("role_screen_check %s: OK\n", which.c_str());
    return 0;
}
