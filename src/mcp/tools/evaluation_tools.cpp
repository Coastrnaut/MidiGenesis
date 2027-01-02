// MG-192 evaluation tools (contract: specs/192-mg-192-evaluation-tools/contracts/evaluation-tools.md).
// Read-only evaluation of an opened project or candidate: the hard gate, the symbolic metric vector (registry descriptors,
// confidence, unknown flags, style interpretation against the MG-273 calibrated band or the MG-261 advisory table), localized
// diagnoses (MG-272), metric-by-metric comparison with an optional dominance relation on stated objectives (MG-276, MG-274), and
// sensitivity sweeps (MG-273). Measuring tools first validate the score and refuse a structurally invalid one; every measuring
// result carries a fixed assessment record stating that no aesthetic judgement is made. Unknown metric values are reported
// without a value (never as zero). Nothing in the session changes. Toolservice layer: no Qt, no I/O.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/analysis/brief_adherence.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/chord_fit_span.h"
#include "midigenesis/analysis/evaluation_view.h"
#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/playing_report.h"
#include "midigenesis/analysis/ranking.h"
#include "midigenesis/analysis/registry_report.h"
#include "midigenesis/arrange/motif_lane.h"
#include "midigenesis/core/lanes.h"
#include "midigenesis/core/text.h"
#include "midigenesis/core/validate.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/workspace/service.h"
#include "../music_context.h"
#include "tool_support.h"

namespace mg::mcp {

namespace {

using namespace support;

constexpr const char* kStatement =
    "Metric values are estimates of measurable properties with stated confidence; they are not judgements of musical quality.";
constexpr std::size_t kMaxDiagnostics = 200;
constexpr std::size_t kMaxRows = 200;
constexpr std::size_t kMaxNoteIds = 64;

Json assessment() {
    Json a = Json::object();
    a["aesthetic_judgement"] = Json(false);
    a["statement"] = Json(kStatement);
    return a;
}

Json assessmentSchema() {
    return parse(R"({"type":"object","required":["aesthetic_judgement","statement"],"properties":{
      "aesthetic_judgement":{"type":"boolean","enum":[false]},"statement":{"type":"string"}}})");
}

Json finite(double v) { return Json(std::isfinite(v) ? v : 0.0); }

// FR-006: a score with structural validation errors is refused before any figure is computed.
std::optional<ToolOutcome> invalidScore(const Composition& c) {
    const auto d = validateComposition(c);
    if (!hasErrors(d)) return std::nullopt;
    std::string msg;
    int shown = 0;
    for (const auto& x : d) {
        if (x.severity != Severity::Error) continue;
        if (shown++ == 3) break;
        msg += (msg.empty() ? "" : "; ") + x.code + " (" + x.message + ")";
    }
    return fail("mcp.evaluate.invalid_score", clip("the score is structurally invalid and is not measured: " + msg));
}

// Resolves the target; `candidateKey` names the argument holding the candidate id (default candidate_id).
Result<Target> targetOf(const Json& a, ToolContext& ctx, const char* candidateKey = "candidate_id") {
    Json t = Json::object();
    t["session_id"] = a["session_id"];
    t["project_id"] = a["project_id"];
    if (a.contains(candidateKey)) t["candidate_id"] = a[candidateKey];
    return resolveTarget(t, ctx);
}

bool symbolic(const analysis::MetricSpec* s) { return s && s->family != "audio"; }

const analysis::CalibrationProfile* calibration() {
    static const std::optional<analysis::CalibrationProfile> p = [] () -> std::optional<analysis::CalibrationProfile> {
        auto r = analysis::calibrateMetrics(analysis::richCalibrationSet());  // MG-1888 richer set
        if (!r.ok()) return std::nullopt;
        return r.value();
    }();
    return p ? &*p : nullptr;
}

// MG-1888 follow-up (research condition 1): every output that reads the calibrated bands names the set they came from.
// The bands are fitted partly on generated fixed-rule variants, so they are synthetic and never human-referenced; they
// are also not the MG-661 style-bands.md bands. The original set, syntheticCalibrationSet(), is unchanged.
Json calibrationSetJson() {
    static const Json j = [] {
        const auto pieces = static_cast<std::int64_t>(analysis::syntheticCalibrationSet().size());
        const auto variants = static_cast<std::int64_t>(analysis::richCalibrationSet().size()) - pieces;
        Json o = Json::object();
        o["version"] = Json(analysis::kRichCalibrationSetVersion);
        o["pieces"] = Json(pieces);
        o["variants"] = Json(variants);
        o["description"] = Json(std::to_string(pieces) + " synthetic pieces + " + std::to_string(variants) +
                                " fixed-rule variants; synthetic, not human-referenced; not the MG-661 style-bands.md bands");
        o["human_referenced"] = Json(false);
        return o;
    }();
    return j;
}

Json calibrationSetSchema() {
    return parse(R"({"type":"object","required":["version","pieces","variants","description","human_referenced"],"properties":{
      "version":{"type":"string"},"pieces":{"type":"integer","minimum":0},"variants":{"type":"integer","minimum":0},
      "description":{"type":"string"},"human_referenced":{"type":"boolean","enum":[false]}}})");
}

bool knownStyle(const std::string& style) {
    const auto names = analysis::styleNames();
    if (std::find(names.begin(), names.end(), style) != names.end()) return true;
    const auto* p = calibration();
    return p && std::find(p->styles.begin(), p->styles.end(), style) != p->styles.end();
}

Json targetSchema(bool withCandidate = true) {
    Json s = objectSchema({{"session_id", parse(kSessionIdSchema)}, {"project_id", parse(kProjectIdSchema)}}, {"session_id", "project_id"});
    if (withCandidate) s["properties"]["candidate_id"] = parse(kCandidateIdSchema);
    return s;
}

Json idsSchema() {
    Json s = Json::object();
    s["type"] = Json("array");
    s["minItems"] = Json(1);
    s["maxItems"] = Json(64);
    s["items"] = stringSchema(1, 64, "registered metric id (see metrics.catalog)", "^[a-z][a-z0-9_.]{0,63}$");
    return s;
}

std::optional<ToolOutcome> checkIds(const Json& a) {
    if (!a.contains("ids")) return std::nullopt;
    const auto& ids = a["ids"].asArray();
    for (std::size_t i = 0; i < ids.size(); ++i)
        if (!symbolic(analysis::findMetricSpec(ids[i].asString())))
            return fail("mcp.evaluate.unknown_metric", "'" + ids[i].asString() + "' is not a registered symbolic metric", "/ids/" + std::to_string(i));
    return std::nullopt;
}

bool selected(const Json& a, const std::string& id) {
    if (!a.contains("ids")) return true;
    for (const auto& x : a["ids"].asArray())
        if (x.asString() == id) return true;
    return false;
}

// MG-627: a calibrated band whose calibration values have no spread (10th and 90th percentiles equal) collapses to
// width <= 2 x the calibration margin (e.g. 0..0.02, 0.98..1, 0.48..0.52); such bands are degenerate and the fit is
// read from the advisory range instead. MG-1888: the rule is analysis::degenerateBand and the fit analysis::styleFit.
using analysis::degenerateBand;

// MG-627 metric scope: track (by name, first match) and a region (section label or 1-based score bars, as score.notes).
struct MetricScope {
    bool whole = true;
    std::string track, section;
    std::int64_t trackIndex = -1, fromBar = -1, toBar = -1, notes = 0;
};

