// MG-686 (R6-066): `studio plan show|lint|diff|apply` (studio family mg.studio.cli/1). A written MGL plan enters a song
// workspace headless with the checks the studio runs before any commit: the one plan validation (mgl::checkPlan, MG-831)
// and the plan lint (mgl::lintPlan, MG-619); errors refuse with exit 4 (parse) or 5 (validation, lint) and the located
// diagnostics in the envelope's result, nothing written. `plan apply` then applies the studio's compile guard
// (ws::compileGuard, MG-464: music that did not come from the current plan is replaced, and words fitted to the melody
// are dropped (MG-4123), only with --replace) and commits
// through the studio's single compile path ws::compilePlan (MG-328) on a person's DocumentBridge, against
// --base-revision. `plan diff` previews the same compile without writing. Contract:
// specs/686-mg-686-plan-edit-and-mgl-apply-commands/contracts/studio-plan.md. Qt-free, offline.
#include <algorithm>
#include <charconv>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/workspace/private_present.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/editor.h"
#include "midigenesis/mgl/exit_codes.h"
#include "midigenesis/mgl/fixits.h"
#include "midigenesis/mgl/lint.h"
#include "midigenesis/mgl/plan_response.h"
#include "midigenesis/midi/lyric_marks.h"
#include "midigenesis/orchestration/workbench.h"
#include "midigenesis/workspace/content_hash.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/made_from.h"
#include "midigenesis/workspace/mgl_compile_guard.h"
#include "midigenesis/workspace/plan_bridge.h"
#include "midigenesis/workspace/version_diff.h"

