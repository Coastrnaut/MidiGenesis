// MG-973 (Round 7 HB): governance.r6_family_holm_once, converted from tests/r6/paper/claims/test_family_holm_once.py
// (MG-820): Holm once per family over the preregistered members, m never reduced. `mg_evidence claims holm` runs as a
// subprocess on a planted root (tests/r6/hb/hb_claims_root.h); the stats.holm call count stays a residual Python file
// (residual_family_holm_once.py, run with python -I, OK line required). Conditions and values copied verbatim (T3).
// Assertion ids: specs/973-mg-973-convert-paper-claims-lineage/evidence/map-test_family_holm_once.md.
#include "files.h"
#include "hb_claims_root.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <cmath>
#include <set>

namespace {

namespace fs = std::filesystem;
namespace C = hb::claims;

std::vector<double> nums(const mgh::JsonValue* members, const std::string& key) {
    std::vector<double> out;
    if (members)
        for (const auto& m : members->items) out.push_back(C::num(m.find(key)));
    return out;
}

bool close(const std::vector<double>& a, const std::vector<double>& b) {  // all(abs(a - b) <= 1e-12 for zip(a, b))
    for (std::size_t i = 0; i < std::min(a.size(), b.size()); ++i)
        if (!(std::fabs(a[i] - b[i]) <= 1e-12)) return false;
    return true;
}

std::string show(const std::vector<double>& v) {
    std::string s;
    for (double x : v) s += (s.empty() ? "" : ", ") + std::to_string(x);
    return "[" + s + "]";
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_family_holm_once, int argc, char** argv) {
    mgh::Report rep("r6_family_holm_once");
    const hb::Bins bins = hb::parseBins(argc, argv);
    const std::string R = C::kRule;
    const std::vector<C::Spec> specs = {
        {1, "contrast", "C01-R1", {"C01-R1"}, R}, {2, "contrast", "C01-R1", {"C01-R1"}, R},
        {3, "contrast", "C01-R1", {"C01-R1"}, R}, {4, "contrast", "C01-R2", {"C01-R2"}, R},
        {5, "contrast", "C01-R2", {"C01-R2"}, R}, {6, "contrast", "C01-R2", {"C01-R2"}, R},
        {7, "census", "none", {"C01-R1"}, ""},    {8, "check", "none", {"C01-R1"}, ""},
        {9, "by_construction", "none", {"C01-R1"}, ""}, {10, "reanalysis", "none", {"C01-R1"}, ""},
        {11, "contrast", "none", {"C01-R2"}, ""}};
    const std::map<int, C::Result> results = {
        {1, {"support", "0.01", ""}}, {2, {"support", "0.04", ""}}, {3, {"null", "0.03", ""}},
        {4, {"support", "0.01", ""}}, {5, {"not_run", "", "freeze_mismatch"}},
        {6, {"not_estimable", "", "no paired units"}}, {7, {"support", "", ""}}, {8, {"support", "", ""}},
        {10, {"support", "0.001", ""}}};
    mgtest::ScopedTempDir dir("mg973-holm-");
    const fs::path tmp = dir.path();
    std::string err = !bins.error.empty() ? bins.error : !dir.ok() ? std::string("no scratch folder") : std::string();
    const fs::path root = tmp / "root";
    if (err.empty()) err = C::plant(C::fresh(tmp, "root"), bins.source, specs, results);
    // FHO-000: the expect collector (setup failures fail the test too; OK only when nothing failed)
    if (!rep.check(err.empty(), "FHO-000", "usage, scratch folder or planted root: " + err)) return rep.finish();
    const auto before = C::resultHashes(root);
    const fs::path out = tmp / "out";
    const auto r = C::run(bins, {"holm", "--root", root.string(), "--out", out.string()});
    rep.check(r.code() == 0 && r.hasDoc && r.str("outcome") == "family_table_written", "FHO-001", "holm: " + r.r.err);
    const std::string first = hb::readText(out / "family-table.json");
    mgh::JsonValue ft;
    try {
        ft = mgh::parseJson(first);
    } catch (const std::exception&) {
    }
    std::map<std::string, const mgh::JsonValue*> fam;
    if (const auto* fs_ = ft.find("families"))
        for (const auto& f : fs_->items) fam[hb::text(f.find("family"))] = &f;
    std::vector<std::string> names;
    for (const auto& kv : fam) names.push_back(kv.first);
    rep.check(names == std::vector<std::string>{"C01-R1", "C01-R2"}, "FHO-002", "families listed differ");
    const mgh::JsonValue empty = hb::jobject();
    const mgh::JsonValue& f1 = fam.count("C01-R1") ? *fam["C01-R1"] : empty;
    const auto ref = C::refHolm({0.01, 0.04, 0.03});
    rep.check(C::num(f1.find("m")) == 3, "FHO-003", "C01-R1 m " + hb::text(f1.find("m")));
    const auto got = nums(f1.find("members"), "adjusted_p");
    rep.check(got.size() == 3 && close(got, ref), "FHO-004", "adjusted " + show(got) + " vs " + show(ref));
    rep.check(close(ref, {0.03, 0.06, 0.06}), "FHO-005", "reference Holm values");
    std::vector<std::string> holds;
    if (const auto* ms = f1.find("members"))
        for (const auto& m : ms->items) holds.push_back(m.find("rule_holds") ? mgh::canonical(*m.find("rule_holds")) : "");
    rep.check(holds == std::vector<std::string>{"true", "false", "false"}, "FHO-006", "rule holds only below 0.05");
    const mgh::JsonValue& f2 = fam.count("C01-R2") ? *fam["C01-R2"] : empty;
    rep.check(C::num(f2.find("m")) == 3, "FHO-007", "C01-R2 m " + hb::text(f2.find("m")) + " (must stay the preregistered count)");
    std::vector<std::string> p1;
    if (const auto* ps = f2.find("p1_named"))
        for (const auto& p : ps->items) p1.push_back(hb::text(p.find("id")));
    rep.check(p1 == std::vector<std::string>{"E05", "E06"}, "FHO-008", "named p = 1 members " + hb::text(f2.find("p1_named")));
    rep.check(nums(f2.find("members"), "p_used") == std::vector<double>{0.01, 1.0, 1.0}, "FHO-009",
              "unrun members counted with p = 1");
    const auto a2 = nums(f2.find("members"), "adjusted_p");
    rep.check(!a2.empty() && std::fabs(a2[0] - 0.03) <= 1e-12, "FHO-010", "run member adjusted = 3 x raw");
    std::set<std::string> members;
    for (const auto& kv : fam)
        if (const auto* ms = kv.second->find("members"))
            for (const auto& m : ms->items) members.insert(hb::text(m.find("id")));
    bool clean = true;
    for (const char* x : {"E07", "E08", "E09", "E10", "E11"}) clean = clean && !members.count(x);
    rep.check(clean, "FHO-011", "instruments or family-less entries in a family");
    const mgh::JsonValue& lvl = ft.find("round_level") ? *ft.find("round_level") : empty;
    rep.check(C::num(lvl.find("m")) == 6 && C::num(lvl.find("threshold")) == 6, "FHO-012",
              "round level m " + hb::text(lvl.find("m")));
    const auto rlRef = C::refHolm({0.01, 0.04, 0.03, 0.01, 1.0, 1.0});
    rep.check(close(nums(lvl.find("members"), "adjusted_p"), rlRef), "FHO-013", "round-level Holm");
    const auto r2 = C::run(bins, {"holm", "--root", root.string(), "--out", out.string()});
    rep.check(r2.code() == 0 && hb::readText(out / "family-table.json") == first, "FHO-014", "second write differs");
    rep.check(C::resultHashes(root) == before, "FHO-015", "a result file changed");
    // Holm runs once per family and once at round level: the residual counts stats.holm calls in process
    mgh::RunSpec s;
    s.program = bins.python.string();
    s.args = {"-I", (bins.source / "tests/r6/paper/claims/residual_family_holm_once.py").string(), root.string()};
    s.timeoutSeconds = 120;
    const auto res = mgh::run(s);
    rep.check(res.exitCode == 0 && res.out.find("residual_family_holm_once: OK") != std::string::npos, "FHO-016",
              "FAIL residual_family_holm_once.py: exit " + std::to_string(res.exitCode) + " " + hb::tail(res.out + res.err, 400));
    return rep.finish();
}
