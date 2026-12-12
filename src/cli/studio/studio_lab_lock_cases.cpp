// MG-922 (Round 7 G4): `studio lab lock-cases --mode e06|e60` (studio family mg.studio.cli/1). The frozen case set of
// E06 (edit contracts under locks, 990 pairs) or E60 (stale-base refusal, 120 cases), drawn in C++ exactly as the
// experiments' make_cases() draws it (midigenesis/analysis/lock_cases.h), with cases_sha256 over its canonical compact
// dump. Offline, read-only, reads no file and writes nothing. Contract:
// specs/922-mg-922-studio-lab-lock-cases/contracts/lock-cases-cli.md. Qt-free.
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/lock_cases.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

R cmdLockCases(Invocation& inv) {
    const Json& m = inv.params["mode"];
    const std::string mode = m.isString() ? m.asString() : std::string();
    if (mode != "e06" && mode != "e60") return R::fail("studio.usage.mode", "give --mode e06 or --mode e60 (the experiment whose case set to draw)");
    const Json cases = mode == "e06" ? analysis::e06Cases() : analysis::e60Cases();
    Json j = Json::object();
    j["schema"] = analysis::kLockCasesSchema;
    j["mode"] = mode;
    j["source"] = "scripts/experiments/" + mode + "/analysis.py make_cases()";
    j["count"] = static_cast<std::int64_t>(cases["cases"].size());
    j["cases_sha256"] = analysis::casesSha256(cases);
    j["cases"] = cases;
    return j;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

CatalogInfo lockCasesCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "unused: the case set depends on no song"},
        "mode": {"type": "string", "minLength": 1, "maxLength": 16, "description": "e06 or e60: the experiment whose frozen case set to draw"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "mode", "source", "count", "cases_sha256", "cases"], "properties": {
        "schema": {"type": "string", "enum": ["mg.lock_cases/1"]},
        "mode": {"type": "string", "enum": ["e06", "e60"]},
        "source": {"type": "string", "description": "the Python make_cases() this case set replaces"},
        "count": {"type": "integer", "minimum": 0},
        "cases_sha256": {"type": "string", "description": "sha256 of the canonical compact dump of cases"},
        "cases": {"type": "object", "description": "the case document exactly as make_cases() returns it (schema, seed, sizes or classes, cases)"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "lab", "lock-cases", "--mode", "e60", "--json"}, 0, "the frozen E60 stale-base case set and its sha256"},
                  {{"studio", "lab", "lock-cases", "--mode", "e99", "--json"}, 2, "an unknown experiment is refused"}};
    return c;
}

}  // namespace

void addLabLockCasesCommand(Registry& r) {
    CommandRow row{"lab lock-cases",
                   "experimental research command: the frozen E06 lock or E60 stale-base case set as make_cases() draws it, with cases_sha256 (--mode e06|e60)",
                   nullptr, false, {0, 1, 2}, cmdLockCases};
    row.catalog = lockCasesCatalog();
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
