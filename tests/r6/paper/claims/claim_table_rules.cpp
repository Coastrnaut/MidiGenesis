// MG-973 (Round 7 HB): governance.r6_claim_table_rules, converted from tests/r6/paper/claims/test_claim_table_rules.py
// (MG-820): statuses follow the frozen rules R2-R4; the rules hash must be frozen. `mg_evidence claims holm|table` run
// as subprocesses on planted roots (tests/r6/hb/hb_claims_root.h); every condition and expected value copied verbatim
// (T3). Assertion ids: specs/973-mg-973-convert-paper-claims-lineage/evidence/map-test_claim_table_rules.md.
#include "files.h"
#include "hb_claims_root.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <system_error>

namespace {

namespace fs = std::filesystem;
namespace C = hb::claims;

bool pathExists(const fs::path& p) {
    std::error_code ec;
    return fs::exists(p, ec);
}
bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }

std::vector<std::string> field(const mgh::JsonValue& t, const std::string& list, const std::string& key) {
    std::vector<std::string> out;
    if (const auto* l = t.find(list))
        for (const auto& x : l->items) out.push_back(hb::text(x.find(key)));
    return out;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_claim_table_rules, int argc, char** argv) {
    mgh::Report rep("r6_claim_table_rules");
    const hb::Bins bins = hb::parseBins(argc, argv);
    mgtest::ScopedTempDir dir("mg973-rules-");
    const fs::path tmp = dir.path();
    const fs::path root = tmp / "root";
    std::string err = !bins.error.empty() ? bins.error : !dir.ok() ? std::string("no scratch folder") : std::string();
    if (err.empty()) err = C::rulesScenario(C::fresh(tmp, "root"), bins.source);
    const auto both = err.empty() ? C::writeBoth(bins, root, tmp / "out") : C::Both{err, {}, {}};
    // CTR-000: the expect collector (setup failures fail the test too; OK only when nothing failed)
    if (!rep.check(both.error.empty(), "CTR-000", "usage, scratch folder or planted scenario: " + both.error))
        return rep.finish();
    const auto& t = both.t;
    std::vector<std::pair<std::string, std::string>> after;
    if (const auto* rs = t.find("reasons"))
        for (const auto& r : rs->items) after.emplace_back(hb::text(r.find("id")), hb::text(r.find("after")));
    const std::vector<std::pair<std::string, std::string>> want = {
        {"C01-R1", "newly backed"}, {"C01-R2", "measured: contrary"}, {"C01-R3", "measured: null"},
        {"C01-R4", "measured: not backed after Holm"}, {"C02-R1", "untested"}, {"C02-R2", "untested"}};
    auto sortedAfter = after, sortedWant = want;
    std::sort(sortedAfter.begin(), sortedAfter.end());
    std::sort(sortedWant.begin(), sortedWant.end());
    sortedAfter.erase(std::unique(sortedAfter.begin(), sortedAfter.end(),
                                  [](const auto& a, const auto& b) { return a.first == b.first; }),
                      sortedAfter.end());
    std::string shown;
    for (const auto& [id, a] : after) shown += id + ": " + a + "; ";
    rep.check(sortedAfter == sortedWant, "CTR-001", "statuses " + shown);
    std::vector<std::string> wantIds;
    for (const auto& w : want) wantIds.push_back(w.first);
    rep.check(field(t, "reasons", "id") == wantIds, "CTR-002", "every reason once, inventory order");
    rep.check(field(t, "reasons", "before") == C::inventoryTypes(), "CTR-003", "before = column (e)");
    const mgh::JsonValue* c2 = nullptr;
    if (const auto* rs = t.find("reasons"))
        for (const auto& r : rs->items)
            if (hb::text(r.find("id")) == "C02-R1") c2 = &r;
    rep.check(c2 && field(*c2, "p1_named", "id") == std::vector<std::string>{"E08", "E09"}, "CTR-004",
              "untested reason names its unrun members " + hb::text(c2 ? c2->find("p1_named") : nullptr));
    rep.check(C::same(t.find("unknown_reasons"), R"([{"entries": ["E10"], "id": "C09-R9"}])"), "CTR-005",
              "unknown reasons " + (t.find("unknown_reasons") ? mgh::canonical(*t.find("unknown_reasons")) : ""));
    // round level m = 9 primaries; C01-R1: 0.001 x 9 < 0.05 holds; C01-R2 has a contrary
    const auto* rl = t.find("round_level");
    rep.check(C::same(rl, R"({"count": 1, "threshold": 6, "met": false, "reasons": ["C01-R1"]})"), "CTR-006",
              "round level " + (rl ? mgh::canonical(*rl) : ""));
    auto r = C::run(bins, {"table", "--root", root.string(), "--out", (tmp / "out").string()});
    rep.check(r.hasDoc && C::same(&r.doc, R"({"outcome": "claim_table_written", "reasons": 6,
                                              "round_level": {"count": 1, "met": false, "threshold": 6}})"),
              "CTR-007", "stdout " + r.r.out);
    // a changed rules file: both commands exit 5 naming the rules file and write nothing
    const fs::path bad = C::fresh(tmp, "bad");
    C::rulesScenario(bad, bins.source);
    const fs::path rules = bad / C::kRules;
    mgh::writeBytes(rules, mgh::readBytes(rules) + "\nA late rule.\n");
    for (const std::string cmd : {"holm", "table"}) {
        const fs::path out = tmp / ("bad-" + cmd);
        if (cmd == "table") mgh::writeBytes(out / "family-table.json", mgh::readBytes(tmp / "out" / "family-table.json"));
        r = C::run(bins, {cmd, "--root", bad.string(), "--out", out.string()});
        rep.check(r.code() == 5 && contains(r.r.err, "claim-table-rules.md"), "CTR-008",
                  cmd + " with changed rules: " + std::to_string(r.code()) + " " + r.r.err);
        rep.check(!pathExists(out / "claim-table.json") && (cmd == "table" || !pathExists(out)), "CTR-009",
                  cmd + " wrote output");
    }
    // a family table made under other rules (rules changed and re-frozen afterwards)
    C::freezeRules(bad);
    const fs::path badTable = tmp / "bad-table";
    r = C::run(bins, {"table", "--root", bad.string(), "--out", badTable.string()});
    rep.check(r.code() == 5 && contains(r.r.err, "other claim-table rules"), "CTR-010",
              "stale family table: " + std::to_string(r.code()) + " " + r.r.err);
    rep.check(!pathExists(badTable / "claim-table.md"), "CTR-011", "stale family table wrote a claim table");
    // analyze U1: a result whose family differs from the entry is a registry problem
    const fs::path prob = C::fresh(tmp, "problem");
    C::rulesScenario(prob, bins.source);
    const fs::path res = prob / C::kResults / "E-01" / "result.json";
    auto doc = mgh::parseJson(mgh::readBytes(res));
    doc.members["family"] = hb::jstring("C01-R2");
    mgh::writeBytes(res, mgh::canonical(doc));
    r = C::run(bins, {"holm", "--root", prob.string(), "--out", (tmp / "prob-out").string()});
    rep.check(r.code() == 5 && contains(r.r.err, "registry problem") && !pathExists(tmp / "prob-out"), "CTR-012",
              "registry problem: " + std::to_string(r.code()) + " " + r.r.err);
    // missing experiments file: exit 3
    r = C::run(bins, {"holm", "--root", C::fresh(tmp, "empty").string(), "--out", (tmp / "empty-out").string()});
    rep.check(r.code() == 3, "CTR-013", "missing experiments file exit " + std::to_string(r.code()));
    r = C::run(bins, {"sideways"});
    rep.check(r.code() == 2, "CTR-014", "unknown subcommand exit " + std::to_string(r.code()));
    // the repository's own inventory and rules: 80 reasons, each once
    const auto repo = C::writeBoth(bins, bins.source, tmp / "repo-out");
    auto ids = field(repo.t, "reasons", "id");
    std::vector<std::string> wantRepo;
    for (int c = 1; c <= 20; ++c)
        for (int k = 1; k <= 4; ++k) wantRepo.push_back("C" + std::string(c < 10 ? "0" : "") + std::to_string(c) + "-R" + std::to_string(k));
    const std::size_t n = ids.size();
    std::sort(ids.begin(), ids.end());
    std::sort(wantRepo.begin(), wantRepo.end());
    rep.check(ids == wantRepo && n == 80, "CTR-015", "repository reasons " + std::to_string(n) + " " + repo.error);
    std::string frozen;
    try {
        const auto f = mgh::parseJson(mgh::readBytes(bins.source / "scripts/experiments/frozen.json"));
        frozen = hb::text(f.find("claim_table_rules") ? f.find("claim_table_rules")->find("sha256") : nullptr);
    } catch (const std::exception&) {
    }
    rep.check(!frozen.empty() && hb::text(repo.t.find("rules_sha256")) == frozen, "CTR-016",
              "repository rules hash is the frozen one");
    return rep.finish();
}
