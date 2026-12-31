// MG-3611 (F04 registration census), MG-3616 (F09 verification matrix) and MG-3617 (F10 versioned capability
// interface). Qt-free.
//   census-check ROOT          every historical id (tests/catalog/fixtures.json) has exactly one native registration
//   census-report ROOT OUT     one TSV row per registered or historical id (working table, written outside the repo)
//   overlap-check ROOT         MG-3614: tests/catalog/overlap.tsv against the historical ids and the counts of its spec
//   metadata-write ROOT        regenerates tests/catalog/metadata.json from the native registry
//   metadata-check ROOT        two derivations are identical, the committed snapshot is fresh, no breaking change
//                              against it without a migration, and every parameter has an audited unit
//   metadata-selftest          planted removals, unit changes, migrations, unknown fields and duplicate identities
// MG-3645 amendment 001: a fixed baseline (tests/catalog/metadata-baseline.json, the first gated snapshot 3dfe8f526) is
// compared with the committed snapshot as well, so a regenerated snapshot cannot hide a breaking change without a
// migration row; class rows must name the baseline class (from) and the committed class (to); metadata-write refuses to
// write a snapshot with an unmigrated breaking change against the baseline.
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/generators/catalog_metadata.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/generators/performance_edit.h"

using namespace mg;
using namespace mg::gen;

namespace {

namespace fs = std::filesystem;

bool readFile(const fs::path& p, std::string& out) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return false;
    std::stringstream ss;
    ss << in.rdbuf();
    out.clear();
    for (char c : ss.str())
        if (c != '\r') out += c;
    return true;
}
bool writeFile(const fs::path& p, const std::string& text) {
    std::ofstream out(p, std::ios::binary);
    out << text;
    return static_cast<bool>(out);
}
fs::path catalogDir(const std::string& root) { return fs::path(root) / "tests" / "catalog"; }

Json loadJson(const fs::path& p) {
    std::string text;
    if (!readFile(p, text)) return nullptr;
    auto parsed = Json::parse(text);
    return parsed ? parsed.value() : Json(nullptr);
}

std::vector<std::string> historicalIds(const std::string& root, Json* fixtures = nullptr) {
    const auto fx = loadJson(catalogDir(root) / "fixtures.json");
    std::vector<std::string> ids;
    if (fx.isObject() && fx["fixtures"].isObject())
        for (const auto& [id, _] : fx["fixtures"].asObject()) ids.push_back(id);
    if (fixtures) *fixtures = fx;
    return ids;
}

std::string join(const std::vector<std::string>& v) {
    std::string s;
    for (const auto& x : v) s += (s.empty() ? "" : " ") + x;
    return s.empty() ? "-" : s;
}

std::string censusReportText(const std::string& root, std::size_t* rows);

// MG-3611 FR-006, SC-004: the report has one row for each historical id, with a status.
int censusReportProblems(const std::string& root, const std::vector<std::string>& ids) {
    std::size_t rows = 0;
    std::istringstream text(censusReportText(root, &rows));
    std::map<std::string, std::vector<std::string>> statusOf;
    std::string line;
    std::getline(text, line);  // the heading
    std::size_t read = 0;
    for (; std::getline(text, line); ++read) {
        const auto tab = line.find('\t'), next = line.find('\t', tab + 1);
        if (tab == std::string::npos || next == std::string::npos) continue;
        statusOf[line.substr(0, tab)].push_back(line.substr(tab + 1, next - tab - 1));
    }
    int problems = read == rows ? 0 : 1;
    for (const auto& id : ids) {
        const auto& found = statusOf[id];
        if (found.size() == 1 && (found[0] == "registered" || found[0] == "disabled")) continue;
        std::printf("census report: %s has %zu rows, status '%s'\n", id.c_str(), found.size(), found.empty() ? "" : found[0].c_str());
        ++problems;
    }
    return problems;
}