// `c` is t.shown(); the track may be named as in the song or as it was shown.
Result<MetricScope> scopeOf(const Json& a, const Target& t, const Composition& c, Composition& scoped) {
    MetricScope sc;
    const bool hasTrack = a.contains("track"), hasSection = a.contains("section"), hasBars = a.contains("from_bar") || a.contains("to_bar");
    if (hasSection && hasBars) return Error{"mcp.evaluate.scope", "give either section or from_bar/to_bar, not both"};
    if (hasTrack) {
        // MG-3580 with MG-3551: a name is first mapped to the shown song's name; "id:<n>" is used as it is. A name only
        // one track has resolves; a shared name is refused, never the first match.
        const std::string asked = a["track"].asString();
        const auto lane = findLane(c, asked.rfind("id:", 0) == 0 ? asked : t.shownTrack(asked));
        if (!lane.ok() && lane.error().code == "lane.ambiguous") return Error{"mcp.evaluate.ambiguous_track", lane.error().message};
        if (!lane.ok()) return Error{"mcp.evaluate.unknown_track", "the score has no track '" + asked + "'; see score.summary"};
        sc.trackIndex = static_cast<std::int64_t>(lane.value());
        sc.track = c.tracks[lane.value()].name;
    }
    Tick t0 = std::numeric_limits<Tick>::min(), t1 = std::numeric_limits<Tick>::max();
    if (hasSection) {
        sc.section = a["section"].asString();
        const Section* found = nullptr;
        for (const auto& s : c.sections)
            if (s.label == sc.section) { found = &s; break; }
        if (!found) return Error{"mcp.evaluate.unknown_section", "the score has no section '" + sc.section + "'; see score.sections"};
        t0 = c.timeMap.barToTick(found->startBar);
        t1 = c.timeMap.barToTick(found->startBar + found->bars);
        sc.fromBar = found->startBar + 1;
        sc.toBar = found->startBar + found->bars;
    } else if (hasBars) {
        sc.fromBar = a["from_bar"].asInt(1);
        sc.toBar = a.contains("to_bar") ? a["to_bar"].asInt() : c.totalBars();
        if (sc.fromBar > sc.toBar) return Error{"mcp.evaluate.scope", "from_bar must not exceed to_bar"};
        t0 = c.timeMap.barToTick(static_cast<int>(sc.fromBar - 1));
        t1 = c.timeMap.barToTick(static_cast<int>(sc.toBar));
    }
    sc.whole = !hasTrack && !hasSection && !hasBars;
    scoped = c;
    for (std::size_t i = 0; i < scoped.tracks.size(); ++i) {
        auto& notes = scoped.tracks[i].notes;
        if (sc.trackIndex >= 0 && static_cast<std::int64_t>(i) != sc.trackIndex) { notes.clear(); continue; }
        notes.erase(std::remove_if(notes.begin(), notes.end(), [&](const Note& n) { return n.start < t0 || n.start >= t1; }), notes.end());
        sc.notes += static_cast<std::int64_t>(notes.size());
    }
    return sc;
}

Json scopeJson(const MetricScope& sc) {
    Json s = Json::object();
    s["whole_song"] = Json(sc.whole);
    s["track"] = Json(clip(sc.track, 64));
    s["track_index"] = Json(sc.trackIndex);
    s["section"] = Json(clip(sc.section, 64));
    s["from_bar"] = Json(sc.fromBar);
    s["to_bar"] = Json(sc.toBar);
    s["notes"] = Json(sc.notes);
    return s;
}

std::string severityName(Severity s) { return s == Severity::Error ? "error" : s == Severity::Warning ? "warning" : "info"; }

// ---------------- evaluate.gate ----------------

// MG-3848 (specs/3848-mg-3848-gate-accepts-draft-branch-candidate): the target is either a workspace-session project
// (optionally a candidate) or a branch of the bound song workspace; never both. A branch is gated against the head of
// main for locked material. The gate only reads: passing it promotes nothing; only the person approves in the studio.
constexpr const char* kPromotionNote = "not promoted: only the person can approve this candidate in the studio";

ToolOutcome gate(const Json& a, ToolContext& ctx) {
    const bool byBranch = a.contains("branch");
    if (byBranch && (a.contains("session_id") || a.contains("project_id") || a.contains("candidate_id")))
        return fail("mcp.evaluate.target", "give either branch, or session_id and project_id (with an optional candidate_id), not both");
    if (!byBranch && (!a.contains("session_id") || !a.contains("project_id")))
        return fail("mcp.evaluate.target", "give either branch, or session_id and project_id (with an optional candidate_id)");
    analysis::GateConfig cfg;
    for (const auto& r : a["required_roles"].isArray() ? a["required_roles"].asArray() : JsonArray{}) cfg.requiredRoles.push_back(roleFromName(r.asString()).value());
    if (a.contains("exact_bars")) cfg.exactBars = static_cast<int>(a["exact_bars"].asInt());
    cfg.enforceInstrumentRanges = a["enforce_ranges"].asBool(true);
    const Composition* reference = nullptr;
    std::optional<ws::Snapshot> branchSnap, mainSnap;
    Result<Target> t = Target{};
    if (byBranch) {
        if (!ctx.songWorkspace) return errorOutcome("mcp.song.unavailable: no song workspace is bound to this server");
        auto snap = ctx.songWorkspace->snapshot(a["branch"].asString());
        if (!snap.ok()) return fail(snap.error());
        branchSnap = std::move(snap).take();
        if (branchSnap->branch.kind != ws::BranchKind::Main) {
            auto main = ctx.songWorkspace->snapshot("main");
            if (!main.ok()) return fail(main.error());
            mainSnap = std::move(main).take();
            cfg.lockReference = &mainSnap->envelope.score;
        }
    } else {
        t = targetOf(a, ctx);
        if (!t.ok()) return fail(t.error());
        if (t.value().candidate) {
            Session* s = ctx.workspace->session(a["session_id"].asString());
            reference = &s->open.at(a["project_id"].asString()).project.score;
            cfg.lockReference = reference;
        }
    }
    const Composition& score = byBranch ? branchSnap->envelope.score : t.value().project->score;
    const ai::SentTrackNames names(score);
    const auto g = analysis::hardGate(score, cfg);
    std::int64_t errors = 0, warnings = 0;
    JsonArray d;
    for (const auto& x : g.diagnostics) {
        errors += x.severity == Severity::Error ? 1 : 0;
        warnings += x.severity == Severity::Warning ? 1 : 0;
        if (d.size() >= kMaxDiagnostics) continue;
        Json e = Json::object();
        e["severity"] = Json(severityName(x.severity));
        e["code"] = Json(x.code);
        e["message"] = Json(clip(text::oneLine(x.message)));
        e["track_id"] = Json(static_cast<std::int64_t>(x.trackId));
        // MG-618: the track's name and 0-based position in the score's track list (the order of score.summary).
        std::string trackName;
        std::int64_t trackIndex = -1;
        if (x.trackId != 0)
            for (std::size_t i = 0; i < score.tracks.size(); ++i)
                if (score.tracks[i].id == x.trackId) {
                    trackName = names.at(i);
                    trackIndex = static_cast<std::int64_t>(i);
                    break;
                }
        e["track"] = Json(clip(trackName));
        e["track_index"] = Json(trackIndex);
        e["note_id"] = Json(static_cast<std::int64_t>(x.noteId));
        e["tick"] = Json(static_cast<std::int64_t>(x.tick));
        d.push_back(std::move(e));
    }
    Json r = Json::object();
    r["revision"] = Json(byBranch ? branchSnap->token.str() : t.value().revision);
    r["passed"] = Json(g.passed);
    r["range_check_version"] = Json(static_cast<std::int64_t>(g.rangeCheckVersion));  // MG-4139
    r["errors"] = Json(errors);
    r["warnings"] = Json(warnings);
    r["truncated"] = Json(g.diagnostics.size() > kMaxDiagnostics);
    r["diagnostics"] = Json(std::move(d));
    r["lock_reference"] = Json(byBranch ? "main" : reference ? "project" : "none");
    if (byBranch) {  // MG-3848
        r["branch"] = Json(branchSnap->branch.name);
        r["promoted"] = Json(false);
        r["promotion"] = Json(kPromotionNote);
    }
    return ok(std::move(r));
}

// ---------------- evaluate.metrics ----------------

// MG-3056: the fields of analysis::playingReportToJson.
Json playingSchema() {
    return parse(R"({"type":"object","required":["about","tracks","left_out","bounds"],"properties":{
      "about":{"type":"string"},
      "tracks":{"type":"array","items":{"type":"object","required":["track","role","notes","sounding","pedal_held","shortened","rest"],"properties":{
        "track":{"type":"string"},"role":{"type":"string"},"notes":{"type":"integer","minimum":0},
        "sounding":{"type":"number"},"pedal_held":{"type":"number"},"shortened":{"type":"number"},"rest":{"type":"number"},
        "rests":{"type":"integer","minimum":0},"shortened_notes":{"type":"integer","minimum":0},"longest_rest_beats":{"type":"number"},
        "pedal_presses":{"type":"integer","minimum":0},"pedal_share":{"type":"number"},
        "gate":{"type":"object","required":["lowest","middle","highest"],"properties":{"lowest":{"type":"number"},"middle":{"type":"number"},"highest":{"type":"number"}}},
        "short_gates":{"type":"integer","minimum":0},"overlaps":{"type":"integer","minimum":0},"same_pitch_overlaps":{"type":"integer","minimum":0}}}},
      "left_out":{"type":"array","items":{"type":"string"}},
      "bounds":{"type":"object","required":["kind"],"properties":{"rest_from_beats":{"type":"number"},"short_rest_from_beats":{"type":"number"},
        "pedal_down_from":{"type":"integer"},"short_gate_below":{"type":"number"},"tied_gate":{"type":"number"},
        "together_within_quarters":{"type":"number"},"kind":{"type":"string"}}}}})");
}

