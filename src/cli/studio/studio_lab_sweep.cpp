// MG-3362: studio lab sweep, does each control of the composition wizard make the music busier, and move nothing else? (contract
// specs/3362-mg-3362-full-review-group-draft-05b/contracts/lab-sweep.md). Offline; writes only --out.
#include <algorithm>
#include <filesystem>

#include "studio_core.h"

#include "midigenesis/core/fs.h"
#include "midigenesis/orchestration/control_sweep.h"

namespace mg::studio {
namespace {

using R = Result<Json>;

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

std::string str(const Invocation& inv, const char* key) { return inv.params[key].isString() ? inv.params[key].asString() : std::string(); }

R cmdLabSweep(Invocation& inv) {
    const std::string id = str(inv, "control");
    std::vector<orch::SweepControl> controls;
    std::string known;
    for (const auto& c : orch::shippedSweepControls()) {
        if (id.empty() || c.id == id) controls.push_back(c);
        known += (known.empty() ? "" : ", ") + c.id;
    }
    if (controls.empty()) return R::fail("studio.usage.control", "--control must be one of " + known + (id == "creativity" ? "; creativity is not swept: it acts as steps" : ""));

    const auto count = [&](const char* key, int standard) { return inv.params[key].isInt() ? static_cast<int>(inv.params[key].asInt()) : standard; };
    const int settings = count("settings", 5), seeds = count("seeds", 8);
    if (settings < 3 || settings > 21) return R::fail("studio.usage.settings", "--settings must be from 3 to 21");
    if (seeds < 1 || seeds > 100) return R::fail("studio.usage.seeds", "--seeds must be from 1 to 100");
    auto design = orch::sweepDesign(settings, seeds);
    if (const std::string list = str(inv, "presets"); !list.empty()) {
        design.presets.clear();
        for (std::size_t at = 0; at <= list.size();) {
            const std::size_t end = std::min(list.find(',', at), list.size());
            const std::string preset = list.substr(at, end - at);
            if (!gen::findPreset(preset)) return R::fail("studio.usage.preset", "there is no preset called '" + preset + "'");
            if (std::find(design.presets.begin(), design.presets.end(), preset) != design.presets.end())
                return R::fail("studio.usage.preset", "the preset '" + preset + "' is given twice");
            design.presets.push_back(preset);
            at = end + 1;
        }
    }
    const std::string out = str(inv, "out");
    if (!out.empty()) {  // before the songs are made
        std::error_code ec;
        if (std::filesystem::exists(pathFromUtf8(out), ec)) return R::fail("studio.usage.out", "the file " + out + " already exists; nothing was made or changed");
        if (auto place = inv.checkOutputPlace(out); !place.ok()) return R(place.error());
    }

    const auto report = orch::sweepControls(controls, design);
    Json result = orch::toJson(report);
    if (!out.empty())
        if (auto written = inv.writeOutput(out, result.dump() + "\n", "json"); !written.ok()) return R(written.error());
    if (report.pass()) return result;
    std::string why;
    for (const auto& c : report.controls) {
        if (c.verdict == "responsive") continue;
        why += (why.empty() ? "" : "; ") + c.id + " is " + c.verdict;
        for (std::size_t i = 0; i < c.namedPresets.size(); ++i) why += (i ? ", " : " in ") + c.namedPresets[i];
    }
    inv.errorResult = std::move(result);
    return R::fail("studio.validation.sweep", why);
}

}  // namespace

void addLabSweepCommand(Registry& r) {
    CommandRow row{"lab sweep",
                   "experimental research command: set each control of the composition wizard to several values, make songs for several presets and seeds, and "
                   "say whether a higher setting makes the music busier (notes per bar) and moves nothing else; exit 5 when a control does not",
                   nullptr, false, {0, 1, 2, 3, 5, 7}, cmdLabSweep};
    CatalogInfo& c = row.catalog;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "control": {"type": "string", "minLength": 1, "maxLength": 64, "description": "complexity or energy (default both)"},
        "settings": {"type": "integer", "description": "how many settings from 0 to 1, 3 to 21 (default 5)"},
        "seeds": {"type": "integer", "description": "how many seeds from 20261203 on, 1 to 100 (default 8)"},
        "presets": {"type": "string", "minLength": 1, "maxLength": 1000, "description": "genre presets separated by commas (default techno,synthwave,jazz)"},
        "out": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "also write the report to this new file"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "design", "target", "controls", "not_swept", "pass", "text"], "properties": {
        "schema": {"type": "string", "enum": ["mg.lab.sweep/1"]},
        "design": {"type": "object", "description": "settings, seeds, presets"},
        "target": {"type": "string", "enum": ["notes_per_bar"]},
        "controls": {"type": "array", "items": {"type": "object", "description": "id, verdict (off_target, undetermined, inert, reversed, weak, responsive), named_presets, presets (verdict, cells, available_cells, median_rho), cells (notes_per_bar and loudness per setting, rho) and moved (field, preset, seed, settings)"}},
        "not_swept": {"type": "array", "items": {"type": "object", "description": "id, reason"}},
        "pass": {"type": "boolean"},
        "text": {"type": "string", "description": "one line per control and per preset"}}})json");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "lab", "sweep", "--control", "loudness", "--json"}, 2, "an unknown control is a usage error"}};
    row.songOptional = true;
    row.printsText = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