namespace mg::studio {

namespace {

constexpr std::size_t kMaxPlanFileBytes = ws::kMaxDraftTextBytes;  // 1 MiB, the compile path's own bound

Json schemaOf(const char* text) {
    auto j = Json::parse(text);
    return j.ok() ? j.value() : Json();  // a literal that does not parse leaves the record incomplete (catalog check)
}

struct PlanFile {
    std::string text;
    std::string name;    // last path component only
    std::string sha256;
};

Result<PlanFile> readPlanFile(const Json& params) {
    const Json& p = params["mgl"];
    if (!p.isString() || p.asString().empty())
        return Result<PlanFile>::fail("studio.usage.mgl", "name the plan file: --mgl PLAN.mgl");
    auto t = readText(p.asString(), kMaxPlanFileBytes + 1);
    if (!t.ok())  // the file name only, never the path
        return Result<PlanFile>::fail("studio.io.mgl", "cannot read the plan file " + pathToUtf8(pathFromUtf8(p.asString()).filename()));
    if (t.value().size() > kMaxPlanFileBytes)
        return Result<PlanFile>::fail("studio.usage.mgl", "the plan file is larger than 1 MiB");
    PlanFile f;
    f.text = t.value();
    f.name = pathToUtf8(pathFromUtf8(p.asString()).filename());
    f.sha256 = sha256Hex(f.text);
    return f;
}

std::string severityText(mgl::Severity s) {
    switch (s) {
        case mgl::Severity::Error: return "error";
        case mgl::Severity::Warning: return "warning";
        case mgl::Severity::Note: return "note";
    }
    return "error";
}

Json diagnosticJson(const char* source, const std::string& code, mgl::Severity severity, const mgl::SourceLocation& at,
                    const std::string& path, const std::string& message, const std::string& hint) {
    Json d = Json::object();
    d["source"] = std::string(source);
    d["code"] = code;
    d["severity"] = severityText(severity);
    d["line"] = Json(static_cast<std::int64_t>(at.line));
    d["column"] = Json(static_cast<std::int64_t>(at.column));
    d["path"] = path;
    d["message"] = message;
    d["hint"] = hint;
    return d;
}

// The checks before any compile: parse + validation (mgl::checkPlan) and lint (mgl::lintPlan, also when validation
// failed, so structural findings show). `error` is set when the plan must be refused.
struct PlanChecked {
    PlanFile file;
    Json report;  // {file, sha256, errors, warnings, diagnostics, lint_rules_run, lint_rules_skipped}
    std::optional<Error> error;
    std::vector<std::string> warnings;  // "code: message" of every warning (returned, never blocking)
};

PlanChecked checkPlanFile(PlanFile file) {
    PlanChecked c;
    const auto check = mgl::checkPlan(file.text);
    Json diags = Json::array();
    std::size_t errors = 0, warnings = 0;
    const char* source = check.document ? "validation" : "parse";
    for (const auto& d : check.diagnostics) {
        Json dj = diagnosticJson(source, d.code, d.severity, d.location, d.path, d.message, d.hint);
        if (!d.fixes.empty()) dj["fixes"] = mgl::fixesToJson(d);  // MG-750: additive, the shared serialiser
        diags.push(std::move(dj));
        errors += d.severity == mgl::Severity::Error;
        if (d.severity == mgl::Severity::Warning) {
            ++warnings;
            c.warnings.push_back(d.code + ": " + d.message);
        }
    }
    Json rulesRun = Json::array(), rulesSkipped = Json::array();
    std::size_t lintErrors = 0;
    if (check.document) {
        const auto lint = mgl::lintPlan(*check.document);
        for (const auto& f : lint.findings) {
            diags.push(diagnosticJson("lint", f.rule, f.severity, f.location, f.path, f.message, f.hint));
            if (f.severity == mgl::Severity::Error) ++lintErrors;
            if (f.severity == mgl::Severity::Warning) {
                ++warnings;
                c.warnings.push_back(f.rule + ": " + f.message);
            }
        }
        for (const auto& r : lint.rulesRun) rulesRun.push(r);
        for (const auto& [rule, why] : lint.rulesSkipped) {
            Json s = Json::object();
            s["rule"] = rule;
            s["reason"] = why;
            rulesSkipped.push(s);
        }
    }
    errors += lintErrors;
    c.report = Json::object();
    c.report["file"] = file.name;
    c.report["sha256"] = file.sha256;
    c.report["errors"] = Json(static_cast<std::uint64_t>(errors));
    c.report["warnings"] = Json(static_cast<std::uint64_t>(warnings));
    c.report["diagnostics"] = diags;
    c.report["lint_rules_run"] = rulesRun;
    c.report["lint_rules_skipped"] = rulesSkipped;
    if (!check.document) {
        mgl::CliExit e = mgl::cliExitCode(check.diagnostics);
        const bool parse = e == mgl::CliExit::Ok || e == mgl::CliExit::Parse;
        c.error = Error{parse ? "studio.parse.mgl" : "studio.validation.mgl",
                        "the plan " + file.name + (parse ? " does not parse" : " is not valid") + " (" + std::to_string(errors) +
                            " error(s), see result.diagnostics); nothing was written"};
    } else if (errors > 0) {
        c.error = Error{"studio.validation.mgl", "the plan " + file.name + " has " + std::to_string(errors) +
                                                     " validation or lint error(s) (see result.diagnostics); nothing was written"};
    }
    c.file = std::move(file);
    return c;
}

// Reads and checks --mgl; on refusal the check report goes beside the error.
Result<PlanChecked> checkedPlan(Invocation& inv) {
    auto file = readPlanFile(inv.params);
    if (!file.ok()) return Result<PlanChecked>(file.error());
    PlanChecked c = checkPlanFile(std::move(file).take());
    if (c.error) {
        inv.errorResult = c.report;
        return Result<PlanChecked>(*c.error);
    }
    for (const auto& w : c.warnings) inv.warnings.push_back("plan: " + w);
    return c;
}

// Score content hash with the plan mirror removed: the music the compile produced (FR-008).
std::string musicHash(Composition score) {
    score.metadata.erase(ws::kPlanMirrorKey);
    return ws::contentHash(ws::BlobKind::Score, toJson(score).dump());
}

bool hasNotes(const Composition& c) {
    return std::any_of(c.tracks.begin(), c.tracks.end(), [](const Track& t) { return !t.notes.empty(); });
}

// ---------------- change report ----------------
struct Counts {
    std::uint64_t added = 0, removed = 0, modified = 0, moved = 0;
    void add(ws::DiffKind k) {
        switch (k) {
            case ws::DiffKind::Added: ++added; break;
            case ws::DiffKind::Removed: ++removed; break;
            case ws::DiffKind::Modified: ++modified; break;
            case ws::DiffKind::Moved: ++moved; break;
        }
    }
    void into(Json& j) const {
        j["added"] = Json(added);
        j["removed"] = Json(removed);
        j["modified"] = Json(modified);
        j["moved"] = Json(moved);
    }
};

std::string trackName(const Composition& c, StableId id) {
    for (const auto& t : c.tracks)
        if (t.id == id) return t.name;
    return {};
}

// Index of the section holding `bar` in `c` (-1: none).
int sectionOf(const Composition& c, int bar) {
    for (std::size_t i = 0; i < c.sections.size(); ++i) {
        const auto& s = c.sections[i];
        if (bar >= s.startBar && bar < s.startBar + s.bars) return static_cast<int>(i);
    }
    return -1;
}

Json changeReport(const ws::RevisionEnvelope& from, const ws::RevisionEnvelope& to) {
    const ws::VersionDiff d = ws::diffEnvelopes(from, to);
    std::map<StableId, Counts> byTrack;
    std::map<std::pair<int, std::string>, Counts> bySection;  // (start bar, label); (-1, "(none)") outside sections
    for (const auto& n : d.notes) {
        const bool removed = n.kind == ws::DiffKind::Removed;
        const StableId track = removed ? n.fromTrack : n.toTrack;
        byTrack[track].add(n.kind);
        const Composition& side = removed ? from.score : to.score;
        const std::optional<Note>& note = removed ? n.before : n.after;
        int idx = -1;
        if (note) idx = sectionOf(side, side.timeMap.tickToBar(note->start).bar);
        const auto key = idx < 0 ? std::make_pair(-1, std::string("(none)"))
                                 : std::make_pair(side.sections[static_cast<std::size_t>(idx)].startBar,
                                                  side.sections[static_cast<std::size_t>(idx)].label);
        bySection[key].add(n.kind);
    }
    Json tracks = Json::array();
    for (const auto& [id, cnt] : byTrack) {
        Json t = Json::object();
        t["track"] = Json(static_cast<std::uint64_t>(id));
        std::string name = trackName(to.score, id);
        if (name.empty()) name = trackName(from.score, id);
        t["name"] = name;
        cnt.into(t);
        tracks.push(t);
    }
    Json sections = Json::array();
    for (const auto& [key, cnt] : bySection) {
        Json s = Json::object();
        s["label"] = key.second;
        s["start_bar"] = Json(static_cast<std::int64_t>(key.first));
        cnt.into(s);
        sections.push(s);
    }
    Json out = Json::object();
    out["by_track"] = tracks;
    out["by_section"] = sections;
    out["tracks"] = Json(static_cast<std::uint64_t>(d.tracks.size()));
    out["chords"] = Json(static_cast<std::uint64_t>(d.chords.size()));
    out["sections"] = Json(static_cast<std::uint64_t>(d.sections.size()));
    out["locks"] = Json(static_cast<std::uint64_t>(d.locks.size()));
    out["plan_changed"] = d.plan.has_value();
    out["summary"] = d.summary();
    return out;
}

// ---------------- the compile preview over a head ----------------
struct Preview {
    ws::RevisionEnvelope proposed;
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278
    std::string tuningKept;  // MG-4818
};

// MG-1544: --guard-pad-bass true or false; without it a song that has no note yet gets the guard, any other song keeps its setting.
std::optional<bool> guardOf(const Invocation& inv, const Composition& song) {
    const Json& asked = inv.params["guard_pad_bass"];
    return gen::newSongGuard(&song, asked.isBool() ? std::optional<bool>(asked.asBool()) : std::nullopt);
}

// Compiles the checked plan over `head` exactly as ws::compilePlan does, without committing. A compile that would
// change locked material is refused as ws.service.locked naming the lock; other compile errors as ws.plan.invalid.
Result<Preview> preview(Invocation& inv, const PlanChecked& plan, const ws::Snapshot& head, std::uint64_t seed, std::optional<bool> guardPadBass = {}) {
    auto loaded = orch::wb::loadPlan(plan.file.text, seed, &head.envelope.score, guardPadBass);
    if (!loaded.ok()) {
        Json report = plan.report;
        Json diags = report["diagnostics"];
        for (const auto& d : loaded.diagnostics) {
            if (d.severity != mgl::Severity::Error) continue;
            diags.push(diagnosticJson("compile", d.code, d.severity, d.location, d.path, d.message, d.hint));
        }
        report["diagnostics"] = diags;
        inv.errorResult = report;
        // MG-1109: one refusal rule for this path and the scoped paid route (ws.service.locked or ws.plan.invalid)
        const auto refusal = orch::wb::planPathRefusal(loaded);
        return Result<Preview>::fail(refusal.code, refusal.message);
    }
    auto st = orch::wb::planState(*loaded.composition);
    if (!st.project) return Result<Preview>::fail("ws.plan.compile", "the compiled plan could not be read back; nothing was written");
    auto env = ws::compiledEnvelope(head.envelope, st.project->plan, *loaded.composition);
    if (!env.ok()) return Result<Preview>(env.error());
    return Preview{std::move(env).take(), std::move(loaded.engineSwaps), mgl::tuningKeptText(loaded.diagnostics)};
}

std::uint64_t seedOf(const Invocation& inv) { return inv.seed.value_or(1); }

// ---------------- handlers ----------------
Result<Json> cmdPlanShow(Invocation& inv) {
    auto snap = inv.params["revision"].isString() ? inv.service.snapshotAt(inv.params["revision"].asString()) : inv.service.snapshot(inv.branch());
    if (!snap.ok() && snap.error().code.rfind("ws.id.", 0) == 0)
        return Result<Json>::fail("ws.service.revision", "malformed version id: " + snap.error().message);
    if (!snap.ok()) return Result<Json>(snap.error());
    snap->envelope.score = ws::withPresentPrivateMarks(std::move(snap->envelope.score), inv.service.presentPrivateMarks().marks);  // MG-4340
    const ws::PlanView v = ws::planViewOf(snap->envelope);
    Json out = Json::object();
    out["revision"] = snap->revision.id.str();
    out["plan_state"] = std::string(ws::planStateName(v.state));
    if (!v.planText.empty()) out["plan_text"] = v.planText;
    if (!v.detachReason.empty()) out["detach_reason"] = v.detachReason;
    if (!v.sectionLengths.empty()) {  // MG-2441: the song changed section lengths after the detach
        Json lengths = Json::array();
        for (const auto& s : v.sectionLengths) {
            Json row = Json::object();
            row["section"] = s.name;
            row["plan_bars"] = Json(static_cast<std::int64_t>(s.planBars));
            row["song_bars"] = Json(static_cast<std::int64_t>(s.songBars));
            lengths.push(std::move(row));
        }
        out["section_lengths"] = std::move(lengths);
        if (!v.updatedPlanText.empty()) out["updated_plan_text"] = v.updatedPlanText;
    }
    return out;
}

Result<Json> cmdPlanLint(Invocation& inv) {
    auto c = checkedPlan(inv);
    if (!c.ok()) return Result<Json>(c.error());
    return c->report;
}

// MG-2304: the melody-category registry metrics (normalized values, registry order) of the song now and of the plan's
// preview; delta is after - before, null when either side is unknown.
Json melodyMetricsJson(const Composition& before, const Composition& after, std::uint64_t seed) {
    const auto a = analysis::computeSymbolicMetrics(before);
    const auto b = analysis::computeSymbolicMetrics(after);
    std::map<std::string, const analysis::MetricValue*> afterById;
    for (const auto& v : b) afterById[v.id] = &v;
    Json rows = Json::array();
    for (const auto& v : a) {
        const analysis::MetricSpec* spec = analysis::findMetricSpec(v.id);
        if (!spec || spec->category != analysis::MetricCategory::Melody) continue;
        const auto it = afterById.find(v.id);
        const analysis::MetricValue* w = it == afterById.end() ? nullptr : it->second;
        const bool unknownAfter = !w || w->unknown;
        Json row = Json::object();
        row["metric"] = v.id;
        row["before"] = v.unknown ? Json() : Json(v.value);
        row["after"] = unknownAfter ? Json() : Json(w->value);
        row["delta"] = v.unknown || unknownAfter ? Json() : Json(w->value - v.value);
        row["unknown_before"] = v.unknown;
        row["unknown_after"] = unknownAfter;
        rows.push(std::move(row));
    }
    Json out = Json::object();
    out["seed"] = Json(seed);
    out["rows"] = std::move(rows);
    return out;
}

Result<Json> cmdPlanDiff(Invocation& inv) {
    auto c = checkedPlan(inv);
    if (!c.ok()) return Result<Json>(c.error());
    auto head = inv.service.snapshot(inv.branch());
    if (!head.ok()) return Result<Json>(head.error());
    const std::uint64_t seed = seedOf(inv);
    auto p = preview(inv, c.value(), head.value(), seed, guardOf(inv, head.value().envelope.score));
    if (!p.ok()) return Result<Json>(p.error());
    auto enc = ws::encodeEnvelope(p->proposed);
    if (!enc.ok()) return Result<Json>(enc.error());
    Json out = Json::object();
    out["file"] = c->file.name;
    out["sha256"] = c->file.sha256;
    out["seed"] = Json(seed);
    out["from_hash"] = head->revision.envelopeHash;
    out["to_hash"] = enc->contentHash();
    out["music_hash"] = musicHash(p->proposed.score);
    out["change"] = changeReport(head->envelope, p->proposed);
    gen::addEngineSwaps(out, p->engineSwaps);  // MG-4278
    if (inv.params["melody_metrics"].asBool(false))  // MG-2304
        out["melody_metrics"] = melodyMetricsJson(head->envelope.score, p->proposed.score, seed);
    Json warnings = Json::array();
    for (const auto& w : c->warnings) warnings.push(w);
    if (!p->tuningKept.empty()) warnings.push(p->tuningKept);  // MG-4818
    out["warnings"] = warnings;
    return out;
}

// MG-3331: one control of the plan at two values, at one seed. Each song is made as `plan diff` makes it.
Result<Json> cmdPlanResponse(Invocation& inv) {
    mgl::ResponseInput in;
    const std::string name = inv.params["param"].asString();
    const auto param = mgl::rewrite::planParamFromName(name);
    if (!param) return Result<Json>::fail("studio.usage.param", "--param must be density, energy, tension, velocity or swing");
    in.param = *param;
    for (const auto& [option, value] : {std::pair<const char*, double*>{"from", &in.from}, {"to", &in.to}}) {
        const std::string t = inv.params[option].asString();
        const auto [end, error] = std::from_chars(t.data(), t.data() + t.size(), *value);
        if (error != std::errc() || end != t.data() + t.size())
            return Result<Json>::fail("studio.usage.value", std::string("--") + option + " must be a number, not '" + t + "'");
    }
    if (inv.params["section"].isString()) in.section = inv.params["section"].asString();
    in.probe = inv.params["probe"].asBool(false);
    in.seed = seedOf(inv);
    auto c = checkedPlan(inv);
    if (!c.ok()) return Result<Json>(c.error());
    in.text = c->file.text;
    auto head = inv.service.snapshot(inv.branch());
    if (!head.ok()) return Result<Json>(head.error());
    const Composition& song = head->envelope.score;
    const auto load = [&](const std::string& text, std::uint64_t seed) -> Result<mgl::ResponseSong> {
        auto r = orch::wb::loadPlan(text, seed, &song, guardOf(inv, song));
        if (!r.ok()) return orch::wb::planPathRefusal(r);
        return mgl::ResponseSong{std::move(*r.composition), std::move(r.engineSwaps)};
    };
    auto report = mgl::controlResponse(in, load, mgl::registeredEngineParam);
    if (!report.ok()) {
        const std::string code = report.error().code, own = "mgl.response.";
        return Result<Json>::fail(code.rfind(own, 0) == 0 ? "studio.usage." + code.substr(own.size()) : "studio.validation." + code, report.error().message);
    }
    Json out = mgl::toJson(report.value());
    out["file"] = c->file.name;
    out["sha256"] = c->file.sha256;
    return out;
}

Result<Json> cmdPlanApply(Invocation& inv) {
    auto c = checkedPlan(inv);
    if (!c.ok()) return Result<Json>(c.error());
    if (!inv.baseRevision && !inv.dryRun)
        return Result<Json>::fail("studio.usage.base_revision",
                                  "plan apply needs --base-revision <head revision> (the version you reviewed), or --dry-run; nothing was written");
    auto bridge = ws::DocumentBridge::attach(inv.service, inv.branch());
    if (!bridge.ok()) return Result<Json>(bridge.error());
    const ws::Snapshot head = bridge->head();
    if (inv.params["made_from"].isString())  // MG-4772
        if (const auto current = ws::checkMadeFrom(inv.service, head, inv.params["made_from"].asString(), nullptr); !current.ok()) return Result<Json>(current.error());
    // The studio's compile guard (MG-464): this command checks and previews in the same call, so the dry run is
    // current; replacing music that did not come from the current plan, or dropping words fitted to the melody (MG-4123),
    // needs the person's --replace.
    ws::CompileGuardInput g;
    g.planState = head.envelope.planState;
    g.songHasNotes = hasNotes(head.envelope.score);
    g.planValid = true;
    g.dryRunCurrent = true;
    g.fittedWords = midi::fittedWordsText(head.envelope.score);
    g.confirmed = inv.params["replace"].isBool() && inv.params["replace"].asBool();
    const auto decision = ws::compileGuard(g);
    if (decision.outcome != ws::CompileGuardOutcome::Allowed)
        return Result<Json>::fail("ws.plan.replace", decision.message + " Add --replace to replace the song's music with the plan's; nothing was written");
    const std::uint64_t seed = seedOf(inv);
    const std::optional<bool> guard = guardOf(inv, head.envelope.score);
    auto p = preview(inv, c.value(), head, seed, guard);
    if (!p.ok()) return Result<Json>(p.error());
    std::vector<gen::PadBassRepair> repairs;
    ws::CompileRequest req;
    req.guardPadBass = guard;
    req.padBassRepairs = &repairs;
    std::vector<gen::EngineSwap> swaps;
    req.engineSwaps = &swaps;
    req.source = c->file.text;
    req.seed = seed;
    req.baseToken = bridge->token();
    req.label = "plan apply --mgl " + c->file.name + " (studio cli)";
    if (inv.params["plan_audit_id"].isString()) {  // MG-1236: the exchange that wrote this plan (never inferred)
        const std::string& t = inv.params["plan_audit_id"].asString();
        if (t.empty() || t.size() > 18 || t.find_first_not_of("0123456789") != std::string::npos || t[0] == '0')
            return Result<Json>::fail("studio.usage.plan_audit_id", "--plan-audit-id must be a positive whole number; nothing was written");
        req.planAuditId = std::stoll(t);
    }
    auto committed = ws::compilePlan(bridge.value(), req);
    if (!committed.ok()) return Result<Json>(committed.error());
    auto snap = inv.service.snapshotAt(committed->revision.str());
    if (!snap.ok()) return Result<Json>(snap.error());
    Json out = Json::object();
    out["file"] = c->file.name;
    out["sha256"] = c->file.sha256;
    out["seed"] = Json(seed);
    out["revision"] = committed->revision.str();
    out["token"] = committed->token.str();
    out["sequence"] = Json(committed->sequence);
    out["content_hash"] = snap->revision.envelopeHash;
    out["score_hash"] = snap->revision.scoreHash;
    out["music_hash"] = musicHash(snap->envelope.score);
    out["plan_state"] = std::string(ws::planStateName(snap->envelope.planState));
    out["versions"] = Json(committed->sequence - head.revision.sequence);
    out["change"] = changeReport(head.envelope, snap->envelope);
    if (req.planAuditId) out["plan_audit_id"] = Json(*req.planAuditId);  // MG-1236
    if (gen::padBassGuardOf(snap->envelope.score).on) out["pad_bass_repairs"] = gen::padBassRepairsJson(repairs);  // MG-1544
    gen::addEngineSwaps(out, swaps);  // MG-4278
    Json warnings = Json::array();
    for (const auto& w : c->warnings) warnings.push(w);
    if (!g.fittedWords.empty()) warnings.push(midi::droppedWordsText(g.fittedWords));
    if (!p->tuningKept.empty()) warnings.push(p->tuningKept);  // MG-4818
    out["warnings"] = warnings;
    return out;
}

// ---------------- catalog ----------------
const char* kSwapProps = R"js(, "engine_swap_count": {"type": "integer", "minimum": 0, "description": "in how many parts of a section another engine than the asked one played, or none"}, "engine_swaps": {"type": "array", "items": {"type": "object"}, "description": "when there are any: track, section, bars, asked and played engine, reason"})js";
const char* kMglProp = R"js("mgl": {"type": "string", "minLength": 1, "maxLength": 4096, "description": "the MGL plan file (MGL text or MGL JSON, at most 1 MiB)"})js";
const char* kBranchProp = R"js("branch": {"type": "string", "minLength": 1, "maxLength": 256, "description": "branch name or id, default main"})js";

const char* kDiagnosticItems = R"js({"type": "object", "required": ["source", "code", "severity", "line", "column", "path", "message", "hint"],
    "properties": {"source": {"type": "string", "enum": ["parse", "validation", "lint", "compile"]}, "code": {"type": "string"},
    "severity": {"type": "string", "enum": ["error", "warning", "note"]}, "line": {"type": "integer"}, "column": {"type": "integer"},
    "path": {"type": "string"}, "message": {"type": "string"}, "hint": {"type": "string"},
    "fixes": {"type": "array", "description": "MG-750 machine-applicable fixes (offered, never applied), present when one exists",
        "items": {"type": "object", "required": ["rationale", "edits"], "properties": {"rationale": {"type": "string"},
            "edits": {"type": "array", "items": {"type": "object"}}}}}}})js";