ToolOutcome metrics(const Json& a, ToolContext& ctx) {
    auto t = targetOf(a, ctx);
    if (!t.ok()) return fail(t.error());
    if (auto e = checkIds(a)) return *e;
    const std::string style = a["style"].asString("");
    if (!style.empty() && !knownStyle(style))
        return fail("mcp.evaluate.unknown_style", "unknown style '" + style + "'; see metrics.styles for valid names", "/style");
    const bool detail = a["calibration_detail"].asBool(false);  // MG-2417
    if (detail && style.empty())
        return fail("mcp.evaluate.calibration_needs_style", "calibration_detail needs a style: the distribution is the style's", "/calibration_detail");
    const Composition& c = t.value().shown();
    if (auto e = invalidScore(c)) return *e;
    Composition scoped;
    auto scope = scopeOf(a, t.value(), c, scoped);  // MG-627
    if (!scope.ok()) {
        const std::string& code = scope.error().code;
        return fail(code, scope.error().message, code == "mcp.evaluate.unknown_track" ? "/track" : code == "mcp.evaluate.unknown_section" ? "/section" : "");
    }
    const bool compact = a["compact"].asBool(false);
    const std::string family = a["family"].asString("");
    std::vector<analysis::MetricValue> sel;
    for (auto& v : analysis::computeSymbolicMetrics(scoped)) {
        const auto* spec = analysis::findMetricSpec(v.id);
        if (!family.empty() && (!spec || spec->family != family)) continue;
        if (!selected(a, v.id)) continue;
        sel.push_back(std::move(v));
    }
    std::int64_t known = 0;
    double conf = 0.0;
    for (const auto& v : sel)
        if (!v.unknown) { ++known; conf += v.confidence; }
    const Page pg = pageOf(a, 50);
    const auto [first, last] = pageRange(pg, sel.size());
    const auto* profile = style.empty() ? nullptr : calibration();
    JsonArray items;
    for (std::size_t i = first; i < last; ++i) {
        const auto& v = sel[i];
        const auto* spec = analysis::findMetricSpec(v.id);
        Json e = Json::object();
        e["id"] = Json(v.id);
        // MG-627: compact output keeps id, value, confidence, unknown and the style fit; it omits the descriptors and prose
        // (and the advisory range when a style gives the fit).
        if (!compact) {
            e["family"] = Json(spec ? spec->family : std::string());
            e["kind"] = Json(spec ? analysis::kindName(spec->kind) : std::string());
            e["version"] = Json(spec ? spec->version : 1);
        }
        if (!v.unknown && std::isfinite(v.value)) e["value"] = Json(v.value);
        if (!compact && std::isfinite(v.raw)) e["raw"] = Json(v.raw);
        if (!compact) e["units"] = Json(clip(v.units, 64));
        e["confidence"] = finite(v.confidence);
        e["unknown"] = Json(v.unknown);
        if (!compact) {
            e["explanation"] = Json(clip(v.explanation));
            e["direction"] = Json(spec ? clip(spec->direction) : std::string());
        }
        if (!compact || style.empty()) {
            e["advisory_low"] = Json(spec ? spec->targetLow : 0.0);
            e["advisory_high"] = Json(spec ? spec->targetHigh : 1.0);
        }
        if (!style.empty()) {
            const analysis::TargetDistribution* td = profile ? analysis::findTarget(*profile, style, v.id) : nullptr;
            if (td && td->sufficient) {
                const auto sf = analysis::styleFit(v, *profile, style);  // MG-627: degenerate bands fall back to the advisory range
                const bool degenerate = sf.degenerate;
                e["fit"] = Json(analysis::targetFitName(sf.fit));
                e["fit_source"] = Json(degenerate ? "advisory" : "calibrated");
                e["band_low"] = Json(td->low);
                e["band_high"] = Json(td->high);
                e["band_degenerate"] = Json(degenerate);
            } else {
                e["fit"] = Json(analysis::targetFitName(analysis::interpretMetric(v, style)));
                e["fit_source"] = Json("advisory");
            }
            if (detail) {  // MG-2417: the style's calibration distribution of this metric, copied from the profile
                Json d = Json::object();
                d["sufficient"] = Json(td && td->sufficient);
                d["known"] = Json(static_cast<std::int64_t>(td ? td->known : 0));
                d["total"] = Json(static_cast<std::int64_t>(td ? td->total : 0));
                if (td && td->sufficient) {
                    d["min"] = Json(td->min);
                    d["q10"] = Json(td->q10);
                    d["q25"] = Json(td->q25);
                    d["q50"] = Json(td->q50);
                    d["q75"] = Json(td->q75);
                    d["q90"] = Json(td->q90);
                    d["max"] = Json(td->max);
                    d["band_low"] = Json(td->low);
                    d["band_high"] = Json(td->high);
                    d["band_degenerate"] = Json(degenerateBand(*td));
                    d["held_out_coverage"] = td->heldOutCoverage ? Json(*td->heldOutCoverage) : Json();
                }
                e["calibration_distribution"] = std::move(d);
            }
        }
        items.push_back(std::move(e));
    }
    Json r = pageResult(pg, sel.size(), std::move(items));
    r["revision"] = Json(t.value().revision);
    Json s = Json::object();
    s["known"] = Json(known);
    s["unknown"] = Json(static_cast<std::int64_t>(sel.size()) - known);
    s["mean_confidence"] = Json(known > 0 ? conf / static_cast<double>(known) : 0.0);
    r["summary"] = std::move(s);
    r["scope"] = scopeJson(scope.value());
    r["compact"] = Json(compact);
    if (!style.empty()) r["calibration_set"] = calibrationSetJson();  // MG-1888: names the set behind the calibrated bands
    if (family.empty() && !a.contains("ids") && first == 0) {  // MG-3056: once, with the first page of the whole evaluation
        analysis::PlayingScope part;
        part.track = static_cast<int>(scope.value().trackIndex);
        if (scope.value().fromBar > 0) {
            part.from = c.timeMap.barToTick(static_cast<int>(scope.value().fromBar - 1));
            part.to = c.timeMap.barToTick(static_cast<int>(scope.value().toBar));
        }
        analysis::PlayingReport played = analysis::playingReport(c, part);
        for (auto& row : played.tracks) row.track = clip(row.track, 64);
        for (auto& name : played.leftOut) name = clip(name, 64);
        r["playing"] = analysis::playingReportToJson(played);
    }
    r["assessment"] = assessment();
    return ok(std::move(r));
}

// ---------------- metrics.styles (MG-627) ----------------

ToolOutcome styles(const Json&, ToolContext&) {
    std::set<std::string> names;
    for (const auto& n : analysis::styleNames()) names.insert(n);
    const auto* profile = calibration();
    if (profile)
        for (const auto& n : profile->styles) names.insert(n);
    JsonArray items;
    for (const auto& name : names) {
        std::int64_t calibrated = 0, degenerate = 0, advisory = 0;
        JsonArray degenerateIds;
        if (profile)
            for (const auto& td : profile->targets) {
                if (td.style != name || !td.sufficient || !symbolic(analysis::findMetricSpec(td.metricId))) continue;
                ++calibrated;
                if (degenerateBand(td)) {
                    ++degenerate;
                    degenerateIds.emplace_back(td.metricId);
                }
            }
        for (const auto& st : analysis::styleTargets())
            if (st.style == name) ++advisory;
        Json e = Json::object();
        e["name"] = Json(name);
        e["calibrated"] = Json(calibrated > 0);
        e["calibrated_metrics"] = Json(calibrated);
        e["degenerate_bands"] = Json(degenerate);
        e["degenerate_metric_ids"] = Json(std::move(degenerateIds));
        e["advisory_metrics"] = Json(advisory);
        items.push_back(std::move(e));
    }
    Json r = Json::object();
    r["styles"] = Json(std::move(items));
    r["schema_version"] = Json(analysis::kMetricSchemaVersion);
    r["calibration_set"] = calibrationSetJson();  // MG-1888
    r["note"] = Json("calibrated styles interpret metrics against bands from a synthetic calibration set (see calibration_set); degenerate bands (no spread "
                     "in the calibration values) are read against the advisory range; other styles use the advisory table only");
    return ok(std::move(r));
}

