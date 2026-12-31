// MG-668 (R6-007): `studio adherence --plan PLAN [--brief BRIEF.json] (--score FILE | --input FILE | --project DIR)`
// (studio family mg.studio.cli/1). Per-field adherence of the plan to the brief and of the song to the plan, the
// notes-only realised key beside the labelled shipped estimate, and chord fit per track, from the one mg_core builder
// (midigenesis/analysis/brief_adherence.h) that the MCP tool evaluate.adherence also uses. Verdicts go in
// result.outcome (pass | fail, exit 0). Offline, read-only, writes nothing. Contract:
// docs/lab/engineering/rounds/round6/contracts/adherence.md. Qt-free.
// MG-1055: --findings adds "findings" (midigenesis.findings/1): with --brief the MG-1054 checks of the brief targets
// (key, tempo, metre, sections), then the inspector checks (hanging notes not estimable here: no import report);
// without the flag the result is unchanged.
// MG-2632: --baseline adds `baseline`, the omitted-target baseline (analysis::adherenceBaselineJson); without it the
// result is unchanged.
// MG-3375: --segments adds each part of each note under its own chord (chord_fit.segments), the share by count beside the
// one by time, for each part that is no chord tone its class and why (MG-3380), and `text` (one line per track, printed when --json is not given); without it the result is unchanged.
#include <optional>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/chord_fit_span.h"
#include "midigenesis/analysis/findings.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/shell/inspector.h"

