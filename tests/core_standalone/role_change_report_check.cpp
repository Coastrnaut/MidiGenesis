// MG-3018: each role lists its changed bars, author and accept state (role change report, mg.role_change_report/1).
// One oracle judges a report of five planted role changes on a 3/4-then-4/4 song: the product report must match it, and
// three planted reports (a moved note's bar taken from its new position only, the author dropped, every change shown as
// accepted) must each fail it. Contract: specs/3018-mg-3018-cap-provenance-audit-role-change-report-eng/contracts/
// role-change-report.md. Offline and read only; no provider.
#include "mg_test_main.h"

#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/role_change_report.h"

using namespace mg;
using namespace mg::orch;

namespace {
int g_fail = 0;
void check(bool ok, const std::string& what) {
    if (ok) return;
    std::printf("FAIL %s\n", what.c_str());
    ++g_fail;
}

// Bars (1-based): 3/4 for bars 1-2 (1440 ticks), 4/4 from bar 3 (1920): bar starts 0, 1440, 2880, 4800, 6720, 8640.
Composition baseSong() {
    Composition c;
    c.timeMap.setMeter(0, 3, 4);
    c.timeMap.setMeter(2, 4, 4);
    Track bass;
    bass.id = 100;
    bass.name = "bass";
    bass.notes.push_back(Note{1, 0, 3000, 40, 90});   // bar 1, spans into bar 3
    bass.notes.push_back(Note{2, 1500, 400, 43, 90});  // bar 2
    Track lead;
    lead.id = 101;
    lead.name = "lead";
    lead.notes.push_back(Note{3, 6800, 400, 72, 90});  // bar 5
    lead.notes.push_back(Note{4, 2900, 400, 74, 90});  // bar 3
    c.tracks = {bass, lead};
    return c;
}

const char* kChanges = R"([
 {"role":"bass_specialist","author":"claude-opus","accept_state":"accepted",
  "patch":{"add":[{"track":"bass","pitch":45,"start":2880,"duration":480,"velocity":90}],"modify":[],"remove":[]}},
 {"role":"harmony_specialist","author":"offline","accept_state":"declined",
  "patch":{"add":[],"modify":[{"id":3,"velocity":70}],"remove":[2]}},
 {"role":"bass_specialist","author":"mock","accept_state":"pending",
  "patch":{"add":[],"modify":[{"id":1,"start":4800}],"remove":[]}},
 {"role":"melody_specialist","author":"person","accept_state":"partial",
  "patch":{"add":[{"track":"strings","pitch":67,"start":7000,"duration":480,"velocity":80}],"modify":[],"remove":[]}},
 {"role":"lead_composer","patch":{"add":[],"modify":[],"remove":[]}}
])";

struct ExpectChange {
    std::vector<int> bars;
    std::vector<std::string> tracks;
    const char* author;
    const char* state;
};
struct ExpectRole {
    const char* role;
    std::vector<int> bars;
    std::vector<ExpectChange> changes;
};
const std::vector<ExpectRole> kExpect = {
    {"bass_specialist", {1, 3, 4}, {{{3}, {"bass"}, "claude-opus", "accepted"}, {{1, 4}, {"bass"}, "mock", "pending"}}},
    {"harmony_specialist", {2, 5}, {{{2, 5}, {"bass", "lead"}, "offline", "declined"}}},
    {"melody_specialist", {5}, {{{5}, {"strings"}, "person", "partial"}}},
    {"lead_composer", {}, {{{}, {}, "not_recorded", "not_recorded"}}},
};

std::vector<int> ints(const Json& a) {
    std::vector<int> v;
    for (const Json& x : a.asArray()) v.push_back(static_cast<int>(x.asInt()));
    return v;
}
std::vector<std::string> texts(const Json& a) {
    std::vector<std::string> v;
    for (const Json& x : a.asArray()) v.push_back(x.asString());
    return v;
}

using ReportFn = std::function<Result<Json>(const Composition&, const std::vector<RoleChange>&)>;

std::string judge(const ReportFn& report) {
    const Composition base = baseSong();
    const std::string before = toJson(base).dump();
    auto changes = roleChangesFromJson(Json::parse(kChanges).value());
    if (!changes) return "changes refused: " + changes.error().code;
    auto rep = report(base, changes.value());
    if (!rep) return "report refused: " + rep.error().code;
    if (toJson(base).dump() != before) return "base song changed";
    const Json& j = rep.value();
    if (j["schema"].asString() != kRoleChangeReportSchema) return "schema";
    const auto& roles = j["roles"].asArray();
    if (roles.size() != kExpect.size()) return "role count";
    for (std::size_t i = 0; i < roles.size(); ++i) {
        const auto& e = kExpect[i];
        const Json& r = roles[i];
        const std::string n = e.role;
        if (r["role"].asString() != e.role) return "role order at " + std::to_string(i);
        if (ints(r["changed_bars"]) != e.bars) return n + ": role bars";
        const auto& cs = r["changes"].asArray();
        if (cs.size() != e.changes.size()) return n + ": change count";
        for (std::size_t k = 0; k < cs.size(); ++k) {
            const auto& ec = e.changes[k];
            const Json& c = cs[k];
            const std::string m = n + " change " + std::to_string(k + 1);
            if (ints(c["changed_bars"]) != ec.bars) return m + ": bars";
            if (texts(c["changed_tracks"]) != ec.tracks) return m + ": tracks";
            if (c["author"].asString() != ec.author) return m + ": author '" + c["author"].asString() + "'";
            if (c["accept_state"].asString() != ec.state) return m + ": accept state '" + c["accept_state"].asString() + "'";
        }
    }
    return "";
}