// ---------------- evaluate.diagnose ----------------

// MG-2502: the themes of the song, each checked or skipped with the reason.
Json motifCheckJson(const Composition& c) {
    const arrange::ThemeCheck check = arrange::buildThemeCheck(c);
    JsonArray entries;
    for (const auto& t : check.entries) {
        Json e = Json::object();
        e["id"] = Json(clip(t.id));
        e["stored"] = Json(t.stored);
        e["status"] = Json(t.checked ? "checked" : "skipped");
        if (!t.checked) e["skip_reason"] = Json(t.skipReason);
        e["occurrences"] = Json(static_cast<std::int64_t>(t.occurrences));
        e["known"] = Json(static_cast<std::int64_t>(t.known));
        if (!t.unknownByReason.empty()) {
            Json unknown = Json::object();
            for (const auto& [reason, count] : t.unknownByReason) unknown[reason] = Json(static_cast<std::int64_t>(count));
            e["unknown_by_reason"] = std::move(unknown);
        }
        e["derived"] = Json(t.derived);
        if (t.derived) {
            e["source"] = Json(clip(t.source));
            e["relation"] = Json(clip(t.relation));
        }
        if (!t.alsoMatches.empty()) {
            JsonArray also;
            for (const auto& id : t.alsoMatches) also.emplace_back(clip(id));
            e["also_matches"] = Json(std::move(also));
        }
        e["lineage"] = Json(clip(t.lineage));
        entries.push_back(std::move(e));
    }
    Json out = Json::object();
    out["entries"] = Json(std::move(entries));
    if (!check.note.empty()) out["note"] = Json(check.note);
    return out;
}

ToolOutcome diagnose(const Json& a, ToolContext& ctx) {
    auto t = targetOf(a, ctx);
    if (!t.ok()) return fail(t.error());
    const Composition& c = t.value().shown();
    if (auto e = invalidScore(c)) return *e;
    analysis::LocalizationOptions opt;
    if (a.contains("kinds")) {
        opt.kinds.clear();
        for (const auto& k : a["kinds"].asArray()) {
            const std::string s = k.asString();
            opt.kinds.push_back(s == "bar" ? analysis::SliceKind::Bar : s == "track" ? analysis::SliceKind::Track : analysis::SliceKind::Phrase);
        }
    }
    opt.flagThreshold = a["threshold"].asDouble(opt.flagThreshold);
    // MG-2363: an optional exemption of one region, 1-based inclusive bars or one section, never both.
    const bool exempting = a.contains("exempt");
    std::int64_t exFrom = 0, exTo = 0;
    std::string exSection;
    if (exempting) {
        const Json& x = a["exempt"];
        const bool hasSection = x.contains("section"), hasBars = x.contains("from_bar") || x.contains("to_bar");
        if (hasSection == hasBars) return fail("mcp.evaluate.exempt", "exempt needs either from_bar and to_bar or section, not both", "/exempt");
        if (hasSection) {
            exSection = x["section"].asString();
            const Section* found = nullptr;
            for (const auto& sec : c.sections)
                if (sec.label == exSection) { found = &sec; break; }
            if (!found) return fail("mcp.evaluate.exempt", "the score has no section '" + exSection + "'; see score.sections", "/exempt/section");
            exFrom = found->startBar + 1;
            exTo = found->startBar + found->bars;
        } else {
            if (!x.contains("from_bar") || !x.contains("to_bar")) return fail("mcp.evaluate.exempt", "exempt needs both from_bar and to_bar", "/exempt");
            exFrom = x["from_bar"].asInt();
            exTo = x["to_bar"].asInt();
            if (exFrom < 1 || exFrom > exTo) return fail("mcp.evaluate.exempt", "exempt needs 1 <= from_bar <= to_bar", "/exempt");
        }
    }
    auto loc = analysis::localizeMetric(c, a["metric"].asString(), opt);
    if (!loc.ok()) return errorOutcome(loc.error().code + ": " + loc.error().message, "/metric");
    const auto& L = loc.value();
    const std::size_t maxFlagged = static_cast<std::size_t>(a["max_flagged"].asInt(10));
    JsonArray fl;
    std::int64_t exempted = 0;
    for (std::size_t i = 0; i < L.flagged.size(); ++i) {
        const auto& f = L.flagged[i];
        const auto& s = L.slices[f.slice];
        if (exempting && s.startBar + 1 >= exFrom && s.endBar <= exTo) {  // wholly inside, in the printed bar numbers
            ++exempted;
            continue;
        }
        if (fl.size() >= maxFlagged) continue;
        Json e = Json::object();
        e["kind"] = Json(analysis::sliceKindName(s.kind));
        e["label"] = Json(clip(s.label, 128));
        e["start_bar"] = Json(s.startBar + 1);
        e["end_bar"] = Json(s.endBar);
        e["track"] = Json(s.track);
        // MG-627: the track's name; `track` is the 0-based index of score.summary (-1 for bar and phrase slices)
        e["track_name"] = Json(s.track >= 0 && static_cast<std::size_t>(s.track) < c.tracks.size() ? clip(c.tracks[static_cast<std::size_t>(s.track)].name) : std::string());
        if (!s.unknown && std::isfinite(s.value)) e["value"] = Json(s.value);
        e["deviation"] = finite(s.deviation);
        e["confidence"] = finite(f.confidence);
        e["suggestion"] = Json(clip(f.suggestion));
        JsonArray ids;
        for (std::size_t k = 0; k < s.noteIds.size() && k < kMaxNoteIds; ++k) ids.emplace_back(static_cast<std::int64_t>(s.noteIds[k]));
        e["note_ids"] = Json(std::move(ids));
        e["note_count"] = Json(static_cast<std::int64_t>(s.noteIds.size()));
        fl.push_back(std::move(e));
    }
    Json g = Json::object();
    if (!L.global.unknown && std::isfinite(L.global.value)) g["value"] = Json(L.global.value);
    g["confidence"] = finite(L.global.confidence);
    g["unknown"] = Json(L.global.unknown);
    Json typ = Json::object();
    if (L.typicalBar) typ["bar"] = Json(*L.typicalBar);
    if (L.typicalTrack) typ["track"] = Json(*L.typicalTrack);
    if (L.typicalPhrase) typ["phrase"] = Json(*L.typicalPhrase);
    Json r = Json::object();
    r["revision"] = Json(t.value().revision);
    r["metric"] = Json(L.metricId);
    r["global"] = std::move(g);
    r["typical"] = std::move(typ);
    r["slices"] = Json(static_cast<std::int64_t>(L.slices.size()));
    r["flagged_total"] = Json(static_cast<std::int64_t>(L.flagged.size()));
    r["flagged"] = Json(std::move(fl));
    if (exempting) {
        Json ex = Json::object();
        ex["from_bar"] = Json(exFrom);
        ex["to_bar"] = Json(exTo);
        ex["section"] = Json(clip(exSection));
        ex["count"] = Json(exempted);
        r["exempted"] = std::move(ex);
    }
    if (a["motif_check"].asBool()) r["motif_check"] = motifCheckJson(c);
    r["note"] = Json("suggestions are advisory and never applied");
    r["assessment"] = assessment();
    return ok(std::move(r));
}

// ---------------- evaluate.compare ----------------

const analysis::MetricValue* findValue(const std::vector<analysis::MetricValue>& v, const std::string& id) {
    for (const auto& m : v)
        if (m.id == id) return &m;
    return nullptr;
}