namespace mg::studio {

namespace {

constexpr std::size_t kMaxBriefFileBytes = 1024u * 1024u;

struct InputFile {
    std::string text;
    Json identity;  // {file: last path component, sha256}
};

Result<InputFile> readInput(const std::string& path, std::size_t maxBytes, const char* what) {
    auto t = readText(path, maxBytes + 1);
    if (!t.ok()) return Result<InputFile>::fail(std::string("studio.io.") + what, std::string("cannot read the ") + what + " file: " + t.error().message);
    if (t.value().size() > maxBytes)
        return Result<InputFile>::fail(std::string("studio.io.") + what, std::string("the ") + what + " file is larger than " +
                                                                             std::to_string(maxBytes / 1024u) + " KiB");
    InputFile f;
    f.text = t.value();
    f.identity = Json::object();
    f.identity["file"] = pathToUtf8(pathFromUtf8(path).filename());  // never a directory
    f.identity["sha256"] = sha256Hex(f.text);
    return f;
}

Result<Json> cmdAdherence(Invocation& inv) {
    const Json& planParam = inv.params["plan"];
    if (!planParam.isString() || planParam.asString().empty())
        return Result<Json>::fail("studio.usage.plan", "name the plan: studio adherence --plan PLAN.mgl [--brief BRIEF.json] --score SONG");
    auto planFile = readInput(planParam.asString(), analysis::kMaxBriefMglBytes, "plan");
    if (!planFile.ok()) return Result<Json>(planFile.error());
    auto plan = analysis::instrumentPlanFromMgl(planFile->text);
    if (!plan.ok())
        return Result<Json>::fail("studio.validation.plan", "[" + plan.error().code + "] " + plan.error().message);

    std::optional<analysis::AdherenceTargets> brief;
    Json inputs = Json::object();
    inputs["plan"] = planFile->identity;
    const Json& briefParam = inv.params["brief"];
    if (briefParam.isString()) {
        auto briefFile = readInput(briefParam.asString(), kMaxBriefFileBytes, "brief");
        if (!briefFile.ok()) return Result<Json>(briefFile.error());
        auto t = analysis::adherenceTargetsFromText(briefFile->text);
        if (!t.ok()) return Result<Json>::fail("studio.parse.brief", "[" + t.error().code + "] " + t.error().message);
        brief = t.value();
        inputs["brief"] = briefFile->identity;
    }

    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<Json>(snap.error());
    auto report = analysis::adherenceInstrumentJson(brief ? &*brief : nullptr, plan.value(), snap->envelope.score);
    if (!report.ok()) return Result<Json>::fail("studio.validation.plan", "[" + report.error().code + "] " + report.error().message);
    Json j = std::move(report).take();
    // MG-2632: --baseline adds the omitted-target baseline, computed from the report fields only.
    if (inv.params["baseline"].asBool()) j["baseline"] = analysis::adherenceBaselineJson(j);
    if (!inv.params["segments"].asBool() && j["chord_fit"].isObject()) {
        // MG-2303, MG-2592: the group, section and chord-beat rows are shown when they are asked for (--segments); a report
        // without the option keeps its bytes.
        auto& fit = j.mutObject().at("chord_fit").mutObject();
        fit.erase("groups");
        fit.erase("sections");
        if (auto t = fit.find("tracks"); t != fit.end())
            for (auto& row : t->second.mutArray())
                for (const char* key : {"chord_beat_chord_tones", "chord_beat_changes", "chord_beat_reason"}) row.mutObject().erase(key);
    }
    if (inv.params["segments"].asBool()) {
        analysis::addChordFitSegments(j, snap->envelope.score);
        j["text"] = analysis::chordFitSegmentsText(j);
    }
    j["inputs"] = std::move(inputs);
    if (inv.params["findings"].asBool()) {
        std::vector<analysis::Finding> all;
        if (brief) {
            analysis::FindingRequest q;
            q.key = brief->key;
            q.tempo = brief->tempo;
            q.metre = brief->metre;
            if (brief->sections) {
                int total = 0;
                for (const auto& s : *brief->sections) {
                    analysis::FindingSection fs;
                    fs.label = s.label;
                    fs.bars = s.bars;
                    q.sections.push_back(std::move(fs));
                    total += s.bars;
                }
                q.lengthBars = total;
            } else {
                q.lengthBars = brief->lengthBars;
            }
            all = analysis::actualEventFindings(q, snap->envelope.score);
        }
        for (auto& f : shell::inspectorFindings(snap->envelope.score, nullptr)) all.push_back(std::move(f));
        j["findings"] = analysis::findingsJson(all);
    }
    return j;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

CatalogInfo adherenceCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"js({"type": "object", "additionalProperties": false, "required": ["plan"], "properties": {
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is checked (--project)"},
        "brief": {"type": "string", "minLength": 1, "maxLength": 4096,
                  "description": "brief JSON file: a midigenesis.r6.brief_targets.v1 sidecar or a midigenesis.brief/1 object"},
        "findings": {"type": "boolean", "description": "MG-1055: add located findings (midigenesis.findings/1)"},
        "baseline": {"type": "boolean", "description": "MG-2632: add the omitted-target baseline (defaults 120 BPM, 4/4, C major; passes on default-valued targets counted apart)"},
        "segments": {"type": "boolean", "description": "MG-3375: list each part of each note under its own chord, with the share of chord tones by count and by time, and why a note is not a chord tone (MG-3380), and the chord-beat, section and melody and voicing rows (MG-2592, MG-2303)"},
        "plan": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the song's MGL plan (.mgl or MGL .json)"}}})js");
    c.output = schemaOf(R"js({"type": "object", "required": ["schema", "interpretation", "outcome", "failed_fields", "score_vs_plan",
        "realised_key", "shipped", "declared_key", "chord_fit", "inputs", "note"], "properties": {
        "schema": {"type": "string", "enum": ["midigenesis.adherence_instrument/1"]},
        "interpretation": {"type": "string"},
        "outcome": {"type": "string", "enum": ["pass", "fail"]},
        "failed_fields": {"type": "array", "items": {"type": "string"}},
        "plan_vs_brief": {"type": "object", "description": "tempo, metre, key, length, sections: {given, requested, actual, pass, margin, unit, tolerance, stated_in_text?}"},
        "brief_source": {"type": "string"},
        "brief_reading": {"type": "integer", "minimum": 1, "maximum": 3, "description": "MG-4254: the reading of the brief's prompt (absent without a prompt)"},
        "score_vs_plan": {"type": "object",
            "description": "each field {given, requested, actual, pass (bool or null), margin (actual - requested, or null), unit, tolerance}"},
        "realised_key": {"type": "object", "description": "evidence notes_only, key, confidence, rule"},
        "shipped": {"type": "object", "description": "evidence notes_and_final_chord, key, confidence, label shipped"},
        "declared_key": {"type": "string"},
        "chord_fit": {"type": "object", "description": "threshold, threshold_status uncalibrated, in_outcome false, tracks (with --segments, MG-2592: each also chord_beat_chord_tones, chord_beat_changes, chord_beat_reason), with --segments sections (MG-2592: [{section, first_bar, last_bar, key, key_source, tracks [{track, in_scale_time}]}] in each section key), and groups (MG-2303: melody and voicing {chord_tone_time, tracks, reason}); with --segments (MG-3375) each track also has track_index and span_chord_tone_count, and segments [{track, track_index, note, pitch, start, end, ticks, chord {symbol, start} or null, chord_tone true, false or null}] lists each part of each note; a part with chord_tone false also has class (suspension, passing, neighbour, appoggiatura or unexplained), reason, flag (flagged for unexplained, else advisory) and, where it resolves, resolves_to {pitch, start}, and each track non_chord (how many parts per class) and flagged, both null when no chord sounds under it (MG-3380)"},
        "pickup": {"type": "object", "description": "MG-2724, only for a plan with PICKUP: requested {length, ticks}, realised_ticks, downbeat_tick (0 for a song without a pickup bar), first_note_tick, margin_ticks (downbeat - first note), sounds_before_downbeat; ticks in the song's PPQ; fails nothing"},
        "inputs": {"type": "object", "description": "plan and brief: {file, sha256}"},
        "findings": {"type": "object", "description": "with --findings: midigenesis.findings/1 {schema, counts, findings}"},
        "baseline": {"type": "object", "description": "with --baseline (MG-2632): defaults, fields [{part, field, requested, default, target_is_default, pass}], attainment {given, passed, given_beyond_default, passed_beyond_default}"},
        "text": {"type": "string", "description": "with --segments: the outcome and one line per track, printed when --json is not given"},
        "note": {"type": "string"}}})js");
    c.outcomes = {"pass", "fail"};
    c.sideEffect = "read";  // reads the plan, brief and song; writes nothing
    c.examples = {{{"studio", "adherence", "--plan", "{song}", "--score", "{song}", "--json"}, 0,
                   "per-field adherence of a song realised from its own plan (outcome pass)"},
                  {{"studio", "adherence", "--plan", "{song}", "--score", "{song}", "--baseline", "--json"}, 0,
                   "MG-2632: the same report with the omitted-target baseline (passes on default tempo, metre and key counted apart)"},
                  {{"studio", "adherence", "--plan", "{song}", "--score", "{song}", "--segments", "--json"}, 0,
                   "MG-3375: each part of each note under its own chord, and the share of chord tones by count beside the one by time"},
                  {{"studio", "adherence", "--score", "{song}", "--json"}, 2, "without --plan the command is refused with studio.usage.params"}};
    return c;
}

}  // namespace

void addAdherenceCommand(Registry& r) {
    CommandRow row{"adherence", "per-field adherence: plan vs brief and song vs plan, notes-only key, chord fit (--plan FILE [--brief FILE] --score FILE)",
                   nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdAdherence};
    row.catalog = adherenceCatalog();
    row.printsText = true;  // only a run with --segments sets result.text
    r.add(std::move(row));
}

}  // namespace mg::studio
