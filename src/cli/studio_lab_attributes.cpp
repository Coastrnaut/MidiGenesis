// MG-923 (Round 7 G4): `studio lab attributes --brief SIDECAR --score F.mid --mode e56|e57|e63 [--plan P]
// [--prompt-id ID]` (studio family mg.studio.cli/1). Stated, realised and met per brief attribute, key_met, tempo and
// metre pass, from the one adherence document `studio adherence` prints (analysis::adherenceInstrumentJson on the same
// song) and the core ports of corpus.key_met and the e56/e57/e63 verdict rules (midigenesis/analysis/brief_adherence.h,
// labAttributeVerdicts). The brief is an R6-220 attribute sidecar (with --prompt-id when it holds several prompts), one
// attribute row, or a midigenesis.r6.brief_targets.v1 document. Without --plan the e57/e63 neutral plan is used; e56
// needs --plan (its tempo and metre verdicts are plan vs brief). Offline, read-only, writes nothing. Contract:
// specs/923-mg-923-studio-lab-attributes/contracts/lab-attributes-cli.md. Qt-free.
#include <optional>
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"

namespace mg::studio {

namespace {

using R = Result<Json>;
constexpr std::size_t kMaxBriefBytes = 1024u * 1024u;

struct InputFile {
    std::string text;
    Json identity;
};

Result<InputFile> readInput(const std::string& path, std::size_t maxBytes, const char* what) {
    auto t = readText(path, maxBytes + 1);
    if (!t.ok()) return Result<InputFile>::fail(std::string("studio.io.") + what, std::string("cannot read the ") + what + " file");
    if (t.value().size() > maxBytes)
        return Result<InputFile>::fail(std::string("studio.io.") + what, std::string("the ") + what + " file is too large");
    InputFile f;
    f.text = t.value();
    f.identity = Json::object();
    f.identity["file"] = pathToUtf8(pathFromUtf8(path).filename());
    f.identity["sha256"] = sha256Hex(f.text);
    return f;
}

// The attribute row named by the brief file (and --prompt-id).
R attributeRow(const Json& doc, const Json& promptId, const std::string& stem) {
    if (!doc.isObject()) return R::fail("studio.validation.lab.brief", "the brief must be a JSON object");
    if (doc["prompts"].isArray()) {
        const auto& prompts = doc["prompts"].asArray();
        if (!promptId.isString()) {
            if (prompts.size() == 1) return prompts[0];
            return R::fail("studio.usage.prompt_id", "the sidecar holds several prompts: give --prompt-id ID");
        }
        for (const auto& p : prompts)
            if (p["id"].isString() && p["id"].asString() == promptId.asString()) return p;
        return R::fail("studio.validation.lab.prompt_id", "the sidecar has no prompt '" + promptId.asString() + "'");
    }
    if (doc["schema"].isString() && doc["schema"].asString() == "midigenesis.r6.brief_targets.v1") {
        const std::string id = doc["brief_id"].isString() ? doc["brief_id"].asString() : stem;
        return analysis::attributesFromBriefTargets(doc, id);
    }
    if (doc.contains("key_tonic") && doc.contains("tempo") && doc.contains("metre")) return doc;
    return R::fail("studio.validation.lab.brief",
                   "the brief is neither an R6-220 attribute sidecar or row nor a midigenesis.r6.brief_targets.v1 document");
}

R cmdLabAttributes(Invocation& inv) {
    const std::string mode = inv.params["mode"].isString() ? inv.params["mode"].asString() : std::string();
    analysis::AttributeRule rule;
    if (mode == "e56") rule = analysis::AttributeRule::E56;
    else if (mode == "e57") rule = analysis::AttributeRule::E57;
    else if (mode == "e63") rule = analysis::AttributeRule::E63;
    else return R::fail("studio.usage.mode", "give --mode e56|e57|e63 (the verdict rule of the entry)");
    if (inv.inputPath.empty()) return R::fail("studio.usage.score", "name the realised song: --score SONG.mid");
    const Json& briefParam = inv.params["brief"];
    if (!briefParam.isString() || briefParam.asString().empty()) return R::fail("studio.usage.brief", "give --brief SIDECAR.json");
    auto briefFile = readInput(briefParam.asString(), kMaxBriefBytes, "brief");
    if (!briefFile) return briefFile.error();
    auto doc = Json::parse(briefFile->text);
    if (!doc) return R::fail("studio.parse.brief", "the brief file is not valid JSON");
    auto row = attributeRow(doc.value(), inv.params["prompt_id"], pathToUtf8(pathFromUtf8(briefParam.asString()).stem()));
    if (!row) return row.error();

    Json inputs = Json::object();
    inputs["brief"] = briefFile->identity;
    std::string planText = analysis::kLabNeutralPlan;
    const Json& planParam = inv.params["plan"];
    if (planParam.isString() && !planParam.asString().empty()) {
        auto pf = readInput(planParam.asString(), analysis::kMaxBriefMglBytes, "plan");
        if (!pf) return pf.error();
        planText = pf->text;
        inputs["plan"] = pf->identity;
    } else if (rule == analysis::AttributeRule::E56) {
        return R::fail("studio.usage.plan", "--mode e56 judges tempo and metre plan against brief: give --plan PLAN.mgl");
    } else {
        inputs["plan"] = "neutral";
    }
    auto plan = analysis::instrumentPlanFromMgl(planText);
    if (!plan) return R::fail("studio.validation.plan", "[" + plan.error().code + "] " + plan.error().message);
    std::optional<analysis::AdherenceTargets> targets;
    if (rule == analysis::AttributeRule::E56) {
        auto t = analysis::adherenceTargetsFromText(analysis::briefTargetsFromAttributes(row.value()).dump());
        if (!t) return R::fail("studio.parse.brief", "the row's brief targets are refused as studio adherence refuses them: [" + t.error().code + "] " + t.error().message);
        targets = t.value();
    }
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap) return snap.error();
    auto adherence = analysis::adherenceInstrumentJson(targets ? &*targets : nullptr, plan.value(), snap->envelope.score);
    if (!adherence) return R::fail("studio.validation.plan", "[" + adherence.error().code + "] " + adherence.error().message);
    auto verdicts = analysis::labAttributeVerdicts(rule, row.value(), adherence.value());
    if (!verdicts) return R::fail("studio.validation." + verdicts.error().code, verdicts.error().message);
    Json j = std::move(verdicts).take();
    j["prompt_id"] = row.value()["id"];
    inputs["score"] = pathToUtf8(pathFromUtf8(inv.inputPath).filename());
    j["inputs"] = inputs;
    return j;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();
}

CatalogInfo labAttributesCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is judged (--project)"},
        "brief": {"type": "string", "minLength": 1, "maxLength": 4096,
                  "description": "R6-220 attribute sidecar (prompts list) or row, or a midigenesis.r6.brief_targets.v1 document"},
        "prompt_id": {"type": "string", "minLength": 1, "maxLength": 64, "description": "the sidecar prompt to judge (needed when it holds several)"},
        "plan": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the song's MGL plan; required by e56, default the neutral plan"},
        "mode": {"type": "string", "minLength": 1, "maxLength": 16, "description": "verdict rule of the entry: e56, e57 or e63 (checked by the command)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "rule", "attributes", "key_met", "tempo_pass", "metre_pass", "share",
        "all_met", "realised", "prompt_id", "inputs"], "properties": {
        "schema": {"type": "string", "enum": ["mg.lab_attributes/1"]},
        "rule": {"type": "string", "enum": ["e56", "e57", "e63"]},
        "attributes": {"type": "array", "items": {"type": "object", "required": ["name", "stated", "realised", "met"]}},
        "key_met": {"type": ["boolean", "null"], "description": "corpus.key_met of the notes-only realised key"},
        "tempo_pass": {"type": ["boolean", "null"]}, "metre_pass": {"type": ["boolean", "null"]},
        "share": {"type": ["number", "null"], "description": "met share of the stated attributes (e57 share, e63 score)"},
        "all_met": {"type": "boolean", "description": "every stated attribute met (e56 passes)"},
        "realised": {"type": "object", "description": "notes-only key, score tempo and metre"},
        "declared": {"type": "array", "description": "e56 only: verdicts with the declared key"},
        "declared_key_met": {"type": ["boolean", "null"]},
        "prompt_id": {"type": ["string", "null"]},
        "inputs": {"type": "object", "description": "brief and plan {file, sha256} (plan neutral when not given), score file name"}}})js");
    c.sideEffect = "read";
    c.baseRevision = "none";
    c.examples = {{{"studio", "lab", "attributes", "--score", "{song}", "--json"}, 2, "without --brief and --mode the command is refused"}};
    return c;
}

}  // namespace

void addLabAttributesCommand(Registry& r) {
    CommandRow row{"lab attributes",
                   "experimental research command: brief attribute verdicts (stated, realised, met), key_met, tempo and metre pass of a realised song (--brief F --score SONG --mode e56|e57|e63)",
                   nullptr, false, {0, 1, 2, 3, 4, 5}, cmdLabAttributes};
    row.catalog = labAttributesCatalog();
    row.songOptional = true;
    r.add(std::move(row));
}

}  // namespace mg::studio