ToolOutcome compare(const Json& a, ToolContext& ctx) {
    auto ta = targetOf(a, ctx, "candidate_a");
    if (!ta.ok()) return fail(ta.error());
    auto tb = targetOf(a, ctx, "candidate_b");
    if (!tb.ok()) return fail(tb.error());
    if (auto e = checkIds(a)) return *e;
    std::vector<analysis::Objective> objectives;
    const JsonArray objs = a["objectives"].isArray() ? a["objectives"].asArray() : JsonArray{};
    for (std::size_t i = 0; i < objs.size(); ++i) {
        const Json& o = objs[i];
        const std::string path = "/objectives/" + std::to_string(i);
        analysis::Objective ob;
        ob.metricId = o["metric"].asString();
        if (!symbolic(analysis::findMetricSpec(ob.metricId)))
            return fail("mcp.evaluate.unknown_metric", "'" + ob.metricId + "' is not a registered symbolic metric", path + "/metric");
        const std::string sense = o["sense"].asString();
        ob.sense = sense == "more" ? analysis::ObjectiveSense::More : sense == "less" ? analysis::ObjectiveSense::Less : analysis::ObjectiveSense::Target;
        ob.weight = o["weight"].asDouble(1.0);
        ob.low = o["low"].asDouble(0.0);
        ob.high = o["high"].asDouble(1.0);
        if (ob.low > ob.high) return fail("mcp.evaluate.bad_objective", "low must not exceed high", path);
        objectives.push_back(ob);
    }
    if (auto e = invalidScore(ta.value().project->score)) return *e;
    if (auto e = invalidScore(tb.value().project->score)) return *e;
    const auto ma = analysis::computeSymbolicMetrics(ta.value().project->score);
    const auto mb = analysis::computeSymbolicMetrics(tb.value().project->score);
    JsonArray rows;
    std::size_t total = 0;
    for (const auto& d : analysis::candidateDifferences(ma, mb)) {
        if (!selected(a, d.metricId)) continue;
        ++total;
        if (rows.size() >= kMaxRows) continue;
        Json e = Json::object();
        e["metric"] = Json(d.metricId);
        if (d.a && std::isfinite(*d.a)) e["a"] = Json(*d.a);
        if (d.b && std::isfinite(*d.b)) e["b"] = Json(*d.b);
        if (d.delta && std::isfinite(*d.delta)) e["delta"] = Json(*d.delta);
        rows.push_back(std::move(e));
    }
    std::string relation = "none";
    JsonArray oj;
    if (!objectives.empty()) {
        std::vector<std::optional<double>> va, vb;
        for (const auto& ob : objectives) {
            va.push_back(analysis::objectiveValue(ob, findValue(ma, ob.metricId)));
            vb.push_back(analysis::objectiveValue(ob, findValue(mb, ob.metricId)));
            Json e = Json::object();
            e["metric"] = Json(ob.metricId);
            e["sense"] = Json(analysis::senseName(ob.sense));
            if (va.back()) e["a"] = Json(*va.back());
            if (vb.back()) e["b"] = Json(*vb.back());
            // MG-627: a/b are 0..1 satisfaction scores; a_value/b_value are the metric values they came from
            if (va.back()) e["a_score"] = Json(*va.back());
            if (vb.back()) e["b_score"] = Json(*vb.back());
            if (const auto* x = findValue(ma, ob.metricId); x && !x->unknown && std::isfinite(x->value)) e["a_value"] = Json(x->value);
            if (const auto* x = findValue(mb, ob.metricId); x && !x->unknown && std::isfinite(x->value)) e["b_value"] = Json(x->value);
            oj.push_back(std::move(e));
        }
        const auto pol = analysis::UnknownPolicy::Incomparable;
        const bool allKnown = std::all_of(va.begin(), va.end(), [](const auto& x) { return x.has_value(); }) &&
                              std::all_of(vb.begin(), vb.end(), [](const auto& x) { return x.has_value(); });
        relation = analysis::objectiveDominates(va, vb, pol)   ? "a_dominates"
                   : analysis::objectiveDominates(vb, va, pol) ? "b_dominates"
                   : (allKnown && va == vb)                    ? "equal"
                                                               : "incomparable";
    }
    Json r = Json::object();
    r["revision_a"] = Json(ta.value().revision);
    r["revision_b"] = Json(tb.value().revision);
    r["rows_total"] = Json(static_cast<std::int64_t>(total));
    r["rows"] = Json(std::move(rows));
    r["objectives"] = Json(std::move(oj));
    r["relation"] = Json(relation);
    r["note"] = Json("a dominance relation holds only for the stated objectives; it is not an overall ranking of the music");
    r["assessment"] = assessment();
    // MG-2630: one realisation per side; says so and names the seed-aware comparison.
    r["sample"] = analysis::comparisonSampleToJson(analysis::singleSampleStatement(2));
    return ok(std::move(r));
}

// ---------------- evaluate.uncertainty ----------------

ToolOutcome uncertainty(const Json& a, ToolContext& ctx) {
    auto t = targetOf(a, ctx);
    if (!t.ok()) return fail(t.error());
    if (auto e = checkIds(a)) return *e;
    const Composition& c = t.value().shown();
    if (auto e = invalidScore(c)) return *e;
    const std::string p = a["perturbation"].asString();
    const auto kind = p == "transpose" ? analysis::Perturbation::Transpose
                      : p == "tempo"   ? analysis::Perturbation::Tempo
                      : p == "velocity" ? analysis::Perturbation::Velocity
                                        : analysis::Perturbation::Thin;
    auto sweep = analysis::sensitivitySweep(c, kind, static_cast<int>(a["steps"].asInt(3)));
    if (!sweep.ok()) return fail(sweep.error());
    JsonArray rows;
    for (const auto& row : sweep.value().rows) {
        if (!selected(a, row.metricId)) continue;
        Json e = Json::object();
        e["metric"] = Json(row.metricId);
        JsonArray vals;
        for (std::size_t k = 0; k < row.values.size(); ++k) {
            Json sv = Json::object();
            sv["step"] = Json(static_cast<std::int64_t>(k));
            if (row.values[k] && std::isfinite(*row.values[k])) sv["value"] = Json(*row.values[k]);
            vals.push_back(std::move(sv));
        }
        e["values"] = Json(std::move(vals));
        e["max_abs_change"] = finite(row.maxAbsChange);
        e["classification"] = Json(row.classification);
        rows.push_back(std::move(e));
    }
    std::int64_t known = 0, unknown = 0;
    double sum = 0.0, mn = 1.0;
    for (const auto& v : analysis::computeSymbolicMetrics(c)) {
        if (!selected(a, v.id)) continue;
        if (v.unknown) { ++unknown; continue; }
        ++known;
        sum += v.confidence;
        mn = std::min(mn, v.confidence);
    }
    Json cf = Json::object();
    cf["known"] = Json(known);
    cf["unknown"] = Json(unknown);
    cf["mean_confidence"] = Json(known > 0 ? sum / static_cast<double>(known) : 0.0);
    cf["min_confidence"] = Json(known > 0 ? mn : 0.0);
    Json r = Json::object();
    r["revision"] = Json(t.value().revision);
    r["perturbation"] = Json(analysis::perturbationName(kind));
    r["steps"] = Json(sweep.value().steps);
    r["rows"] = Json(std::move(rows));
    r["confidence"] = std::move(cf);
    r["assessment"] = assessment();
    return ok(std::move(r));
}

// Research mismatch item 11a: the MG-084 prompt adherence and MG-271 structure adherence as a product route. The brief
// is a JSON object (midigenesis.brief/1 fields; a prompt text is compiled offline) or an MGL plan text; exactly one.
// MG-668 (R6-007): with `plan` (an MGL plan text) the result also carries `instrument`, the per-field adherence report
// (plan vs brief, score vs plan, notes-only realised key beside the labelled shipped estimate, chord fit per track); the
// brief is then optional (zero or one of `brief`/`mgl`). Without `plan` the output is unchanged.
ToolOutcome adherence(const Json& a, ToolContext& ctx) {
    const bool withPlan = a.contains("plan");
    if (a.contains("brief") && a.contains("mgl"))
        return fail("mcp.evaluate.brief", "give at most one brief: `brief` (fields) or `mgl` (an MGL plan text)");
    if (!withPlan && !a.contains("brief") && !a.contains("mgl"))
        return fail("mcp.evaluate.brief", "give exactly one brief: `brief` (fields) or `mgl` (an MGL plan text), or a `plan`");
    // MG-3375: the segments stand in `instrument`, which only a plan adds; leaving them out silently would mislead.
    const bool withSegments = a["segments"].isBool() && a["segments"].asBool();
    if (withSegments && !withPlan)
        return fail("mcp.evaluate.brief", "`segments` lists the chord fit in `instrument`, which needs a `plan` (the song's MGL plan)");
    auto t = targetOf(a, ctx);
    if (!t.ok()) return fail(t.error());
    const Composition& c = t.value().shown();
    if (auto bad = invalidScore(c)) return *bad;
    Json r = Json::object();
    r["revision"] = Json(t.value().revision);
    std::optional<analysis::AdherenceTargets> targets;
    if (a.contains("brief") || a.contains("mgl")) {
        auto brief = a.contains("brief") ? analysis::adherenceBriefFromJson(a["brief"]) : analysis::adherenceBriefFromMgl(a["mgl"].asString());
        if (!brief.ok()) return fail(brief.error());
        auto doc = analysis::briefAdherenceJson(brief.value(), c);
        if (!doc.ok()) return fail(doc.error());
        r["adherence"] = std::move(doc).take();
        targets = analysis::adherenceTargetsFromBrief(brief.value());
    }
    if (withPlan) {
        auto plan = analysis::instrumentPlanFromMgl(a["plan"].asString());
        if (!plan.ok()) return fail(plan.error());
        auto inst = analysis::adherenceInstrumentJson(targets ? &*targets : nullptr, plan.value(), c);
        if (!inst.ok()) return fail(inst.error());
        r["instrument"] = std::move(inst).take();
        // MG-2632: baseline adds the omitted-target baseline to the instrument report; absent, nothing changes.
        if (a["baseline"].isBool() && a["baseline"].asBool()) r["instrument"]["baseline"] = analysis::adherenceBaselineJson(r["instrument"]);
        if (withSegments) analysis::addChordFitSegments(r["instrument"], c);
    }
    r["assessment"] = assessment();
    return ok(std::move(r));
}

}  // namespace

