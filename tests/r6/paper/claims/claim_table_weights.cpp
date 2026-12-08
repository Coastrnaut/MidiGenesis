// MG-973 (Round 7 HB): governance.r6_claim_table_weights, converted from tests/r6/paper/claims/test_claim_table_weights.py
// (MG-820): every listed entry carries weight, family, moves, raw and adjusted p, support rule and outcome, whatever
// its outcome; Markdown and JSON agree; writes are deterministic. `mg_evidence claims holm|table` as subprocesses;
// conditions copied verbatim (T3), `.6g` through tests/r6/hb/decimal_text.h on the JSON digit string.
// Assertion ids: specs/973-mg-973-convert-paper-claims-lineage/evidence/map-test_claim_table_weights.md.
#include "decimal_text.h"
#include "files.h"
#include "hb_claims_root.h"
#include "mg_temp_dir.h"
#include "mg_test_main.h"
#include "report.h"

#include <algorithm>
#include <set>

namespace {

namespace fs = std::filesystem;
namespace C = hb::claims;

const char* const kKeys[] = {"weight", "family", "moves", "p_raw", "adjusted_p", "support_rule", "outcome"};

std::vector<std::string> split(const std::string& s, const std::string& sep) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const auto at = s.find(sep, start);
        out.push_back(s.substr(start, at == std::string::npos ? std::string::npos : at - start));
        if (at == std::string::npos) break;
        start = at + sep.size();
    }
    return out;
}
std::string strip(std::string s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    return s.substr(b, s.find_last_not_of(" \t\r\n") - b + 1);
}
bool startsWith(const std::string& s, const std::string& p) { return s.compare(0, p.size(), p) == 0; }
bool in(const std::vector<std::string>& v, const std::string& x) { return std::find(v.begin(), v.end(), x) != v.end(); }
std::size_t count(const std::string& s, const std::string& p) {
    std::size_t n = 0;
    for (auto at = s.find(p); at != std::string::npos; at = s.find(p, at + p.size())) ++n;
    return n;
}
// Python str() of a JSON scalar: None for null, the string itself, the number spelling.
std::string pyStr(const mgh::JsonValue* v) {
    if (!v || v->kind == mgh::JsonValue::Kind::Null) return "None";
    return hb::text(v);
}
bool isFloat(const mgh::JsonValue* v) {  // json.loads gives a float for a spelling with a point or an exponent
    return v && v->kind == mgh::JsonValue::Kind::Number && v->text.find_first_of(".eE") != std::string::npos;
}

}  // namespace

MG_TEST_MAIN_ARGS(r6_claim_table_weights, int argc, char** argv) {
    mgh::Report rep("r6_claim_table_weights");
    const hb::Bins bins = hb::parseBins(argc, argv);
    mgtest::ScopedTempDir dir("mg973-weights-");
    const fs::path tmp = dir.path();
    std::string err = !bins.error.empty() ? bins.error : !dir.ok() ? std::string("no scratch folder") : std::string();
    const fs::path root = tmp / "root";
    if (err.empty()) err = C::rulesScenario(C::fresh(tmp, "root"), bins.source);
    // CTW-000: the expect collector (setup failures fail the test too; OK only when nothing failed)
    if (!rep.check(err.empty(), "CTW-000", "usage, scratch folder or planted scenario: " + err)) return rep.finish();
    const fs::path out = tmp / "out";
    const auto r = C::run(bins, {"table", "--root", root.string(), "--out", out.string()});
    rep.check(r.code() == 3, "CTW-001", "table without a family table exit " + std::to_string(r.code()));
    const auto both = C::writeBoth(bins, root, out);
    const auto& t = both.t;
    std::vector<const mgh::JsonValue*> listed;
    if (const auto* rs = t.find("reasons"))
        for (const auto& reason : rs->items)
            if (const auto* es = reason.find("entries"))
                for (const auto& e : es->items) listed.push_back(&e);
    std::set<std::string> outcomes;
    for (const auto* e : listed) outcomes.insert(pyStr(e->find("outcome")));
    std::string shown;
    for (const auto& o : outcomes) shown += o + " ";
    rep.check(outcomes == std::set<std::string>{"support", "null", "contrary", "not_run", "not_estimable"}, "CTW-002",
              "outcomes listed " + shown + both.error);
    for (const auto* e : listed) {
        std::string missing;
        for (const char* k : kKeys)
            if (!e->find(k)) missing += std::string(k) + " ";
        rep.check(missing.empty(), "CTW-003", hb::text(e->find("id")) + " lacks " + missing);
    }
    const std::string md = hb::readText(out / "claim-table.md");
    const auto lines = split(md, "\n");
    auto first = [&](const std::string& prefix) {
        for (const auto& ln : lines)
            if (startsWith(ln, prefix)) return ln;
        return std::string();
    };
    std::vector<std::string> ids;
    if (const auto* rs = t.find("reasons"))
        for (const auto& reason : rs->items) {
            const std::string id = hb::text(reason.find("id"));
            ids.push_back(id);
            const std::string row = first("| " + id + " | ");
            rep.check(row.find("| " + hb::text(reason.find("after")) + " |") != std::string::npos, "CTW-004",
                      id + " status differs in Markdown");
            if (const auto* es = reason.find("entries"))
                for (const auto& e : es->items) {
                    const std::string eid = hb::text(e.find("id"));
                    const std::string erow = first("| " + id + " | " + eid + " | ");
                    std::vector<std::string> cells;
                    for (const auto& c : split(erow, " | ")) cells.push_back(strip(c));
                    const auto* fam = e.find("family");
                    const std::string family = fam && fam->kind == mgh::JsonValue::Kind::String && !fam->text.empty() ? fam->text : "-";
                    rep.check(in(cells, hb::text(e.find("weight"))) && in(cells, pyStr(e.find("outcome"))) && in(cells, family),
                              "CTW-005", id + "/" + eid + " Markdown row lacks weight/outcome/family: " + erow);
                    if (isFloat(e.find("adjusted_p")))
                        rep.check(in(cells, hb::dec::g(e.find("adjusted_p")->text, 6)), "CTW-006",
                                  eid + " adjusted p missing in Markdown");
                    const auto* rule = e.find("support_rule");
                    rep.check(erow.find(C::kRule) != std::string::npos || !rule || rule->kind == mgh::JsonValue::Kind::Null,
                              "CTW-007", eid + " support rule missing in Markdown");
                }
        }
    std::vector<std::string> mdReasons;
    for (const auto& ln : lines)
        if (startsWith(ln, "| C") && count(ln, " | ") == 5) {
            const std::string c0 = split(ln, " | ")[0];
            mdReasons.push_back(c0.size() > 2 ? c0.substr(2) : "");
        }
    rep.check(mdReasons == ids, "CTW-008", "Markdown reasons differ from the JSON reasons");
    std::map<std::string, std::string> firstBytes;
    for (const char* n : {"family-table.json", "claim-table.json", "claim-table.md"}) firstBytes[n] = hb::readText(out / n);
    C::writeBoth(bins, root, out);
    bool same = true, crlf = false;
    for (const auto& [n, b] : firstBytes) {
        same = same && hb::readText(out / n) == b;
        crlf = crlf || b.find("\r\n") != std::string::npos;
    }
    rep.check(same, "CTW-009", "second write differs");
    rep.check(!crlf, "CTW-010", "CRLF in output");
    return rep.finish();
}
