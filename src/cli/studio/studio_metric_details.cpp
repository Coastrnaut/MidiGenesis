// `studio metrics details <metric-id> [--track NAME] --input SONG` (MG-2997): the read-only details of one of four metrics
// (analysis::metricDetails, mg.metric.details/1): the tracks, roles and chord events of harmony.chord_tone_duration, the
// repeated blocks and the 256-bar cap of form.repeated_block_coverage, the signed part pairs, selected track and bar span
// of texture.onset_alignment_excess, and the sampled span of groove.complementary_coverage. raw and value are always the
// metric's own (`analyze --all`). Without --json the command prints the details as text lines. Exit codes: 0 ok, 2 usage
// (analysis.details.unknown_metric, analysis.details.track, studio.usage.metric_id), 1 internal (analysis.details.parity,
// a guard never expected to fire). Nothing is written; no provider, no network. Qt-free.
// Contract: specs/2997-mg-2997-cap-evaluation-metrics-metric-details-eng/contracts/metrics-details.md.
#include <cstdio>
#include <optional>
#include <string>

#include "studio_core.h"

#include "midigenesis/analysis/metric_details.h"

namespace mg::studio {

namespace {

std::string num(double v, const char* format = "%.3f") {
    char buf[48];
    std::snprintf(buf, sizeof buf, format, v);
    return buf;
}

std::string names(const Json& list) {
    std::string s;
    if (list.isArray())
        for (const auto& n : list.asArray()) s += (s.empty() ? "" : ", ") + n.asString();
    return s.empty() ? "none" : s;
}

// The text lines a person reads without --json.
std::string detailsText(const Json& d) {
    const std::string id = d["metric"].asString();
    std::string t = id + ": ";
    if (d["raw"].isNull()) t += "unknown (" + d["unknown_reason"].asString() + ")\n";
    else t += "raw " + num(d["raw"].asDouble(), "%.4f") + ", value " + num(d["value"].asDouble(), "%.4f") + "\n";
    if (id == "harmony.chord_tone_duration") {
        const Json& s = d["chord_source"];
        if (s["kind"].asString() == "none") t += "chord source: none\n";
        else
            t += "song chord events: " + std::to_string(s["count"].asInt()) + " (first " + s["first"].asString() + ", last " + s["last"].asString() + ", " +
                 std::to_string(s["span_bars"].asInt()) + " bars)\n";
        for (const auto& tr : d["tracks"].asArray())
            t += "  " + tr["name"].asString() + " (" + tr["role"].asString() + "): overlap " + std::to_string(tr["overlap_ticks"].asInt()) +
                 " ticks, chord tones " + num(100.0 * tr["chord_tone_share"].asDouble(), "%.1f") + "%\n";
    } else if (id == "form.repeated_block_coverage") {
        for (const auto& b : d["blocks"].asArray()) {
            const auto len = b["length_bars"].asInt();
            const auto a = b["statement_start_bar"].asInt(), r = b["repeat_start_bar"].asInt();
            t += "  bars " + std::to_string(a) + "-" + std::to_string(a + len - 1) + " repeat at " + std::to_string(r) + "-" + std::to_string(r + len - 1) +
                 " (lag " + std::to_string(b["lag_bars"].asInt()) + "): statement " + names(b["tracks_statement"]) + "; repeat " + names(b["tracks_repeat"]) + "\n";
        }
        t += "covered " + std::to_string(d["covered_bars"].asInt()) + " of " + std::to_string(d["nonempty_bars"].asInt()) + " non-empty bars\n";
        const auto compared = d["compared_bars"].asInt();
        if (d["cap_reached"].asBool()) t += "cap reached: only bars 1-" + std::to_string(compared) + " were compared\n";
        else if (compared > 0) t += "compared bars 1-" + std::to_string(compared) + "\n";
    } else if (id == "texture.onset_alignment_excess") {
        const Json& span = d["span"];
        if (span.isArray() && span.size() == 2) t += "span: bars 1-" + std::to_string(span.asArray()[1].asInt()) + "\n";
        if (d["track"].isString())
            t += "track: " + d["track"].asString() + ", mean " + (d["track_mean"].isNull() ? std::string("none (no pair led by it)") : num(d["track_mean"].asDouble(), "%+.4f")) + "\n";
        for (const auto& p : d["pairs"].asArray())
            t += "  " + p["lead"].asString() + " -> " + p["other"].asString() + ": excess " + num(p["excess"].asDouble(), "%+.4f") + " (share " +
                 num(p["share"].asDouble(), "%.4f") + ", reference " + num(p["reference"].asDouble(), "%.4f") + ")\n";
    } else {
        const auto full = d["full_bars"].asInt();
        if (d["sampled_bars"].isNull()) t += "sampled nothing (fewer than two parts) of " + std::to_string(full) + " bars\n";
        else
            t += "sampled " + std::to_string(d["sampled_bars"].asInt()) + " of " + std::to_string(full) + " bars" +
                 (d["coverage_share"].isNull() ? std::string() : ", " + num(100.0 * d["coverage_share"].asDouble(), "%.1f") + "%") + " (" +
                 std::to_string(d["sampled_slots"].asInt()) + " grid slots)\n";
    }
    return t;
}

Result<Json> cmdMetricDetails(Invocation& inv) {
    const Json& args = inv.params["args"];
    std::string id;
    if (inv.params["id"].isString()) id = inv.params["id"].asString();
    const std::size_t words = args.isArray() ? args.size() : 0;
    if (words > 1 || (words == 1 && !id.empty()))
        return Result<Json>::fail("studio.usage.metric_id", "give exactly one metric id: studio metrics details <metric-id> --input SONG");
    if (words == 1 && args.asArray()[0].isString()) id = args.asArray()[0].asString();
    if (id.empty()) return Result<Json>::fail("studio.usage.metric_id", "give one metric id: studio metrics details <metric-id> --input SONG");
    std::optional<std::string> track;
    if (inv.params["track"].isString()) track = inv.params["track"].asString();
    auto snap = inv.service.snapshot(inv.branch());
    if (!snap.ok()) return Result<Json>(snap.error());
    auto d = analysis::metricDetails(snap->envelope.score, id, track);
    if (!d.ok()) return d;
    Json j = std::move(d).take();
    j["text"] = detailsText(j);
    return j;
}

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

CatalogInfo metricDetailsCatalog() {
    CatalogInfo c;
    c.params = schemaOf(R"json({"type": "object", "additionalProperties": false, "properties": {
        "args": {"type": "array", "minItems": 1, "maxItems": 1, "items": {"type": "string", "minLength": 1, "maxLength": 256},
                 "description": "the metric id (positional word): harmony.chord_tone_duration, form.repeated_block_coverage, texture.onset_alignment_excess or groove.complementary_coverage"},
        "id": {"type": "string", "minLength": 1, "maxLength": 256, "description": "the metric id, request form"},
        "track": {"type": "string", "minLength": 1, "maxLength": 256,
                  "description": "texture.onset_alignment_excess only: keep the pairs this track leads and give their mean (--track NAME)"},
        "branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch whose head is read (--project)"}}})json");
    c.output = schemaOf(R"json({"type": "object", "required": ["schema", "metric", "text"], "description":
        "mg.metric.details/1: raw and value equal the metric's value in analyze --all (null when unknown), unknown_reason the metric's own reason or null; these three, track, track_mean, sampled_bars, sampled_slots and coverage_share can be null and are not declared; harmony: tracks, chord_source; form: blocks, covered_bars, nonempty_bars, compared_bars, song_bars, cap_reached, compared; alignment: pairs, span, track, track_mean; grid: sampled_bars, sampled_slots, full_bars, coverage_share; text: the lines printed without --json",
        "properties": {
        "schema": {"type": "string", "enum": ["mg.metric.details/1"]},
        "metric": {"type": "string"},
        "tracks": {"type": "array", "items": {"type": "object", "description": "name, role, overlap_ticks, chord_tone_ticks, chord_tone_share"}},
        "chord_source": {"type": "object", "required": ["kind"], "properties": {"kind": {"type": "string", "enum": ["song chord events", "none"]}}},
        "blocks": {"type": "array", "items": {"type": "object", "description": "statement_start_bar, repeat_start_bar, length_bars, lag_bars, tracks_statement, tracks_repeat"}},
        "covered_bars": {"type": "integer"}, "nonempty_bars": {"type": "integer"}, "compared_bars": {"type": "integer"}, "song_bars": {"type": "integer"},
        "cap_reached": {"type": "boolean"}, "compared": {"type": "array", "items": {"type": "integer"}},
        "pairs": {"type": "array", "items": {"type": "object", "description": "lead, other, excess (signed), share, reference"}},
        "span": {"type": "array", "items": {"type": "integer"}},
        "full_bars": {"type": "integer"},
        "text": {"type": "string"}}})json");
    c.sideEffect = "read";  // reads the song; writes nothing
    c.examples = {{{"studio", "metrics", "details", "harmony.chord_tone_duration", "--input", "{song}", "--json"}, 0,
                   "the tracks, roles and chord events harmony.chord_tone_duration rests on, with the metric's own raw and value"},
                  {{"studio", "metrics", "details", "groove.complementary_coverage", "--input", "{song}", "--json"}, 0,
                   "how many bars and grid slots groove.complementary_coverage sampled, against the song's bars"},
                  {{"studio", "metrics", "details", "no.such_metric", "--input", "{song}", "--json"}, 2,
                   "an id without details is refused with analysis.details.unknown_metric, listing the four ids"},
                  {{"studio", "metrics", "details", "texture.onset_alignment_excess", "--track", "NoSuchTrack", "--input", "{song}", "--json"}, 2,
                   "a track name that is not in the song is refused with analysis.details.track, listing the track names"}};
    return c;
}

}  // namespace

void addMetricDetailsCommand(Registry& r) {
    CommandRow row{"metrics details", "the details of one metric: inputs, blocks, signed pairs or sampled span (<metric-id> [--track NAME] --input SONG)",
                   nullptr, false, {0, 1, 2, 3, 4, 5}, cmdMetricDetails};
    row.catalog = metricDetailsCatalog();
    row.printsText = true;
    row.valueOptions = {"track"};
    r.add(std::move(row));
}

}  // namespace mg::studio