// Planted: a moved note counts at its new position only.
Result<Json> plantedNewPositionOnly(const Composition& base, const std::vector<RoleChange>& changes) {
    auto rep = roleChangeReport(base, changes);
    if (!rep) return rep;
    Json j = rep.value();
    std::map<std::string, int> counter;
    for (const auto& c : changes) {
        const int k = counter[c.role]++;
        std::set<int> bars;
        for (const auto& a : c.patch.add) bars.insert(base.timeMap.tickToBar(a.start).bar + 1);
        for (StableId id : c.patch.remove)
            for (const auto& t : base.tracks)
                for (const auto& n : t.notes)
                    if (n.id == id) bars.insert(base.timeMap.tickToBar(n.start).bar + 1);
        for (const auto& m : c.patch.modify)
            for (const auto& t : base.tracks)
                for (const auto& n : t.notes)
                    if (n.id == m.id) bars.insert(base.timeMap.tickToBar(m.start ? *m.start : n.start).bar + 1);
        for (Json& r : j["roles"].mutArray()) {
            if (r["role"].asString() != c.role) continue;
            Json a = Json::array();
            for (int b : bars) a.push(Json(b));
            r["changes"].mutArray()[static_cast<std::size_t>(k)]["changed_bars"] = a;
        }
    }
    return j;
}
Result<Json> plantedAuthorDropped(const Composition& base, const std::vector<RoleChange>& changes) {
    auto rep = roleChangeReport(base, changes);
    if (!rep) return rep;
    Json j = rep.value();
    for (Json& r : j["roles"].mutArray())
        for (Json& c : r["changes"].mutArray()) c.mutObject().erase("author");
    return j;
}
Result<Json> plantedAllAccepted(const Composition& base, const std::vector<RoleChange>& changes) {
    auto rep = roleChangeReport(base, changes);
    if (!rep) return rep;
    Json j = rep.value();
    for (Json& r : j["roles"].mutArray())
        for (Json& c : r["changes"].mutArray()) c["accept_state"] = Json("accepted");
    return j;
}
}  // namespace

MG_TEST_MAIN(role_change_report_check) {
    // US1, US2: the product report matches the oracle.
    const std::string real = judge(roleChangeReport);
    check(real.empty(), "product report matches the oracle: " + real);

    // FR-006: text lines.
    {
        const Composition base = baseSong();
        auto changes = roleChangesFromJson(Json::parse(kChanges).value());
        auto rep = roleChangeReport(base, changes.value());
        const std::vector<std::string> want = {
            "bass_specialist change 1: bars 3, tracks bass, author claude-opus, accepted",
            "harmony_specialist change 1: bars 2, 5, tracks bass, lead, author offline, declined",
            "bass_specialist change 2: bars 1, 4, tracks bass, author mock, pending",
            "melody_specialist change 1: bars 5, tracks strings, author person, partial",
            "lead_composer change 1: bars none, tracks none, author not_recorded, not_recorded"};
        check(rep.ok() && texts(rep.value()["lines"]) == want, "text lines");
        check(changedBars(base, changes.value()[2].patch) == std::vector<int>{1, 4}, "changedBars: old and new bar of a move");
    }

    // US2-2: an empty author is not recorded.
    {
        auto changes = roleChangesFromJson(Json::parse(R"([{"role":"r","author":"","patch":{"add":[],"modify":[],"remove":[]}}])").value());
        auto rep = changes.ok() ? roleChangeReport(baseSong(), changes.value()) : Result<Json>::fail("x", "x");
        check(rep.ok() && rep.value()["roles"].asArray()[0]["changes"].asArray()[0]["author"].asString() == kNotRecorded,
              "empty author shown not_recorded");
    }

    // US2-3, FR-004, FR-005: refusals.
    const std::vector<std::pair<const char*, const char*>> bad = {
        {R"({})", "orch.change_report.malformed"},
        {R"([{"patch":{"add":[],"modify":[],"remove":[]}}])", "orch.change_report.role"},
        {R"([{"role":"r","accept_state":"maybe","patch":{"add":[],"modify":[],"remove":[]}}])", "orch.change_report.accept_state"},
        {R"([{"role":"r","patch":{"add":[{"track":"bass"}]}}])", "orch.change_report.patch"},
    };
    for (const auto& [text, code] : bad) {
        auto c = roleChangesFromJson(Json::parse(text).value());
        check(!c.ok() && c.error().code == code, std::string("refused with ") + code);
    }
    {
        auto c = roleChangesFromJson(Json::parse(R"([{"role":"bass_specialist","patch":{"add":[],"modify":[],"remove":[99]}}])").value());
        auto rep = c.ok() ? roleChangeReport(baseSong(), c.value()) : Result<Json>::fail("parse", "parse");
        check(!rep.ok() && rep.error().code == "orch.change_report.unknown_note" &&
                  rep.error().message.find("bass_specialist") != std::string::npos &&
                  rep.error().message.find("99") != std::string::npos,
              "unknown note refused, naming role and id");
    }

    // US3: every planted report fails the same oracle.
    const struct {
        const char* name;
        ReportFn fn;
    } planted[] = {
        {"new_position_only", plantedNewPositionOnly},
        {"author_dropped", plantedAuthorDropped},
        {"all_accepted", plantedAllAccepted},
    };
    for (const auto& p : planted) {
        const std::string why = judge(p.fn);
        check(!why.empty(), std::string("planted ") + p.name + " is rejected");
        if (!why.empty()) std::printf("caught planted: %s (%s)\n", p.name, why.c_str());
    }

    if (g_fail) return 1;
    std::printf("role_change_report_check: OK\n");
    return 0;
}