int censusCheck(const std::string& root) {
    const auto ids = historicalIds(root);
    if (ids.empty()) {
        std::printf("census: tests/catalog/fixtures.json unreadable\n");
        return 1;
    }
    const auto& reg = GeneratorRegistry::builtin();
    const auto c = censusAgainst(reg, ids);
    std::map<std::string, int> classes;
    for (const auto& s : reg.list(true)) ++classes[catalogClass(s.id)];
    std::printf("census: %zu historical, %zu registered, added %s, removed %s, duplicates %s, disabled %s\n", c.historical,
                c.registered, join(c.added).c_str(), join(c.removed).c_str(), join(c.duplicates).c_str(), join(c.disabled).c_str());
    std::printf("census classes: profile %d, action %d, selector %d, other %d\n", classes["profile"], classes["action"],
                classes["selector"], classes["other"]);
    // Every policy selector and action must name a registered id (a policy id without a registration is a gap).
    int missing = 0;
    for (const auto* list : {&policySelectorIds(), &policyActionIds()})
        for (const auto& id : *list)
            if (!reg.contains(id)) {
                std::printf("census: policy id %s has no registration\n", id.c_str());
                ++missing;
            }
    if (!c.ok() || missing || censusReportProblems(root, ids)) {
        std::printf("census: FAILED\n");
        return 1;
    }
    std::printf("census: %zu ids reconciled one-to-one, 0 duplicates\n", c.historical);
    return 0;
}

// MG-3614: the committed overlap table: one row for each historical id, one category each, and the counts of its spec (SC-001 to SC-004).
int overlapCheck(const std::string& root) {
    // The table is a study of the 292 engines of its time. An engine that came later is named here; it has no row, because
    // nobody measured it for that study (MG-1546: ii_*, MG-3643: seq_recurrence).
    static const std::set<std::string> kLater = {"ii_brass_chorale",    "ii_brass_section_hits", "ii_picked_guitar", "ii_strummed_guitar",
                                                 "ii_wind_runs",        "ii_wind_thirds",        "seq_recurrence"};
    std::string text;
    if (!readFile(catalogDir(root) / "overlap.tsv", text)) {
        std::printf("overlap: tests/catalog/overlap.tsv missing\n");
        return 1;
    }
    std::istringstream in(text);
    std::string line;
    std::getline(in, line);  // the heading: id, class, primary_category, flags, shared_code_with, close pairs, same effect, gaps, recommendation
    std::vector<std::string> ids;
    std::map<std::string, int> category, flag, gap;
    int problems = 0, unproven = 0;
    const auto parts = [](const std::string& s, const std::string& by) {
        std::vector<std::string> out;
        std::size_t from = 0;
        for (std::size_t at = 0; (at = s.find(by, from)) != std::string::npos; from = at + by.size()) out.push_back(s.substr(from, at - from));
        out.push_back(s.substr(from));
        return out;
    };
    while (std::getline(in, line)) {
        const auto cells = parts(line, "\t");
        if (cells.size() != 9) {
            std::printf("overlap: a row has %zu cells: %s\n", cells.size(), line.c_str());
            ++problems;
            continue;
        }
        ids.push_back(cells[0]);
        ++category[cells[2]];
        for (const auto& f : parts(cells[3], "; ")) ++flag[f];
        for (const auto& g : parts(cells[7], "; ")) ++gap[g];
        if (cells[8] == "consolidate: no (no differential proof)") ++unproven;
        else if (cells[8] != "keep") {
            std::printf("overlap: %s is recommended '%s'\n", cells[0].c_str(), cells[8].c_str());
            ++problems;
        }
    }
    auto want = historicalIds(root), have = ids;
    const auto later = std::erase_if(want, [&](const std::string& id) { return kLater.count(id) != 0; });
    if (later != kLater.size()) {
        std::printf("overlap: %zu of the %zu later engines are in the catalogue\n", static_cast<std::size_t>(later), kLater.size());
        ++problems;
    }
    std::sort(want.begin(), want.end());
    std::sort(have.begin(), have.end());
    if (want.empty() || want != have) {
        std::printf("overlap: %zu rows do not match the %zu historical ids one to one\n", have.size(), want.size());
        ++problems;
    }
    const auto count = [&](const char* what, int found, int expected) {
        if (found == expected) return;
        std::printf("overlap: %s: %d, expected %d\n", what, found, expected);
        ++problems;
    };
    count("distinct function", category["distinct function"], 220);
    count("shared code", category["shared code, distinct parameters"], 48);
    count("defect fixed", category["defect fixed (F05)"], 14);
    count("claim corrected", category["distinct, claim corrected (F05)"], 10);
    count("no differential proof", unproven, 26);
    count("attack-motion profiles", flag["direct-edit profile (attack motion)"], 47);
    count("filters", flag["filter (policy selector)"], 11);
    count("direct-edit actions", flag["direct edit (policy action)"], 3);
    count("profiles that change nothing", gap["profile changes nothing on the four synthetic lanes"], 13);
    count("untested claims", gap["untested claim"], 103);
    std::printf("overlap: %zu rows, %d problems\n", ids.size(), problems);
    return problems ? 1 : 0;
}