const char* kCountsProps = R"js("added": {"type": "integer"}, "removed": {"type": "integer"}, "modified": {"type": "integer"}, "moved": {"type": "integer"})js";

std::string changeSchema() {
    return std::string(R"js({"type": "object", "required": ["by_track", "by_section", "tracks", "chords", "sections", "locks", "plan_changed", "summary"],
        "properties": {"by_track": {"type": "array", "items": {"type": "object", "required": ["track", "name", "added", "removed", "modified", "moved"],
        "properties": {"track": {"type": "integer"}, "name": {"type": "string"}, )js") +
           kCountsProps + R"js(}}}, "by_section": {"type": "array", "items": {"type": "object",
        "required": ["label", "start_bar", "added", "removed", "modified", "moved"], "properties": {"label": {"type": "string"},
        "start_bar": {"type": "integer"}, )js" +
           kCountsProps + R"js(}}}, "tracks": {"type": "integer"}, "chords": {"type": "integer"}, "sections": {"type": "integer"},
        "locks": {"type": "integer"}, "plan_changed": {"type": "boolean"}, "summary": {"type": "string"}}})js";
}

CatalogInfo info(const std::string& params, const std::string& output, const char* sideEffect, std::vector<CatalogExample> examples,
                 const char* base) {
    CatalogInfo c;
    c.params = schemaOf(params.c_str());
    c.output = schemaOf(output.c_str());
    c.sideEffect = sideEffect;
    c.baseRevision = base;
    c.examples = std::move(examples);
    return c;
}

std::string closed(const std::string& props, const std::string& required = "") {
    return std::string(R"({"type": "object", "additionalProperties": false, )") + (required.empty() ? "" : "\"required\": [" + required + "], ") +
           "\"properties\": {" + props + "}}";
}

bool alwaysWrites(const Json&) { return true; }

void add(Registry& r, std::string name, std::string summary, bool writes, Handler h, CatalogInfo c, bool songOptional = false) {
    CommandRow row{std::move(name), std::move(summary), writes ? std::function<bool(const Json&)>(alwaysWrites) : nullptr, false,
                   {0, 1, 2, 3, 4, 5, 7}, std::move(h)};
    row.catalog = std::move(c);
    row.songOptional = songOptional;
    r.add(std::move(row));
}

}  // namespace

