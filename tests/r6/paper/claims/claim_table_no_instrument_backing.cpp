// MG-973 (Round 7 HB): governance.r6_claim_table_no_instrument_backing, converted from
// tests/r6/paper/claims/test_claim_table_no_instrument_backing.py (MG-820): only a rule-holding contrast member of the
// family backs a reason; reanalysis, check, census, by_construction and family-less contrast entries never move a
// status. `mg_evidence claims holm|table` as subprocesses; conditions copied verbatim (T3).
// Assertion ids: specs/973-mg-973-convert-paper-claims-lineage/evidence/map-test_claim_table_no_instrument_backing.md.
#include "files.h"
#include "hb_claims_root.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

namespace {

namespace fs = std::filesystem;
namespace C = hb::claims;

std::vector<std::string> backedWithoutMember(const mgh::JsonValue& ft, const mgh::JsonValue& t) {
    std::map<std::string, const mgh::JsonValue*> fams;
    if (const auto* fs_ = ft.find("families"))
        for (const auto& f : fs_->items) fams[hb::text(f.find("family"))] = &f;
    std::vector<std::string> out;
    if (const auto* rs = t.find("reasons"))
        for (const auto& r : rs->items) {
            const std::string id = hb::text(r.find("id"));
            if (hb::text(r.find("after")) != "newly backed") continue;
            bool member = false;
            if (fams.count(id))
                if (const auto* ms = fams[id]->find("members"))
                    for (const auto& m : ms->items) {
                        const auto* holds = m.find("rule_holds");
                        member = member || (hb::text(m.find("weight")) == "contrast" && hb::text(m.find("family")) == id &&
                                            holds && holds->kind == mgh::JsonValue::Kind::Bool && holds->boolean);
                    }
            if (!member) out.push_back(id);
        }
    return out;
}

std::string joined(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : ", ") + x;
    return "[" + s + "]";
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_claim_table_no_instrument_backing, int argc, char** argv) {
    mgh::Report rep("r6_claim_table_no_instrument_backing");
    const hb::Bins bins = hb::parseBins(argc, argv);
    const std::string R = C::kRule;
    const std::vector<C::Spec> specs = {
        {1, "reanalysis", "none", {"C01-R1"}, R}, {2, "check", "none", {"C01-R1"}, ""},
        {3, "census", "none", {"C01-R1"}, ""},     {4, "by_construction", "none", {"C01-R1"}, ""},
        {5, "contrast", "none", {"C01-R2"}, R},    {6, "contrast", "C01-R3", {"C01-R3"}, R}};
    const std::map<int, C::Result> results = {{1, {"support", "0.0001", ""}}, {2, {"support", "", ""}},
                                              {3, {"support", "", ""}},       {4, {"support", "", ""}},
                                              {5, {"support", "0.0001", ""}}, {6, {"null", "0.6", ""}}};
    mgtest::ScopedTempDir dir("mg973-instr-");
    const fs::path tmp = dir.path();
    std::string err = !bins.error.empty() ? bins.error : !dir.ok() ? std::string("no scratch folder") : std::string();
    const fs::path root = tmp / "root";
    if (err.empty()) err = C::plant(C::fresh(tmp, "root"), bins.source, specs, results);
    const auto both = err.empty() ? C::writeBoth(bins, root, tmp / "out") : C::Both{err, {}, {}};
    // CNI-000: the expect collector (setup failures fail the test too; OK only when nothing failed)
    if (!rep.check(both.error.empty(), "CNI-000", "usage, scratch folder or planted root: " + both.error))
        return rep.finish();
    const auto& ft = both.ft;
    const auto& t = both.t;
    std::map<std::string, const mgh::JsonValue*> rows;
    if (const auto* rs = t.find("reasons"))
        for (const auto& r : rs->items) rows[hb::text(r.find("id"))] = &r;
    const mgh::JsonValue empty = hb::jobject();
    auto row = [&](const std::string& id) -> const mgh::JsonValue& { return rows.count(id) ? *rows[id] : empty; };
    auto after = [&](const std::string& id) { return hb::text(row(id).find("after")); };
    auto entries = [&](const std::string& id) {
        std::vector<std::pair<std::string, std::string>> v;
        if (const auto* es = row(id).find("entries"))
            for (const auto& e : es->items) v.emplace_back(hb::text(e.find("id")), hb::text(e.find("role")));
        return v;
    };
    rep.check(after("C01-R1") == "untested", "CNI-001", "instruments backed C01-R1: " + after("C01-R1"));
    std::vector<std::pair<std::string, std::string>> want;
    for (int i = 1; i < 5; ++i) want.emplace_back("E0" + std::to_string(i), "description or check");
    rep.check(entries("C01-R1") == want, "CNI-002", "instruments listed as description or check");
    rep.check(after("C01-R2") == "untested", "CNI-003", "family-less contrast moved C01-R2: " + after("C01-R2"));
    const auto e2 = entries("C01-R2");
    rep.check(!e2.empty() && e2[0].second == "description or check", "CNI-004", "family-less contrast role");
    rep.check(after("C01-R3") == "measured: null", "CNI-005", "the family member still decides its own reason");
    const auto* c21 = row("C02-R1").find("entries");
    rep.check(after("C02-R1") == "untested" && c21 && c21->kind == mgh::JsonValue::Kind::Array && c21->items.empty(),
              "CNI-006", "a reason no entry targets (only build features) stays untested");
    std::vector<std::string> families;
    if (const auto* fs_ = ft.find("families"))
        for (const auto& f : fs_->items) families.push_back(hb::text(f.find("family")));
    rep.check(families == std::vector<std::string>{"C01-R3"}, "CNI-007", "families " + joined(families));
    const auto* rl = t.find("round_level");
    rep.check(rl && C::num(rl->find("count")) == 0, "CNI-008", "instruments counted at round level");
    // SC-002 across every planted case of this test and the rules scenario
    const fs::path rs = C::fresh(tmp, "rules");
    const std::string rsErr = C::rulesScenario(rs, bins.source);
    const auto rsBoth = rsErr.empty() ? C::writeBoth(bins, rs, tmp / "rules-out") : C::Both{rsErr, {}, {}};
    for (const auto* pair : {&both, &rsBoth}) {
        const auto bad = backedWithoutMember(pair->ft, pair->t);
        rep.check(bad.empty() && pair->error.empty(), "CNI-009",
                  "newly backed without a rule-holding contrast member: " + joined(bad) + " " + pair->error);
    }
    return rep.finish();
}