std::string censusReportText(const std::string& root, std::size_t* rows) {
    Json fixtures;
    const auto ids = historicalIds(root, &fixtures);
    const auto meta = catalogMetadata(GeneratorRegistry::builtin());
    std::map<std::string, Json> byId;
    for (const auto& e : meta["entries"].asArray()) byId.emplace(e["id"].asString(), e);
    std::set<std::string> all(ids.begin(), ids.end());
    for (const auto& [id, _] : byId) all.insert(id);
    std::string tsv =
        "id\tstatus\tclass\tcategory\tprefix\tversion\tfixture_version\tenabled\troles\tseed_policy\tsustained\tparams\t"
        "profile_adapter\tprofile_fields\tprofile_effect\tattack_motion\tpercussion_only\tpolicy_selector\tpolicy_action\t"
        "fixture_sha256\n";
    for (const auto& id : all) {
        const bool historical = fixtures["fixtures"].contains(id);
        const auto it = byId.find(id);
        const auto& fx = fixtures["fixtures"][id];
        if (it == byId.end()) {
            tsv += id + "\tmissing\t\t\t\t\t" + fx["version"].dump() + "\t\t\t\t\t\t\t\t\t\t\t\t\t" + fx["sha256"].asString() + "\n";
            continue;
        }
        const auto& e = it->second;
        std::string roles, params;
        for (const auto& r : e["roles"].asArray()) roles += (roles.empty() ? "" : ",") + r.asString();
        for (const auto& p : e["params"].asArray())
            params += (params.empty() ? "" : "; ") + p["name"].asString() + "[" + p["min"].dump() + ".." + p["max"].dump() +
                      " def " + p["default"].dump() + (p["integer"].asBool() ? " int" : "") + (p["opt_in"].asBool() ? " optin" : "") + "]";
        const auto& prof = e["surfaces"]["profile"];
        std::string fields;
        if (prof.isObject())
            for (const auto& f : prof["fields"].asArray()) fields += (fields.empty() ? "" : " ") + f.asString();
        tsv += id + "\t" + (historical ? (e["enabled"].asBool() ? "registered" : "disabled") : "added") + "\t" +
               e["class"].asString() + "\t" + e["category"].asString() + "\t" + e["prefix"].asString() + "\t" +
               e["version"].dump() + "\t" + (historical ? fx["version"].dump() : "") + "\t" + e["enabled"].dump() + "\t" +
               roles + "\t" + e["seed_policy"].asString() + "\t" + e["sustained"].dump() + "\t" + params + "\t" +
               (prof.isObject() ? prof["adapter"].asString() : "") + "\t" + fields + "\t" +
               (prof.isObject() ? prof["effect"].asString() : "") + "\t" + (prof.isObject() ? prof["attack_motion"].dump() : "") +
               "\t" + (prof.isObject() ? prof["percussion_only"].dump() : "") + "\t" + e["surfaces"]["policy_selector"].dump() +
               "\t" + e["surfaces"]["policy_action"].dump() + "\t" + (historical ? fx["sha256"].asString() : "") + "\n";
    }
    *rows = all.size();
    return tsv;
}

int censusReport(const std::string& root, const std::string& outPath) {
    std::size_t rows = 0;
    if (!writeFile(outPath, censusReportText(root, &rows))) return 1;
    std::printf("census report: %zu rows\n", rows);
    return 0;
}

std::string snapshotText() { return catalogMetadata(GeneratorRegistry::builtin()).dump(1) + "\n"; }

// MG-3645 amendment 001: problems between the fixed baseline and a snapshot (committed, or live before a write).
std::vector<std::string> baselineProblems(const Json& baseline, const Json& snapshot, const Json& migrations) {
    std::vector<std::string> out;
    for (const auto& c : compareCatalogMetadata(baseline, snapshot, migrations))
        out.push_back("breaking against the baseline " + c.kind + " " + c.id + (c.param.empty() ? "" : "." + c.param) + ": " + c.detail);
    std::map<std::string, std::string> was, now;
    for (const auto& e : baseline["entries"].asArray()) was[e["id"].asString()] = e["class"].asString();
    for (const auto& e : snapshot["entries"].asArray()) now[e["id"].asString()] = e["class"].asString();
    if (migrations.isArray())
        for (const auto& m : migrations.asArray()) {
            if (!m.isObject() || m["kind"].asString() != "class" || m["reason"].asString().empty()) continue;
            const std::string id = m["id"].asString();
            const std::string b = was.count(id) ? was[id] : "(none)", c = now.count(id) ? now[id] : "(none)";
            if (m["from"].asString() != b || m["to"].asString() != c)
                out.push_back("class row mismatch " + id + ": from " + m["from"].asString() + " to " + m["to"].asString() + ", baseline " + b +
                              ", committed " + c);
        }
    return out;
}

