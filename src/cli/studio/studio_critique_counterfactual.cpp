// `studio critique counterfactual` (MG-748, R6-161). Contract:
// specs/748-mg-748-counterfactual-planted-fault-critique-harness/contracts/critique-counterfactual.md.
// Runs the mg_core counterfactual harness on the opened song: plants each requested critique fault class and size,
// runs the arms on the faulted and the original song and prints the pairs and per-arm summaries; outcome scored |
// incomplete (exit 0 either way). The frozen mapping table is used unless --mapping names another file, which is
// refused when its sha256 differs (studio.validation.mapping_changed). Read-only; never commits; offline, 0 USD; no
// clock, path or machine data in the result. Qt-free.
#include <sstream>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/core/project.h"
#include "midigenesis/orchestration/critique_counterfactual.h"

namespace mg::studio {

namespace {

using R = Result<Json>;

R usage(const std::string& message) { return R::fail("studio.usage.critique_counterfactual", message); }

std::vector<std::string> listOf(const Json& v) {
    std::vector<std::string> out;
    if (!v.isString()) return out;
    std::stringstream ss(v.asString());
    std::string item;
    while (std::getline(ss, item, ','))
        if (!item.empty()) out.push_back(item);
    return out;
}

R cmdCritiqueCounterfactual(Invocation& inv) {
    if (inv.params["args"].isArray() && inv.params["args"].size() > 0) return usage("critique counterfactual takes no positional words");
    if (inv.inputPath.empty() && inv.projectDir.empty()) return usage("no song: give --input <song> or --project <dir>");
    orch::CounterfactualOptions o;
    if (inv.params["song_id"].isString()) o.songId = inv.params["song_id"].asString();
    o.seed = inv.seed ? *inv.seed : 0;
    o.classes = listOf(inv.params["classes"]);
    o.arms = listOf(inv.params["arms"]);
    for (const auto& s : listOf(inv.params["sizes"])) {
        if (s != "2" && s != "8") return usage("fault sizes are 2 and 8 bars, not '" + s + "'");
        o.sizes.push_back(s == "2" ? 2 : 8);
    }
    std::string mapping = orch::frozenCritiqueMappingText();
    if (inv.params["mapping"].isString()) {
        auto t = readText(inv.params["mapping"].asString(), 1024u * 1024u);
        if (!t.ok()) return R::fail("studio.io.mapping", "cannot read the mapping file: " + t.error().message);
        mapping.clear();
        for (char c : t.value())
            if (c != '\r') mapping += c;
    }
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return R(snap.error());
    auto r = orch::runCounterfactual(snap->envelope.score, mapping, o);
    if (!r.ok()) {
        const std::string& code = r.error().code;
        if (code == "counterfactual.mapping_changed") return R::fail("studio.validation.mapping_changed", r.error().message);
        if (code == "counterfactual.mapping_invalid") return R::fail("studio.validation.mapping_invalid", r.error().message);
        return usage(r.error().message);  // unknown class, size or arm
    }
    return r;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

CatalogInfo counterfactualCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"J({"type": "object", "additionalProperties": false, "properties": {
        "classes": {"type": "string", "minLength": 1, "maxLength": 512, "description": "comma-separated fault classes (default all six)"},
        "sizes": {"type": "string", "minLength": 1, "maxLength": 16, "description": "comma-separated sizes in bars: 2, 8 (default both)"},
        "arms": {"type": "string", "minLength": 1, "maxLength": 512, "description": "comma-separated arms: critic@0.10, critic@0.15, critic@0.25, guard, diagnose, mock (default all)"},
        "song_id": {"type": "string", "minLength": 1, "maxLength": 256, "description": "the song id recorded in labels and the result (default song)"},
        "mapping": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "a mapping table file; refused unless its sha256 equals the frozen table's"},
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "the branch whose head is planted, default main"},
        "args": {"type": "array", "maxItems": 0, "items": {"type": "string"}, "description": "no positional words"}}})J");
    c.output = schemaOf(R"J({"type": "object", "required": ["schema", "outcome", "song", "seed", "fault_list_version", "mapping_sha256", "pairs", "summaries", "cost_usd", "basis"],
        "properties": {"schema": {"type": "string", "enum": ["mg.critique.counterfactual/1"]},
        "outcome": {"type": "string", "enum": ["scored", "incomplete"]}, "song": {"type": "string"}, "seed": {"type": "integer"},
        "song_bars": {"type": "integer"}, "fault_list_version": {"type": "integer"}, "mapping_sha256": {"type": "string"},
        "classes": {"type": "array", "items": {"type": "string"}}, "sizes": {"type": "array", "items": {"type": "integer"}}, "arms": {"type": "array", "items": {"type": "string"}},
        "pairs": {"type": "array", "items": {"type": "object"}}, "summaries": {"type": "array", "items": {"type": "object"}},
        "cost_usd": {"type": "number"}, "basis": {"type": "string"}}})J");
    c.outcomes = {"scored", "incomplete"};
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "critique", "counterfactual", "--input", "{song}", "--classes", "wrong_class", "--json"}, 2,
                   "an unknown fault class is studio.usage.critique_counterfactual"},
                  {{"studio", "critique", "counterfactual", "--json"}, 2, "no song is studio.usage.critique_counterfactual"}};
    return c;
}

}  // namespace

void addCritiqueCounterfactualCommand(Registry& r) {
    CommandRow row{"critique counterfactual",
                   "plant frozen critique faults (6 classes x 2 sizes) in the song and score whether each arm (critic at 0.10/0.15/0.25, "
                   "guard facts, diagnosis, mock) mentions the fault at its place, persists after the fix, against a random-locator "
                   "baseline; outcome scored | incomplete",
                   nullptr, false, {0, 1, 2, 3, 4, 5}, cmdCritiqueCounterfactual};
    row.catalog = counterfactualCatalog();
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