void registerEvaluationTools(ToolRegistry& r) {
    const char* measuring = " Refuses a structurally invalid score. Values are estimates of measurable properties with confidence, "
                            "not judgements of musical quality; nothing is changed.";
    Json gin = targetSchema();
    Json roles = Json::object();
    roles["type"] = Json("array");
    roles["maxItems"] = Json(13);
    roles["items"] = music::roleSchema();
    gin["properties"]["required_roles"] = std::move(roles);
    gin["properties"]["exact_bars"] = intSchema(1, 100000, "required length in bars");
    gin["properties"]["enforce_ranges"] = parse(R"J({"type":"boolean","description":"check playable ranges of the default instruments (default true)"})J");
    // MG-3848: a branch of the bound song is the other way to name the target; session_id and project_id are then left out.
    gin["properties"]["branch"] = parse(R"J({"type":"string","minLength":1,"maxLength":128,"description":"a branch of the bound song (for example a candidate's draft branch); instead of session_id and project_id"})J");
    {
        JsonObject without = gin.asObject();
        without.erase("required");
        gin = Json(std::move(without));
    }
    addTool(r, "evaluate.gate", "Run the hard validation gate",
            "Runs the hard validation gate on an opened project or candidate: structural validity, optional required roles and exact "
            "length, playable ranges (optional), and for a candidate that its project's locked material is untouched. Reports pass or "
            "fail and every diagnostic with severity and location (at most 200). Range errors list every out-of-range note (32 per "
            "track, then a summary) and name the instrument range used (from the track's PROGRAM or the role default); track and "
            "track_index give the track's name and 0-based position as in score.summary. Instead of session_id and project_id, branch "
            "names a branch of the bound song (a candidate's draft branch): it is gated against the head of main for locked "
            "material, and the answer says it was not promoted (only the person approves in the studio). Read only; never "
            "refuses an invalid score.",
            std::move(gin),
            parse(R"({"type":"object","required":["revision","passed","range_check_version","errors","warnings","truncated","diagnostics","lock_reference"],"properties":{
              "revision":{"type":"string"},"passed":{"type":"boolean"},"range_check_version":{"type":"integer","minimum":1},"errors":{"type":"integer","minimum":0},"warnings":{"type":"integer","minimum":0},
              "truncated":{"type":"boolean"},"lock_reference":{"type":"string","enum":["project","none","main"]},
              "branch":{"type":"string"},"promoted":{"type":"boolean","enum":[false]},"promotion":{"type":"string"},
              "diagnostics":{"type":"array","items":{"type":"object","required":["severity","code","message","track_id","track","track_index","note_id","tick"],"properties":{
                "severity":{"type":"string","enum":["info","warning","error"]},"code":{"type":"string"},"message":{"type":"string"},
                "track_id":{"type":"integer"},"track":{"type":"string"},"track_index":{"type":"integer","minimum":-1},"note_id":{"type":"integer"},"tick":{"type":"integer"}}}}}})"),
            {"score.read"}, SideEffect::ReadOnly, gate);

    Json mschema = targetSchema();
    mschema["properties"]["family"] = stringSchema(1, 64, "metric family, e.g. pitch (see metrics.catalog)", "^[a-z][a-z0-9_.]{0,63}$");
    mschema["properties"]["ids"] = idsSchema();
    mschema["properties"]["style"] = stringSchema(1, 64, "style for interpretation (calibrated band when available, else advisory range)", "^[a-z][a-z0-9_]{0,63}$");
    mschema["properties"]["offset"] = offsetSchema();
    mschema["properties"]["limit"] = limitSchema(200, 50);
    // MG-627: scope and compact output
    mschema["properties"]["track"] = stringSchema(1, 64, "measure only this track (name as in score.summary, or id:<n> when names repeat)");
    mschema["properties"]["section"] = stringSchema(1, 64, "measure only notes starting in this section (label as in score.sections)");
    mschema["properties"]["from_bar"] = intSchema(1, 100000, "first bar of the measured region (1-based score bars as in score.notes)");
    mschema["properties"]["to_bar"] = intSchema(1, 100000, "last bar of the measured region (1-based, inclusive)");
    mschema["properties"]["compact"] = parse(R"J({"type":"boolean","description":"short items: id, value, confidence, unknown and the style fit only (default false)"})J");
    mschema["properties"]["calibration_detail"] = parse(R"J({"type":"boolean","description":"MG-2417, with a style: adds each item's calibration_distribution (synthetic set, see calibration_set): sufficient, known and total, and when sufficient min, q10..q90, max, the band, band_degenerate and held_out_coverage"})J");
    addTool(r, "evaluate.metrics", "Measure the metric vector",
            std::string("Returns the symbolic registered metrics of an opened project or candidate in registry order (paged; filter by "
                        "family or ids): value (omitted when unknown, never zero), raw value, units, confidence, explanation, what a higher "
                        "value means and the advisory range; with a style, whether the value lies below, within or above the calibrated "
                        "or advisory band (a degenerate calibrated band, band_degenerate, is read against the advisory range; see metrics.styles); "
                        "calibration_set names the synthetic set the calibrated bands come from (never human-referenced). "
                        "Optional scope: track (name, or id:<n> for a repeated name) and section or from_bar/to_bar measure only those notes (scope in the result). "
                        "compact keeps id, value, confidence, unknown and the fit (descriptors, prose and, with a style, the advisory range "
                        "are omitted).") + measuring,
            std::move(mschema),
            pageOutputSchema(parse(R"({"type":"object","required":["id","confidence","unknown"],"properties":{
              "band_degenerate":{"type":"boolean"},
              "id":{"type":"string"},"family":{"type":"string"},"kind":{"type":"string"},"version":{"type":"integer"},"value":{"type":"number"},"raw":{"type":"number"},
              "units":{"type":"string"},"confidence":{"type":"number"},"unknown":{"type":"boolean"},"explanation":{"type":"string"},"direction":{"type":"string"},
              "advisory_low":{"type":"number"},"advisory_high":{"type":"number"},"fit":{"type":"string","enum":["unknown","below","within","above"]},
              "fit_source":{"type":"string","enum":["calibrated","advisory"]},"band_low":{"type":"number"},"band_high":{"type":"number"},
              "calibration_distribution":{"type":"object","required":["sufficient","known","total"],"properties":{"sufficient":{"type":"boolean"},
                "known":{"type":"integer","minimum":0},"total":{"type":"integer","minimum":0},"band_degenerate":{"type":"boolean"}}}}})"),
                             {{"revision", parse(R"({"type":"string"})")},
                              {"summary", parse(R"({"type":"object","required":["known","unknown","mean_confidence"],"properties":{"known":{"type":"integer"},"unknown":{"type":"integer"},"mean_confidence":{"type":"number"}}})")},
                              {"scope", parse(R"({"type":"object","required":["whole_song","track","track_index","section","from_bar","to_bar","notes"],"properties":{
                                "whole_song":{"type":"boolean"},"track":{"type":"string"},"track_index":{"type":"integer","minimum":-1},"section":{"type":"string"},
                                "from_bar":{"type":"integer","minimum":-1},"to_bar":{"type":"integer","minimum":-1},"notes":{"type":"integer","minimum":0}}})")},
                              {"compact", parse(R"({"type":"boolean"})")},
                              {"calibration_set", calibrationSetSchema()},
                              {"playing", playingSchema()},
                              {"assessment", assessmentSchema()}}),
            {"score.read"}, SideEffect::ReadOnly, metrics);

    addTool(r, "metrics.styles", "List interpretation styles",
            "Lists every style evaluate.metrics accepts, sorted: whether it has calibrated bands, how many, how many are degenerate "
            "(no spread in the calibration values; read against the advisory range) and their metric ids, and how many advisory ranges "
            "it has, and calibration_set, the synthetic set the calibrated bands come from (never human-referenced). Styles change "
            "interpretation only, never values. Read only.",
            objectSchema({}, {}),
            parse(R"({"type":"object","required":["styles","schema_version","calibration_set","note"],"properties":{"schema_version":{"type":"string"},"note":{"type":"string"},
              "calibration_set":{"type":"object","required":["version","pieces","variants","description","human_referenced"],"properties":{
                "version":{"type":"string"},"pieces":{"type":"integer","minimum":0},"variants":{"type":"integer","minimum":0},
                "description":{"type":"string"},"human_referenced":{"type":"boolean","enum":[false]}}},
              "styles":{"type":"array","items":{"type":"object","required":["name","calibrated","calibrated_metrics","degenerate_bands","degenerate_metric_ids","advisory_metrics"],"properties":{
                "name":{"type":"string"},"calibrated":{"type":"boolean"},"calibrated_metrics":{"type":"integer","minimum":0},"degenerate_bands":{"type":"integer","minimum":0},
                "degenerate_metric_ids":{"type":"array","items":{"type":"string"}},"advisory_metrics":{"type":"integer","minimum":0}}}}}})"),
            {"catalog.read"}, SideEffect::ReadOnly, styles);

    Json din = targetSchema();
    din["properties"]["metric"] = stringSchema(1, 64, "symbolic metric id to localize", "^[a-z][a-z0-9_.]{0,63}$");
    Json kinds = Json::object();
    kinds["type"] = Json("array");
    kinds["minItems"] = Json(1);
    kinds["maxItems"] = Json(3);
    kinds["items"] = enumSchema({"bar", "track", "phrase"}, "slice kind");
    din["properties"]["kinds"] = std::move(kinds);
    din["properties"]["threshold"] = numberSchema(0.01, 1, "flag slices whose |deviation| from the typical value reaches this (default 0.15)");
    din["properties"]["max_flagged"] = intSchema(1, 50, "flagged slices returned (default 10)");
    din["properties"]["exempt"] = objectSchema({{"from_bar", intSchema(1, 100000, "first exempted bar, 1-based")},
                                                {"to_bar", intSchema(1, 100000, "last exempted bar, inclusive")},
                                                {"section", stringSchema(1, 64, "exempted section label as in score.sections")}},
                                               {});
    din["properties"]["motif_check"] = parse(R"js({"type":"boolean","description":"also list every theme (motif) of the song as checked or skipped with the reason, and the earlier theme it is derived from (default false)"})js");
    din["required"].push(Json("metric"));
    addTool(r, "evaluate.diagnose", "Localize a metric",
            std::string("Recomputes one symbolic metric on bar, part and phrase slices and returns the slices that deviate from the typical "
                        "value of their kind, ranked, with note ids (at most 64 per slice), confidence and an advisory suggestion that is "
                        "never applied. track is the 0-based index of score.summary (-1 for bar and phrase slices) and track_name its name. "
                        "exempt (bars or one section) leaves out flagged slices wholly inside that region; exempted then counts them "
                        "and flagged_total still counts every flagged slice.") + measuring,
            std::move(din),
            parse(R"({"type":"object","required":["revision","metric","global","typical","slices","flagged_total","flagged","assessment"],"properties":{
              "revision":{"type":"string"},"metric":{"type":"string"},"global":{"type":"object"},"typical":{"type":"object"},
              "slices":{"type":"integer"},"flagged_total":{"type":"integer"},
              "flagged":{"type":"array","items":{"type":"object","required":["kind","label","start_bar","end_bar","track","track_name","deviation","confidence","suggestion","note_ids","note_count"],"properties":{
                "kind":{"type":"string"},"label":{"type":"string"},"start_bar":{"type":"integer"},"end_bar":{"type":"integer"},"track":{"type":"integer"},"track_name":{"type":"string"},
                "value":{"type":"number"},"deviation":{"type":"number"},"confidence":{"type":"number"},"suggestion":{"type":"string"},
                "note_ids":{"type":"array","items":{"type":"integer"}},"note_count":{"type":"integer"}}}},
              "exempted":{"type":"object","required":["from_bar","to_bar","section","count"],"properties":{
                "from_bar":{"type":"integer"},"to_bar":{"type":"integer"},"section":{"type":"string"},"count":{"type":"integer","minimum":0}}},
              "motif_check":{"type":"object","required":["entries"],"properties":{"entries":{"type":"array","items":{"type":"object",
                "required":["id","stored","status","occurrences","known","derived","lineage"],"properties":{
                "id":{"type":"string"},"stored":{"type":"boolean"},"status":{"type":"string","enum":["checked","skipped"]},"skip_reason":{"type":"string"},
                "occurrences":{"type":"integer","minimum":0},"known":{"type":"integer","minimum":0},"unknown_by_reason":{"type":"object"},
                "derived":{"type":"boolean"},"source":{"type":"string"},"relation":{"type":"string"},"also_matches":{"type":"array","items":{"type":"string"}},
                "lineage":{"type":"string"}}}},"note":{"type":"string"}}},
              "assessment":{"type":"object","required":["aesthetic_judgement","statement"],"properties":{"aesthetic_judgement":{"type":"boolean"},"statement":{"type":"string"}}}}})"),
            {"score.read"}, SideEffect::ReadOnly, diagnose);

    Json objective = objectSchema({{"metric", stringSchema(1, 64, "symbolic metric id", "^[a-z][a-z0-9_.]{0,63}$")},
                                   {"sense", enumSchema({"more", "less", "target"}, "preference on the 0..1 scale")},
                                   {"low", numberSchema(0, 1, "target band low (target only, default 0)")},
                                   {"high", numberSchema(0, 1, "target band high (target only, default 1)")},
                                   {"weight", numberSchema(0, 100, "weight (default 1)")}},
                                  {"metric", "sense"});
    Json objectives = Json::object();
    objectives["type"] = Json("array");
    objectives["minItems"] = Json(1);
    objectives["maxItems"] = Json(16);
    objectives["items"] = std::move(objective);
    Json cin = targetSchema(false);
    cin["properties"]["candidate_a"] = parse(kCandidateIdSchema);
    cin["properties"]["candidate_b"] = parse(kCandidateIdSchema);
    cin["properties"]["ids"] = idsSchema();
    cin["properties"]["objectives"] = std::move(objectives);
    cin["required"].push(Json("candidate_b"));
    addTool(r, "evaluate.compare", "Compare two versions",
            std::string("Compares the symbolic metrics of version a (the project, or candidate_a) and candidate_b metric by metric (values, "
                        "delta, unknowns; sorted by size of difference; at most 200 rows) and, with objectives (more, less or a target "
                        "band), reports whether one version dominates the other on those objectives only. Objective a/b (and a_score/b_score) are 0..1 "
                        "satisfaction scores; a_value/b_value are the metric values.") + measuring,
            std::move(cin),
            parse(R"({"type":"object","required":["revision_a","revision_b","rows_total","rows","objectives","relation","assessment"],"properties":{
              "revision_a":{"type":"string"},"revision_b":{"type":"string"},"rows_total":{"type":"integer"},
              "rows":{"type":"array","items":{"type":"object","required":["metric"],"properties":{"metric":{"type":"string"},"a":{"type":"number"},"b":{"type":"number"},"delta":{"type":"number"}}}},
              "objectives":{"type":"array","items":{"type":"object","required":["metric","sense"],"properties":{"metric":{"type":"string"},"sense":{"type":"string"},"a":{"type":"number"},"b":{"type":"number"},
                "a_score":{"type":"number"},"b_score":{"type":"number"},"a_value":{"type":"number"},"b_value":{"type":"number"}}}},
              "relation":{"type":"string","enum":["none","a_dominates","b_dominates","equal","incomparable"]},
              "assessment":{"type":"object","required":["aesthetic_judgement","statement"],"properties":{"aesthetic_judgement":{"type":"boolean"},"statement":{"type":"string"}}},
              "sample":{"type":"object","required":["per_side","seed_spread","interval","note"],"properties":{"per_side":{"type":"array","items":{"type":"integer"}},
                "seed_spread":{"type":"boolean"},"interval":{"type":"boolean"},"note":{"type":"string"}}}}})"),
            {"score.read"}, SideEffect::ReadOnly, compare);

    Json uin = targetSchema();
    uin["properties"]["perturbation"] = enumSchema({"transpose", "tempo", "velocity", "thin"}, "perturbation applied to copies");
    uin["properties"]["steps"] = intSchema(1, 6, "perturbation steps (default 3)");
    uin["properties"]["ids"] = idsSchema();
    uin["required"].push(Json("perturbation"));
    addTool(r, "evaluate.uncertainty", "Measure metric sensitivity",
            std::string("Applies a perturbation (transposition, tempo, velocity or thinning) in 1..6 steps to copies and reports per "
                        "symbolic metric the value per step, the largest change and whether it is invariant, sensitive or unknown, with a "
                        "confidence summary.") + measuring,
            std::move(uin),
            parse(R"({"type":"object","required":["revision","perturbation","steps","rows","confidence","assessment"],"properties":{
              "revision":{"type":"string"},"perturbation":{"type":"string"},"steps":{"type":"integer"},
              "rows":{"type":"array","items":{"type":"object","required":["metric","values","max_abs_change","classification"],"properties":{
                "metric":{"type":"string"},"values":{"type":"array","items":{"type":"object","required":["step"],"properties":{"step":{"type":"integer"},"value":{"type":"number"}}}},
                "max_abs_change":{"type":"number"},"classification":{"type":"string","enum":["invariant","sensitive","unknown"]}}}},
              "confidence":{"type":"object","required":["known","unknown","mean_confidence","min_confidence"],"properties":{"known":{"type":"integer"},"unknown":{"type":"integer"},
                "mean_confidence":{"type":"number"},"min_confidence":{"type":"number"}}},
              "assessment":{"type":"object","required":["aesthetic_judgement","statement"],"properties":{"aesthetic_judgement":{"type":"boolean"},"statement":{"type":"string"}}}}})"),
            {"score.read"}, SideEffect::ReadOnly, uncertainty);
    // Research mismatch item 11a: brief adherence (MG-084 prompt items, MG-271 structure items).
    Json roleList = Json::object();
    roleList["type"] = Json("array");
    roleList["maxItems"] = Json(13);
    roleList["items"] = music::roleSchema();
    Json section = objectSchema({{"label", stringSchema(1, 64, "requested section label (reported when different; sections match by order)")},
                                 {"bars", intSchema(1, 10000, "required length in bars (hard)")},
                                 {"energy", numberSchema(0, 1, "relative energy 0..1 (soft)")},
                                 {"required_roles", roleList},
                                 {"excluded_roles", roleList},
                                 {"motif_return", stringSchema(1, 64, "motif id that must return in the section (soft)")},
                                 {"key", stringSchema(1, 32, "section key such as \"A minor\" (declared key hard, estimate soft)")}},
                                {});
    Json sections = Json::object();
    sections["type"] = Json("array");
    sections["maxItems"] = Json(64);
    sections["items"] = std::move(section);
    Json pcs = Json::object();
    pcs["type"] = Json("array");
    pcs["maxItems"] = Json(12);
    pcs["items"] = intSchema(0, 11, "pitch class 0..11 (C = 0)");
    Json brief = objectSchema({{"schema", enumSchema({analysis::kBriefSchema}, "brief schema (optional)")},
                               {"prompt", stringSchema(1, analysis::kMaxBriefPromptBytes, "brief text, compiled offline by the deterministic prompt compiler")},
                               {"tempo", numberSchema(20, 400, "requested tempo in BPM (hard, within 0.5)")},
                               {"key", stringSchema(1, 32, "requested key such as \"D minor\" (compared with the key estimated from the notes)")},
                               {"meter", stringSchema(3, 5, "requested meter such as \"3/4\"", "^[0-9]{1,2}/[0-9]{1,2}$")},
                               {"duration_seconds", numberSchema(1, 7200, "requested length in seconds (hard, within one bar)")},
                               {"genre", stringSchema(1, 64, "requested preset id (soft)")},
                               {"instruments", roleList},
                               {"sections", std::move(sections)},
                               {"required_roles", roleList},
                               {"excluded_roles", roleList},
                               {"excluded_pitch_classes", std::move(pcs)},
                               {"energy_tolerance", numberSchema(0, 1, "allowed energy difference (default 0.25)")},
                               {"reading", intSchema(2, static_cast<int>(ai::kNewestRequestReading),
                                                     "MG-4254: how the prompt is read: 4 the newest, as a new brief is planned; absent = 1, as a stored brief")}},
                              {});
    Json ain = targetSchema();
    ain["properties"]["brief"] = std::move(brief);
    ain["properties"]["mgl"] = stringSchema(1, analysis::kMaxBriefMglBytes, "the brief as an MGL plan text: KEY, TEMPO, METER, SECTIONs and track ROLEs");
    ain["properties"]["plan"] = stringSchema(1, analysis::kMaxBriefMglBytes,
                                             "MG-668: the song's MGL plan; adds `instrument`, the per-field report (plan vs brief, score vs plan, "
                                             "notes-only realised key, shipped estimate, chord fit per track)");
    ain["properties"]["baseline"] = parse(R"js({"type":"boolean","description":"MG-2632: with plan, add instrument.baseline, the omitted-target baseline (defaults 120 BPM, 4/4, C major counted apart)"})js");
    ain["properties"]["segments"] = parse(R"js({"type":"boolean","description":"MG-3375: with plan, list in instrument.chord_fit.segments each part of each note under its own chord, and per track the share of chord tones by count beside the one by time; MG-3380: a part that is no chord tone gets a class (suspension, passing, neighbour, appoggiatura, unexplained) with the reason, and only unexplained ones are flagged"})js");
    addTool(r, "evaluate.adherence", "Check adherence to a brief",
            std::string("Compares an opened project or candidate with a brief, item by item: the MG-084 prompt items (tempo, key against "
                        "the key estimated from the notes with the declared key shown and not used, meter, duration, genre, instruments) and the MG-271 "
                        "structure items (sections by order with bars, energy, roles, motif return and key; song roles and excluded "
                        "pitch classes), each hard or soft with requested and actual values and, for structure items, the exact "
                        "region. Give exactly one of brief (fields; a prompt text is compiled offline) or mgl (an MGL plan). Scores "
                        "weigh hard items 2 and soft items 1. Optional plan (MGL; brief then optional) adds instrument: per-field pass and "
                        "margin, plan vs brief and score vs plan, notes-only key, chord fit.") + measuring,
            std::move(ain),
            parse(R"({"type":"object","required":["revision","assessment"],"properties":{
              "revision":{"type":"string"},
              "instrument":{"type":"object","required":["schema","outcome","failed_fields","score_vs_plan","realised_key","shipped","chord_fit"],"properties":{
                "schema":{"type":"string"},"outcome":{"type":"string","enum":["pass","fail"]},"failed_fields":{"type":"array","items":{"type":"string"}},
                "plan_vs_brief":{"type":"object"},"score_vs_plan":{"type":"object"},"realised_key":{"type":"object"},"shipped":{"type":"object"},
                "chord_fit":{"type":"object","description":"threshold, in_outcome false, tracks, and groups: melody and voicing {chord_tone_time, tracks, reason}"},"baseline":{"type":"object"}}},
              "adherence":{"type":"object","required":["schema","source","note"],"properties":{
                "schema":{"type":"string"},"source":{"type":"string","enum":["json","mgl"]},"note":{"type":"string"},
                "prompt":{"type":"object"},"structure":{"type":"object"}}},
              "assessment":{"type":"object","required":["aesthetic_judgement","statement"],"properties":{"aesthetic_judgement":{"type":"boolean"},"statement":{"type":"string"}}}}})"),
            {"score.read"}, SideEffect::ReadOnly, adherence);
}

}  // namespace mg::mcp