bool loadBaseline(const std::string& root, Json& out) {
    std::string text;
    if (!readFile(catalogDir(root) / "metadata-baseline.json", text)) return false;
    auto j = Json::parse(text);
    if (!j || !j.value().isObject() || !j.value()["entries"].isArray()) return false;
    out = j.value();
    return true;
}

int metadataWrite(const std::string& root) {
    Json baseline;
    if (!loadBaseline(root, baseline)) {
        std::printf("metadata-write: baseline tests/catalog/metadata-baseline.json missing or unreadable; nothing written\n");
        return 1;
    }
    const auto migrations = loadJson(catalogDir(root) / "metadata-migrations.json");
    const auto refused = baselineProblems(baseline, catalogMetadata(GeneratorRegistry::builtin()), migrations["migrations"]);
    for (const auto& p : refused) std::printf("metadata-write: %s\n", p.c_str());
    if (!refused.empty()) {
        std::printf("metadata-write: nothing written\n");
        return 1;
    }
    if (!writeFile(catalogDir(root) / "metadata.json", snapshotText())) return 1;
    std::printf("wrote tests/catalog/metadata.json\n");
    return 0;
}

int metadataCheck(const std::string& root) {
    int problems = 0;
    const auto first = snapshotText(), second = snapshotText();
    if (first != second) {
        std::printf("metadata: two derivations differ\n");
        ++problems;
    }
    std::string committedText;
    if (!readFile(catalogDir(root) / "metadata.json", committedText)) {
        std::printf("metadata: tests/catalog/metadata.json missing\n");
        return 1;
    }
    const auto committed = Json::parse(committedText);
    if (!committed) {
        std::printf("metadata: committed snapshot does not parse\n");
        return 1;
    }
    const auto current = catalogMetadata(GeneratorRegistry::builtin());
    const auto migrations = loadJson(catalogDir(root) / "metadata-migrations.json");
    for (const auto& c : compareCatalogMetadata(committed.value(), current, migrations["migrations"])) {
        std::printf("metadata: breaking %s %s%s%s: %s\n", c.kind.c_str(), c.id.c_str(), c.param.empty() ? "" : ".",
                    c.param.c_str(), c.detail.c_str());
        ++problems;
    }
    Json baseline;
    if (!loadBaseline(root, baseline)) {
        std::printf("metadata: baseline tests/catalog/metadata-baseline.json missing or unreadable\n");
        ++problems;
    } else {
        for (const auto& p : baselineProblems(baseline, committed.value(), migrations["migrations"])) {
            std::printf("metadata: %s\n", p.c_str());
            ++problems;
        }
    }
    int unspecified = 0;
    for (const auto& e : current["entries"].asArray())
        for (const auto& p : e["params"].asArray())
            if (p["unit"].asString() == "unspecified") {
                std::printf("metadata: no audited unit for %s.%s\n", e["id"].asString().c_str(), p["name"].asString().c_str());
                ++unspecified;
            }
    problems += unspecified;
    const bool fresh = committedText == first;
    if (!fresh) {
        std::printf("metadata: committed snapshot is stale (run catalog_metadata_tool metadata-write)\n");
        ++problems;
    }
    std::printf("metadata: %lld entries, schema %d, %d problems%s\n", static_cast<long long>(current["count"].asInt()),
                kCatalogMetadataSchemaVersion, problems, problems ? "" : ", snapshot fresh and compatible");
    return problems ? 1 : 0;
}