void addPlanCommands(Registry& r) {
    const std::string branch = kBranchProp;
    const std::string mgl = kMglProp;
    const std::string lintOutput = std::string(R"js({"type": "object", "required": ["file", "sha256", "errors", "warnings", "diagnostics",
        "lint_rules_run", "lint_rules_skipped"], "properties": {"file": {"type": "string"}, "sha256": {"type": "string"},
        "errors": {"type": "integer"}, "warnings": {"type": "integer"}, "diagnostics": {"type": "array", "items": )js") +
                                   kDiagnosticItems + R"js(}, "lint_rules_run": {"type": "array", "items": {"type": "string"}},
        "lint_rules_skipped": {"type": "array", "items": {"type": "object", "required": ["rule", "reason"],
        "properties": {"rule": {"type": "string"}, "reason": {"type": "string"}}}}}})js";

    add(r, "plan show", "plan state (none | attached | detached), canonical plan text and detach reason of the head or --revision", false,
        cmdPlanShow,
        info(closed(branch + R"js(, "revision": {"type": "string", "minLength": 1, "maxLength": 256, "description": "revision id"})js"),
             R"js({"type": "object", "required": ["revision", "plan_state"], "properties": {"revision": {"type": "string"},
                "plan_state": {"type": "string", "enum": ["none", "attached", "detached"]}, "plan_text": {"type": "string"},
                "detach_reason": {"type": "string"}}})js",
             "read", {{{"studio", "plan", "show", "--input", "{song}", "--json"}, 0, "the plan of the head of main"}}, "optional"));

    add(r, "plan lint", "parse, validation and lint findings of --mgl FILE with locations and fix hints (no song needed; errors exit 4 or 5)",
        false, cmdPlanLint,
        info(closed(mgl, "\"mgl\""), lintOutput, "read",
             {{{"studio", "plan", "lint", "--mgl", "{song}", "--json"}, 5,
               "lint a plan file: a lint error (here the reference plan's BASS register outside its role gate) exits 5 with the located findings"}}, "none"),
        true);

    const std::string diffOutput = std::string(R"js({"type": "object", "required": ["file", "sha256", "seed", "from_hash", "to_hash",
        "music_hash", "change", "warnings"], "properties": {"file": {"type": "string"}, "sha256": {"type": "string"}, "seed": {"type": "integer"},
        "from_hash": {"type": "string"}, "to_hash": {"type": "string"}, "music_hash": {"type": "string"}, "change": )js") +
                                   changeSchema() + kSwapProps + R"js(, "warnings": {"type": "array", "items": {"type": "string"}},
        "melody_metrics": {"type": "object", "required": ["seed", "rows"], "description": "MG-2304, only with --melody-metrics: the melody-category registry metrics before and after (normalized, registry order)",
            "properties": {"seed": {"type": "integer"}, "rows": {"type": "array", "items": {"type": "object", "required": ["metric", "unknown_before", "unknown_after"], "description": "also before, after and delta (number, or null when unknown)",
                "properties": {"metric": {"type": "string"}, "unknown_before": {"type": "boolean"}, "unknown_after": {"type": "boolean"}}}}}}}})js";
    add(r, "plan diff", "how the song would change if --mgl FILE were applied with --seed (by track and by section); writes nothing", false,
        cmdPlanDiff,
        info(closed(branch + ", " + mgl + R"js(, "melody_metrics": {"type": "boolean", "description": "MG-2304: add the melody-category registry metrics of the song and of the plan's preview, with their deltas (--melody-metrics)"})js",
                    "\"mgl\""),
             diffOutput, "read",
             {{{"studio", "plan", "diff", "--mgl", "{song}", "--input", "{song}", "--json"}, 5,
               "a plan with a lint error is refused before any compile (exit 5); a clean plan prints the change by track and section"}},
             "optional"));

    CommandRow response{"plan response",
                        "what one control of --mgl FILE changes: the plan is made with the control at --from and at --to with one --seed, and each part "
                        "gets its changes per bar and, apart from them, why the control does not reach it; writes nothing",
                        nullptr, false, {0, 1, 2, 3, 4, 5, 7}, cmdPlanResponse};
    response.catalog = info(
        closed(branch + ", " + mgl + R"js(, "param": {"type": "string", "minLength": 1, "maxLength": 32, "description": "density (the share of notes kept), energy, tension, velocity or swing"},
        "from": {"type": "string", "minLength": 1, "maxLength": 32, "description": "the first value: 0 to 1 (velocity 0 to 2)"},
        "to": {"type": "string", "minLength": 1, "maxLength": 32, "description": "the second value"},
        "section": {"type": "string", "minLength": 1, "maxLength": 256, "description": "set energy or tension only in sections of this name"},
        "probe": {"type": "boolean", "description": "add the test part of plan set --probe; without it swing is set nowhere"})js",
               "\"mgl\", \"param\", \"from\", \"to\""),
        std::string(R"js({"type": "object", "required": ["schema", "param", "from", "to", "seed", "status", "plan_lines_changed", "tracks", "text"], "properties": {
        "schema": {"type": "string", "enum": ["mg.plan.response/1"]}, "param": {"type": "string"}, "from": {"type": "number"}, "to": {"type": "number"},
        "seed": {"type": "integer"}, "status": {"type": "string", "enum": ["ok", "unavailable"]},
        "plan_lines_changed": {"type": "array", "items": {"type": "object", "description": "line, a, b"}},
        "tracks": {"type": "array", "items": {"type": "object", "description": "name, role, engine, result (changed, same), causes (inactive, not_set, overridden, rounded, unchanged_at_seed), effective values per section, inside and outside totals, and bars: added, removed, length_changed, velocity_changed (counts of notes), paired_velocity_change, notes_per_quarter_a and _b"}},
        "text": {"type": "string", "description": "one line per part and per cause"})js") + kSwapProps + "}}",
        "read", {{{"studio", "plan", "response", "--mgl", "{song}", "--param", "loudness", "--from", "0", "--to", "1", "--json"}, 2, "loudness is no control of a plan"}},
        "optional");
    response.songOptional = true;
    response.printsText = true;
    r.add(std::move(response));

    const std::string applyOutput = std::string(R"js({"type": "object", "required": ["file", "sha256", "seed", "revision", "token",
        "sequence", "content_hash", "score_hash", "music_hash", "plan_state", "versions", "change", "warnings"], "properties": {"pad_bass_repairs": {"type": "array", "items": {"type": "object"}}, 
        "file": {"type": "string"}, "sha256": {"type": "string"}, "seed": {"type": "integer"}, "revision": {"type": "string"},
        "token": {"type": "string"}, "sequence": {"type": "integer"}, "content_hash": {"type": "string"}, "score_hash": {"type": "string"},
        "music_hash": {"type": "string"}, "plan_state": {"type": "string"}, "versions": {"type": "integer"}, "plan_audit_id": {"type": "integer"}, "change": )js") +
                                    changeSchema() + kSwapProps + R"js(, "warnings": {"type": "array", "items": {"type": "string"}}}})js";
    add(r, "plan apply",
        "check, compile (--seed) and commit --mgl FILE as the next version (needs --base-revision unless --dry-run; --replace to replace music not "
        "from the current plan)",
        true, cmdPlanApply,
        info(closed(branch + ", " + mgl + R"js(, "replace": {"type": "boolean", "description": "replace music that did not come from the current plan, and drop words fitted to the melody (--replace)"}, "plan_audit_id": {"type": "string", "pattern": "^[1-9][0-9]{0,17}$", "description": "MG-1236: the provider audit row of the exchange that wrote this plan; its model label and id are recorded with the version (--plan-audit-id)"}, "made_from": {"type": "string", "minLength": 1, "maxLength": 160, "description": "MG-4772: the version (id or token) the plan was made from; when the song has changed since, nothing is written and the changes are named (--made-from)"}, "guard_pad_bass": {"type": "boolean", "description": "MG-1544: repair a stuck pad or bass line and list each repair; stored with the song, so later versions keep it. On for a song that has no note yet, else the stored setting (--guard-pad-bass, or --guard-pad-bass false)"})js",
                    "\"mgl\""),
             applyOutput, "write",
             {{{"studio", "plan", "apply", "--mgl", "{song}", "--input", "{song}", "--replace", "--dry-run", "--json"}, 5,
               "dry run on a copy: a plan with a lint error is refused (exit 5) and nothing is written"}},
             "required"));
}

}  // namespace mg::studio