// Planted defects. Each must be detected; each accepted variant must stay quiet.
int metadataSelftest() {
    int failures = 0, checks = 0;
    auto expect = [&](const char* what, bool ok) {
        ++checks;
        if (!ok) {
            std::printf("selftest FAILED: %s\n", what);
            ++failures;
        }
    };
    const auto base = catalogMetadata(GeneratorRegistry::builtin());
    auto mutate = [&](auto fn) {
        auto copy = Json::parse(base.dump()).value();
        fn(copy);
        return copy;
    };
    auto kinds = [](const std::vector<CatalogChange>& v) {
        std::string s;
        for (const auto& c : v) s += c.kind + ":" + c.id + (c.param.empty() ? "" : "." + c.param) + " ";
        return s;
    };
    expect("identical snapshot is compatible", compareCatalogMetadata(base, base, nullptr).empty());
    // Find a parametrised entry for the planted parameter changes.
    std::size_t withParam = 0;
    const auto& entries = base["entries"].asArray();
    while (withParam < entries.size() && entries[withParam]["params"].asArray().empty()) ++withParam;
    expect("some entry has parameters", withParam < entries.size());
    const auto pid = entries[withParam]["id"].asString();
    const auto pname = entries[withParam]["params"].asArray()[0]["name"].asString();

    const auto removed = mutate([](Json& j) { j["entries"].mutArray().erase(j["entries"].mutArray().begin()); });
    const auto firstId = entries[0]["id"].asString();
    auto r = compareCatalogMetadata(base, removed, nullptr);
    expect("removed identity fails", r.size() == 1 && r[0].kind == "removed" && r[0].id == firstId);
    const Json migRemoved = JsonArray{JsonObject{{"id", firstId}, {"kind", "removed"}, {"reason", "planted migration"}}};
    expect("declared removal passes", compareCatalogMetadata(base, removed, migRemoved).empty());
    const Json noReason = JsonArray{JsonObject{{"id", firstId}, {"kind", "removed"}}};
    expect("migration without a reason is ignored", compareCatalogMetadata(base, removed, noReason).size() == 1);

    const auto unit = mutate([&](Json& j) { j["entries"].mutArray()[withParam]["params"].mutArray()[0]["unit"] = "planted_unit"; });
    r = compareCatalogMetadata(base, unit, nullptr);
    expect("changed unit fails", r.size() == 1 && r[0].kind == "unit" && r[0].id == pid && r[0].param == pname);
    const Json migUnit = JsonArray{JsonObject{{"id", pid}, {"param", pname}, {"kind", "unit"}, {"reason", "planted"}}};
    expect("declared unit migration passes", compareCatalogMetadata(base, unit, migUnit).empty());

    const auto bounds = mutate([&](Json& j) { j["entries"].mutArray()[withParam]["params"].mutArray()[0]["max"] = 1e9; });
    expect("changed bound fails", kinds(compareCatalogMetadata(base, bounds, nullptr)).starts_with("bounds:"));
    const auto def = mutate([&](Json& j) { j["entries"].mutArray()[withParam]["params"].mutArray()[0]["default"] = -1e9; });
    expect("changed default fails", kinds(compareCatalogMetadata(base, def, nullptr)).starts_with("default:"));
    const auto gone = mutate([&](Json& j) { j["entries"].mutArray()[withParam]["params"].mutArray().clear(); });
    expect("removed parameter fails", kinds(compareCatalogMetadata(base, gone, nullptr)).starts_with("param_removed:"));
    const auto integer = mutate([&](Json& j) {
        auto& p = j["entries"].mutArray()[withParam]["params"].mutArray()[0];
        p["integer"] = !p["integer"].asBool();
    });
    expect("changed integer flag fails", kinds(compareCatalogMetadata(base, integer, nullptr)).starts_with("integer:"));

    std::size_t prof = 0;
    while (prof < entries.size() && !entries[prof]["surfaces"]["profile"].isObject()) ++prof;
    expect("some entry is a profile", prof < entries.size());
    const auto lost = mutate([&](Json& j) {
        auto& e = j["entries"].mutArray()[prof];
        e["surfaces"]["profile"] = nullptr;
        e["class"] = "other";
    });
    const auto lostKinds = kinds(compareCatalogMetadata(base, lost, nullptr));
    expect("lost profile fails", lostKinds.find("class:") != std::string::npos && lostKinds.find("surface:") != std::string::npos);

    const auto unknown = mutate([](Json& j) {
        j["future_field"] = "x";
        j["entries"].mutArray()[0]["future_field"] = JsonObject{{"nested", true}};
    });
    expect("unknown fields are ignored", compareCatalogMetadata(base, unknown, nullptr).empty());
    const auto added = mutate([](Json& j) {
        auto e = j["entries"].asArray()[0];
        e["id"] = "zz_planted_addition";
        j["entries"].mutArray().push_back(e);
    });
    expect("an addition is not breaking", compareCatalogMetadata(base, added, nullptr).empty());
    const auto major = mutate([](Json& j) { j["schema_version"] = kCatalogMetadataSchemaVersion + 1; });
    r = compareCatalogMetadata(base, major, nullptr);
    expect("new major version refused", r.size() == 1 && r[0].kind == "version");
    const auto other = mutate([](Json& j) { j["schema"] = "midigenesis.other"; });
    r = compareCatalogMetadata(base, other, nullptr);
    expect("other schema refused", r.size() == 1 && r[0].kind == "schema");

    // MG-3645 amendment 001: a regenerated snapshot cannot hide a class change from the fixed baseline.
    {
        const auto moved = mutate([&](Json& j) { j["entries"].mutArray()[prof]["class"] = "planted_class"; });
        const auto pidc = entries[prof]["id"].asString(), was = entries[prof]["class"].asString();
        auto bp = baselineProblems(base, moved, nullptr);
        expect("regenerated class change without a row fails",
               bp.size() == 1 && bp[0].rfind("breaking against the baseline class " + pidc + ":", 0) == 0);
        const Json row = JsonArray{JsonObject{{"id", pidc}, {"kind", "class"}, {"from", was}, {"to", "planted_class"},
                                              {"commit", "0000000"}, {"reason", "planted"}}};
        expect("regenerated class change with its row passes", baselineProblems(base, moved, row).empty());
        const Json wrong = JsonArray{JsonObject{{"id", pidc}, {"kind", "class"}, {"from", "not_" + was}, {"to", "planted_class"},
                                                {"commit", "0000000"}, {"reason", "planted"}}};
        bp = baselineProblems(base, moved, wrong);
        expect("class row with the wrong from fails", bp.size() == 1 && bp[0].rfind("class row mismatch " + pidc, 0) == 0);
    }

    // Census: duplicate identities fail in either list; additions and disabled rows are reported, not failures.
    std::vector<std::string> ids;
    for (const auto& e : entries) ids.push_back(e["id"].asString());
    expect("census of the snapshot reconciles", censusOfSnapshot(base, ids).ok());
    auto dupHistory = ids;
    dupHistory.push_back(ids[0]);
    auto c = censusOfSnapshot(base, dupHistory);
    expect("duplicate historical id fails", !c.ok() && c.duplicates == std::vector<std::string>{ids[0]});
    c = censusOfSnapshot(added, ids);
    expect("added id is listed", c.ok() && c.added == std::vector<std::string>{"zz_planted_addition"});
    const auto dupRegistered = mutate([](Json& j) { j["entries"].mutArray().push_back(Json(j["entries"].asArray()[0])); });
    c = censusOfSnapshot(dupRegistered, ids);
    expect("duplicate registration fails", !c.ok() && c.duplicates.size() == 1);
    c = censusOfSnapshot(removed, ids);
    expect("missing registration fails", !c.ok() && c.removed == std::vector<std::string>{firstId});
    const auto disabled = mutate([](Json& j) { j["entries"].mutArray()[0]["enabled"] = false; });
    c = censusOfSnapshot(disabled, ids);
    expect("disabled id keeps its row", c.ok() && c.disabled == std::vector<std::string>{firstId});

    // A registry built here: duplicate add is refused by the registry itself.
    GeneratorRegistry g;
    StrategyInfo s;
    s.id = "planted_dup";
    s.name = "Planted";
    s.category = "math";
    s.roles = {TrackRole::Lead};
    s.provenance = "planted";
    auto fn = [](const StrategyInput&, RandomStream&) { return Result<std::vector<Note>>(std::vector<Note>{}); };
    expect("first registration accepted", static_cast<bool>(g.add(s, fn)));
    expect("duplicate registration refused by the registry", !g.add(s, fn));

    if (failures) return 1;
    std::printf("metadata selftest: all %d checks passed\n", checks);
    return 0;
}

int usage() {
    std::fprintf(stderr, "usage: catalog_metadata_tool census-check|overlap-check|metadata-write|metadata-check ROOT | census-report ROOT OUT | metadata-selftest\n");
    return 2;
}

}  // namespace

MG_TEST_MAIN_ARGS(catalog_metadata_tool, int argc, char** argv) {
    if (argc < 2) return usage();
    const std::string cmd = argv[1];
    if (cmd == "census-check" && argc == 3) return censusCheck(argv[2]);
    if (cmd == "census-report" && argc == 4) return censusReport(argv[2], argv[3]);
    if (cmd == "overlap-check" && argc == 3) return overlapCheck(argv[2]);
    if (cmd == "metadata-write" && argc == 3) return metadataWrite(argv[2]);
    if (cmd == "metadata-check" && argc == 3) return metadataCheck(argv[2]);
    if (cmd == "metadata-selftest" && argc == 2) return metadataSelftest();
    return usage();
}
