// Song tools (MG-611). See include/midigenesis/orchestration/song_tools.h and
// specs/611-mg-611-role-tool-sets-and-tool-use-prompting/contracts/role-tool-use.md.
#include "midigenesis/orchestration/song_tools.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "midigenesis/ai/structured.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/harmony.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/coordinator.h"
#include "specialists/specialist_util.h"

namespace mg::orch {

namespace {

Json strictObject(std::vector<std::pair<std::string, Json>> props) {
    Json p = Json::object();
    Json req = Json::array();
    for (auto& [k, v] : props) {
        p[k] = v;
        req.push(Json(k));
    }
    Json s = Json::object();
    s["type"] = Json("object");
    s["properties"] = p;
    s["required"] = req;
    s["additionalProperties"] = Json(false);
    return s;
}
Json typed(const char* type, const char* description) {
    Json j = Json::object();
    j["type"] = Json(type);
    j["description"] = Json(description);
    return j;
}
Json enumOf(std::vector<std::string> values, const char* description) {
    Json j = typed("string", description);
    Json e = Json::array();
    for (auto& v : values) e.push(Json(v));
    j["enum"] = e;
    return j;
}

std::vector<SongToolSpec> buildSpecs() {
    using C = ToolClass;
    using A = ToolAvailability;
    return {
        {"song.summary", C::Read, A::Both,
         "Summarize the current song version: key, tempo, meter, PPQ, bars, section count and per track name, role, GM program, "
         "note count, pitch range and lock flag. Read only.",
         strictObject({})},
        {"song.sections", C::Read, A::Both,
         "List the sections of the current song version: label, type, 1-based start bar, bars, energy, tension, lock flag. Read only.",
         strictObject({})},
        {"song.notes", C::Read, A::Both,
         "List the notes of one track that start in a 1-based inclusive bar range: bar, tick in bar, duration, pitch, velocity, lock "
         "flag; at most 200 notes. Read only.",
         strictObject({{"track", typed("string", "track name as in song_summary")},
                       {"from_bar", typed("integer", "first bar (1-based)")},
                       {"to_bar", typed("integer", "last bar (1-based, inclusive)")}})},
        {"song.harmony", C::Read, A::Both,
         "List the chords in a 1-based inclusive bar range: bar, symbol, roman numeral, pitch classes, lock flag. Read only.",
         strictObject({{"from_bar", typed("integer", "first bar (1-based)")}, {"to_bar", typed("integer", "last bar (1-based, inclusive)")}})},
        {"song.motifs", C::Read, A::Both,
         "List the motif definitions of the current song version: id, scale degrees, durations in ticks. Read only.", strictObject({})},
        {"song.plan", C::Read, A::Both,
         "The MGL plan of the current song version as text (sections, tracks, engines, harmony, themes), the base for a revised plan "
         "or an MGL patch. Read only.",
         strictObject({})},
        {"song.metrics", C::Read, A::Both,
         "Measure the symbolic metrics of one family on the current song version (value 0..1, raw value, units, confidence; unknown "
         "values are never zero). Unknown families list the available ones. Estimates of measurable properties, not quality "
         "judgements. Read only.",
         strictObject({{"family", typed("string", "metric family, e.g. pitch, interval, harmony.ext, baseline.harmony, baseline.rhythm")}})},
        {"song.check_draft", C::Read, A::Both,
         "Check a draft before you give it, with the same rules the session applies: kind 'transaction' (an MGL patch object with "
         "ops replace_motif, revise_chord, regenerate_phrase, adjust_track) or 'plan' (a complete MGL plan text) gets the MGL dry "
         "run and lock check and, when a family is given, that metric family with and without the change; kind 'answer' checks "
         "your final JSON answer against its required shape and that its bars and tracks exist. Reports every issue; nothing is "
         "stored or changed.",
         strictObject({{"kind", enumOf({"answer", "transaction", "plan"}, "what the draft is")},
                       {"draft", typed("string", "the draft as text (JSON for answer and transaction, MGL text for plan)")},
                       {"family", typed("string", "metric family to compare, or an empty string for none")}})},
        {kSessionProposeTool, C::Propose, A::SessionOnly,
         "Stage a checked change as your proposal: kind 'transaction' (an MGL patch object) or 'plan' (a complete revised MGL plan "
         "text). It is dry-run and lock-checked like song_check_draft and then waits for the person's approval in the session; it "
         "never changes the song by itself. Refused when invalid, without effect or touching locked material.",
         strictObject({{"kind", enumOf({"transaction", "plan"}, "what the change is")},
                       {"change", typed("string", "the MGL patch object as JSON text, or the complete MGL plan text")},
                       {"reason", typed("string", "one line describing the change")}})},
    };
}

ai::ToolOutcome ok(const Json& j) { return {true, j.dump()}; }
ai::ToolOutcome err(const std::string& code, const std::string& message) { return {false, code + ": " + message}; }

int barOf(const Composition& c, Tick t) { return c.timeMap.tickToBar(t).bar + 1; }

bool barRange(const Json& in, const Composition& c, int& from, int& to, std::string& why) {
    from = static_cast<int>(in["from_bar"].asInt());
    to = static_cast<int>(in["to_bar"].asInt());
    const int total = std::max(1, c.totalBars());
    if (from < 1 || to < from || from > total) {
        why = "bar range must satisfy 1 <= from_bar <= to_bar and from_bar <= " + std::to_string(total);
        return false;
    }
    to = std::min(to, total);
    return true;
}

Json summary(const Composition& c) {
    Json j = Json::object();
    j["key_tonic_pc"] = Json(c.key.tonic);
    j["key_scale"] = Json(c.key.scale);
    j["bpm"] = Json(c.timeMap.bpmAt(0));
    const auto m = c.timeMap.meterAtBar(0);
    j["meter"] = Json(std::to_string(m.numerator) + "/" + std::to_string(m.denominator));
    j["ppq"] = Json(static_cast<std::int64_t>(c.timeMap.ppq()));
    j["bars"] = Json(c.totalBars());
    j["sections"] = Json(static_cast<std::int64_t>(c.sections.size()));
    Json tr = Json::array();
    for (const auto& t : c.tracks) {
        Json x = Json::object();
        x["name"] = Json(t.name);
        x["role"] = Json(roleName(t.role));
        x["program"] = Json(t.program);
        x["notes"] = Json(static_cast<std::int64_t>(t.notes.size()));
        int lo = 128, hi = -1;
        for (const auto& n : t.notes) {
            lo = std::min(lo, n.pitch);
            hi = std::max(hi, n.pitch);
        }
        x["low"] = Json(hi < 0 ? -1 : lo);
        x["high"] = Json(hi);
        x["locked"] = Json(t.locked);
        tr.push(x);
    }
    j["tracks"] = tr;
    return j;
}

Json sections(const Composition& c) {
    Json a = Json::array();
    for (const auto& s : c.sections) {
        Json x = Json::object();
        x["label"] = Json(s.label);
        x["type"] = Json(s.type);
        x["start_bar"] = Json(s.startBar + 1);
        x["bars"] = Json(s.bars);
        x["energy"] = Json(s.energy);
        x["tension"] = Json(s.tension);
        x["locked"] = Json(s.locked);
        a.push(x);
    }
    Json j = Json::object();
    j["sections"] = a;
    return j;
}

ai::ToolOutcome notes(const Json& in, const Composition& c) {
    int from = 0, to = 0;
    std::string why;
    if (!barRange(in, c, from, to, why)) return err("orch.songtool.range", why);
    const Tick t0 = c.timeMap.barToTick(from - 1), t1 = c.timeMap.barToTick(to);
    for (const auto& t : c.tracks) {
        if (t.name != in["track"].asString()) continue;
        Json a = Json::array();
        std::size_t n = 0;
        bool truncated = false;
        for (const auto& note : t.notes) {
            if (note.start < t0 || note.start >= t1) continue;
            if (n++ >= kSongToolMaxNotes) {
                truncated = true;
                break;
            }
            const auto bp = c.timeMap.tickToBar(note.start);
            Json x = Json::object();
            x["bar"] = Json(bp.bar + 1);
            x["tick_in_bar"] = Json(static_cast<std::int64_t>(bp.tickInBar));
            x["duration"] = Json(static_cast<std::int64_t>(note.duration));
            x["pitch"] = Json(note.pitch);
            x["velocity"] = Json(note.velocity);
            x["locked"] = Json(note.locked || t.locked);
            a.push(x);
        }
        Json j = Json::object();
        j["track"] = Json(t.name);
        j["notes"] = a;
        j["truncated"] = Json(truncated);
        return ok(j);
    }
    return err("orch.songtool.track", "unknown track '" + in["track"].asString() + "'; see song_summary");
}

ai::ToolOutcome harmony(const Json& in, const Composition& c) {
    int from = 0, to = 0;
    std::string why;
    if (!barRange(in, c, from, to, why)) return err("orch.songtool.range", why);
    const Tick t0 = c.timeMap.barToTick(from - 1), t1 = c.timeMap.barToTick(to);
    Json a = Json::array();
    for (const auto& ch : c.chords) {
        if (ch.start + ch.duration <= t0 || ch.start >= t1) continue;
        Json x = Json::object();
        x["bar"] = Json(barOf(c, ch.start));
        x["symbol"] = Json(ch.symbol);
        x["roman"] = Json(ch.roman);
        Json pcs = Json::array();
        for (int pc : ch.pitchClasses) pcs.push(Json(pc));
        x["pitch_classes"] = pcs;
        x["locked"] = Json(ch.locked);
        a.push(x);
    }
    Json j = Json::object();
    j["chords"] = a;
    return ok(j);
}

Json motifs(const Composition& c) {
    Json a = Json::array();
    for (const auto& m : c.motifs) {
        Json x = Json::object();
        x["id"] = Json(m.id);
        Json d = Json::array();
        for (int v : m.degrees) d.push(Json(v));
        x["degrees"] = d;
        Json du = Json::array();
        for (Tick v : m.durations) du.push(Json(static_cast<std::int64_t>(v)));
        x["durations"] = du;
        a.push(x);
    }
    Json j = Json::object();
    j["motifs"] = a;
    return j;
}

ai::ToolOutcome plan(const mgl::Project& p) {
    Json j = Json::object();
    if (p.plan.sections.empty() && p.plan.tracks.empty()) {
        j["plan"] = Json("");
        j["note"] = Json("this song version has no MGL plan; MGL patches and plan revisions cannot be applied to it");
        return ok(j);
    }
    auto f = mgl::formatText(p.plan);
    if (!f.ok()) return err("orch.songtool.plan", "the plan cannot be shown as MGL text");
    std::string text = *f.text;
    const bool cut = text.size() > kSongToolMaxPlanBytes;
    if (cut) text.resize(kSongToolMaxPlanBytes);
    j["plan"] = Json(text);
    j["truncated"] = Json(cut);
    return ok(j);
}

// Known symbolic metrics of a family: id -> value.
std::map<std::string, const analysis::MetricValue*> familyValues(const std::vector<analysis::MetricValue>& all, const std::string& family) {
    std::map<std::string, const analysis::MetricValue*> out;
    for (const auto& v : all) {
        const auto* s = analysis::findMetricSpec(v.id);
        if (s && s->family == family) out[v.id] = &v;
    }
    return out;
}

Json familiesOf(const std::vector<analysis::MetricValue>& all) {
    std::set<std::string> fams;
    for (const auto& v : all)
        if (const auto* s = analysis::findMetricSpec(v.id)) fams.insert(s->family);
    Json a = Json::array();
    for (const auto& f : fams) a.push(Json(f));
    return a;
}

Json metricRow(const analysis::MetricValue& v) {
    Json x = Json::object();
    x["id"] = Json(v.id);
    x["unknown"] = Json(v.unknown);
    if (!v.unknown && std::isfinite(v.value)) {
        x["value"] = Json(v.value);
        x["raw"] = Json(v.raw);
    }
    x["units"] = Json(v.units);
    x["confidence"] = Json(v.confidence);
    return x;
}

ai::ToolOutcome metrics(const Json& in, const Composition& c) {
    const std::string family = in["family"].asString();
    const auto all = analysis::computeSymbolicMetrics(c);
    const auto vals = familyValues(all, family);
    Json j = Json::object();
    j["family"] = Json(family);
    if (vals.empty()) {
        j["metrics"] = Json::array();
        j["available_families"] = familiesOf(all);
        return {false, "orch.songtool.family: unknown metric family '" + family + "'; available: " + j["available_families"].dump()};
    }
    Json rows = Json::array();
    for (const auto& [id, v] : vals) rows.push(metricRow(*v));
    j["metrics"] = rows;
    j["aesthetic_judgement"] = Json(false);
    return ok(j);
}

// Every "bar" number and "track"/"tracks" name in an answer must exist in the song.
void referenceIssues(const Json& node, const Composition& c, std::vector<std::string>& issues, const std::string& path) {
    if (issues.size() >= kSongToolMaxIssues) return;
    if (node.isArray()) {
        std::size_t i = 0;
        for (const auto& x : node.asArray()) referenceIssues(x, c, issues, path + "/" + std::to_string(i++));
        return;
    }
    if (!node.isObject()) return;
    const int total = c.totalBars();
    for (const auto& [k, v] : node.asObject()) {
        const std::string p = path + "/" + k;
        if ((k == "bar" || k == "from_bar" || k == "to_bar" || k == "start_bar") && v.isInt() && (v.asInt() < 1 || v.asInt() > std::max(1, total)))
            issues.push_back("orch.songtool.answer " + p + ": bar " + std::to_string(v.asInt()) + " is outside 1.." + std::to_string(std::max(1, total)));
        auto trackKnown = [&](const std::string& name) {
            return name.empty() || std::any_of(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.name == name; });
        };
        if (k == "track" && v.isString() && !trackKnown(v.asString()))
            issues.push_back("orch.songtool.answer " + p + ": no track named '" + v.asString() + "'");
        if (k == "tracks" && v.isArray())
            for (const auto& t : v.asArray())
                if (t.isString() && !trackKnown(t.asString())) issues.push_back("orch.songtool.answer " + p + ": no track named '" + t.asString() + "'");
        referenceIssues(v, c, issues, p);
    }
}

struct ChangeCheck {
    std::optional<ChangeRequest> request;
    std::vector<std::string> issues;
    Footprint footprint;
    std::optional<mgl::Project> result;
};

ChangeCheck checkChange(const Snapshot& base, const std::string& role, std::string_view kind, const std::string& text) {
    ChangeCheck out;
    auto req = parseDraftChange(base, role, kind, text);
    if (!req.ok()) {
        out.issues.push_back(req.error().code + ": " + req.error().message);
        return out;
    }
    std::string why;
    out.footprint = footprintOf(base, req.value(), &why);
    if (!why.empty()) {
        out.issues.push_back((why.rfind("lock violation", 0) == 0 ? std::string("orch.songtool.locked: ") : std::string("orch.songtool.change: ")) + why);
        return out;
    }
    if (req.value().kind == ChangeKind::Transaction) {
        auto dry = detail::dryRun(base.project, req.value().transaction);
        if (dry.ok) out.result = std::move(dry.project);
    } else if (req.value().plan) {
        auto dry = detail::planDryRun(base.project, *req.value().plan, req.value().seed.value_or(1));
        if (dry.ok) out.result = std::move(dry.project);
    }
    out.request = std::move(req).take();
    return out;
}

Json describe(const Footprint& f) {
    Json a = Json::array();
    const auto d = f.describe();
    for (std::size_t i = 0; i < d.size() && i < 40; ++i) a.push(Json(d[i]));
    return a;
}

// ---- MG-1227: drafts under the statistics-only scope ----
// A model can send the same question again and again with another guess. Every answer below is therefore worked out from
// the draft and from songWithoutNotes() only: two songs that differ only in their notes always get the same answer.

constexpr const char* kCheckedWithoutNotes =
    "checked without the song's notes, because this task shares statistics only: whether the change alters a note, and any conflict with a "
    "locked note, is not reported; the person's review checks the change against the whole song and may still refuse it";

// What went wrong, in general words: no plan path, note id or pitch.
std::string generalIssue(const std::string& code) {
    auto is = [&](std::initializer_list<const char*> codes) { return std::any_of(codes.begin(), codes.end(), [&](const char* c) { return code == c; }); };
    if (is({"mgl.tx.locked_track", "mgl.tx.locked_section", "mgl.tx.locked_chord"}))
        return "orch.songtool.locked: the change touches a locked track, section or chord";
    if (is({"mgl.tx.unknown_track", "mgl.tx.unknown_theme", "mgl.tx.unknown_harmony", "mgl.tx.unknown_section"}))
        return "orch.songtool.change: the change names a track, theme, harmony or section the song does not have";
    if (is({"mgl.tx.bar_range", "mgl.tx.inactive_section"}))
        return "orch.songtool.change: the change names bars or a section where it cannot be applied";
    if (code == "mgl.tx.no_engine") return "orch.songtool.change: the track has no generator in that section; set its engine first";
    if (is({"mgl.tx.range", "mgl.tx.argument"})) return "orch.songtool.change: a value of the change is missing or outside its allowed range";
    return "orch.songtool.change: the change does not compile with this song";
}

// Themes and harmonies have typed names, which can hold notes. A model gets and uses neutral handles instead.
std::string handleOf(const char* what, std::size_t index) { return std::string(what) + "_" + std::to_string(index + 1); }

template <typename Statements>
bool handleToName(const char* what, const Statements& statements, std::string& name) {
    for (std::size_t i = 0; i < statements.size(); ++i)
        if (name == handleOf(what, i)) {
            name = statements[i].name;
            return true;
        }
    return false;
}

// The handles with what is needed to choose one: the tracks of a theme, the bars and sections of a harmony.
void addHandles(Json& summary, const mgl::Document& plan) {
    Json themes = Json::array();
    for (std::size_t i = 0; i < plan.themes.size(); ++i) {
        Json x = Json::object();
        x["name"] = Json(handleOf("theme", i));
        Json tracks = Json::array();
        for (const auto& t : plan.tracks)
            if (t.theme == plan.themes[i].name) tracks.push(Json(t.name));
        x["tracks"] = tracks;
        themes.push(x);
    }
    Json harmonies = Json::array();
    for (std::size_t i = 0; i < plan.harmonies.size(); ++i) {
        Json x = Json::object();
        x["name"] = Json(handleOf("harmony", i));
        x["bars"] = Json(static_cast<std::int64_t>(mgl::expandHarmonyBars(plan.harmonies[i]).size()));
        Json in = Json::array();
        for (const auto& s : plan.sections)
            if (s.harmony.value_or("main") == plan.harmonies[i].name) in.push(Json(s.name));
        x["sections"] = in;
        harmonies.push(x);
    }
    summary["themes"] = themes;
    summary["harmonies"] = harmonies;
}

struct NotelessCheck {
    std::optional<ChangeRequest> request;  // set when nothing was found
    std::vector<std::string> issues;
    Json regions = Json::array();  // what the change addresses: [{what, track?, from_bar, to_bar}]
};

NotelessCheck checkWithoutNotes(const Snapshot& base, const std::string& role, std::string_view kind, const std::string& text) {
    NotelessCheck out;
    auto req = parseDraftChange(base, role, kind, text);  // its errors are about the draft text alone
    if (!req.ok()) {
        out.issues.push_back(req.error().code + ": " + req.error().message);
        return out;
    }
    const mgl::Project song = songWithoutNotes(base.project);
    const int bars = std::max(1, song.score.totalBars());
    auto region = [&](const char* what, const std::string& track, int from, int to) {
        Json r = Json::object();
        r["what"] = Json(what);
        if (!track.empty()) r["track"] = Json(track);
        r["from_bar"] = Json(from);
        r["to_bar"] = Json(to);
        if (out.regions.size() < 40) out.regions.push(r);
    };
    if (req.value().kind == ChangeKind::PlanRevision) {
        const auto dry = detail::planDryRun(song, *req.value().plan, req.value().seed.value_or(1));
        if (!dry.ok) {
            out.issues.push_back(generalIssue(dry.locks.empty() ? "mgl.compile" : "mgl.tx.locked_track"));
            return out;
        }
        region("song", "", 1, std::max(1, dry.project.score.totalBars()));
        out.request = std::move(req).take();
        return out;
    }
    for (auto& op : req.value().transaction.ops)
        if ((op.kind == mgl::TxOpKind::ReplaceMotif && !handleToName("theme", song.plan.themes, op.theme)) ||
            (op.kind == mgl::TxOpKind::ReviseChord && !handleToName("harmony", song.plan.harmonies, op.harmony))) {
            out.issues.push_back(generalIssue("mgl.tx.unknown_theme"));
            return out;
        }
    mgl::Transaction tx = req.value().transaction;
    tx.baseRevision = mgl::revisionOf(song);
    mgl::Project changed = song;
    const auto receipt = mgl::applyTransaction(changed, tx);
    if (!receipt.ok) {
        out.issues.push_back(generalIssue(receipt.diagnostics.empty() ? std::string() : receipt.diagnostics.front().code));
        return out;
    }
    if (!lockViolations(song.score, changed.score).empty()) {
        out.issues.push_back(generalIssue("mgl.tx.locked_track"));
        return out;
    }
    const auto planned = mgl::previewTransaction(song, tx);
    for (const auto& c : planned.changes)
        if (c.kind == "retile" || c.kind == "regenerate") region("notes", c.track, barOf(song.score, c.start), barOf(song.score, std::max(c.start, c.end - 1)));
    for (const auto& op : tx.ops)
        if (op.kind == mgl::TxOpKind::AdjustTrack) region("track", op.track, 1, bars);
    for (const int b : footprintBetween(song, changed).chordBars) region("chords", "", b, b);
    out.request = std::move(req).take();
    return out;
}

ai::ToolOutcome checkDraftWithoutNotes(const Json& in, const SongToolTarget& t, const std::string& kind) {
    const auto c = checkWithoutNotes(*t.snapshot, t.role, kind, in["draft"].asString());
    Json j = Json::object();
    j["kind"] = Json(kind);
    j["accepted"] = Json(c.issues.empty());
    Json issues = Json::array();
    for (const auto& i : c.issues) issues.push(Json(i));
    j["issues"] = issues;
    if (c.issues.empty()) j["regions"] = c.regions;
    j["note"] = Json(kCheckedWithoutNotes);
    return ok(j);
}

ai::ToolOutcome checkDraft(const Json& in, const SongToolTarget& t) {
    const Snapshot& base = *t.snapshot;
    const std::string kind = in["kind"].asString();
    Json j = Json::object();
    j["kind"] = Json(kind);
    Json issues = Json::array();
    if (kind == "answer") {
        Json::Limits lim;
        lim.maxBytes = 64 * 1024;
        lim.maxDepth = 16;
        lim.maxElements = 10000;
        auto parsed = Json::parse(in["draft"].asString(), lim);
        std::vector<std::string> found;
        if (!parsed.ok() || !parsed.value().isObject()) {
            found.push_back("orch.songtool.answer: the draft answer is not one JSON object");
        } else {
            if (t.answerSchema)
                if (auto v = ai::validateJsonSchema(parsed.value(), *t.answerSchema))
                    found.push_back("orch.songtool.answer " + (v->path.empty() ? std::string("/") : v->path) + ": " + v->message);
            referenceIssues(parsed.value(), base.project.score, found, "");
        }
        for (std::size_t i = 0; i < found.size() && i < kSongToolMaxIssues; ++i) issues.push(Json(found[i]));
        j["accepted"] = Json(found.empty());
        j["issues"] = issues;
        if (!t.answerSchema) j["note"] = Json("no answer shape is known for this request; only bars and tracks were checked");
        return ok(j);
    }
    if (kind != "transaction" && kind != "plan") return err("orch.songtool.input", "kind must be answer, transaction or plan");
    if (t.scope == ContentScope::StatisticsOnly) return checkDraftWithoutNotes(in, t, kind);
    auto c = checkChange(base, t.role, kind, in["draft"].asString());
    for (std::size_t i = 0; i < c.issues.size() && i < kSongToolMaxIssues; ++i) issues.push(Json(c.issues[i]));
    j["accepted"] = Json(c.issues.empty());
    j["issues"] = issues;
    if (c.issues.empty()) {
        j["footprint"] = describe(c.footprint);
        const std::string family = in["family"].asString();
        if (!family.empty() && c.result) {
            const auto before = analysis::computeSymbolicMetrics(base.project.score);
            const auto after = analysis::computeSymbolicMetrics(c.result->score);
            const auto bv = familyValues(before, family), av = familyValues(after, family);
            Json ms = Json::array();
            for (const auto& [id, v] : av) {
                Json x = Json::object();
                x["id"] = Json(id);
                if (!v->unknown && std::isfinite(v->value)) x["with_change"] = Json(v->value);
                if (auto it = bv.find(id); it != bv.end() && !it->second->unknown && std::isfinite(it->second->value))
                    x["without_change"] = Json(it->second->value);
                ms.push(x);
            }
            j["family"] = Json(family);
            j["metrics"] = ms;
            if (av.empty()) j["available_families"] = familiesOf(after);
            j["aesthetic_judgement"] = Json(false);
        }
    }
    return ok(j);
}

ai::ToolOutcome propose(const Json& in, const SongToolTarget& t) {
    if (!t.propose) return err("orch.songtool.unavailable", "proposals are not taken in this context");
    const std::string kind = in["kind"].asString();
    if (kind != "transaction" && kind != "plan") return err("orch.songtool.input", "kind must be transaction or plan");
    std::string reason = in["reason"].asString();
    if (reason.empty()) return err("orch.songtool.input", "give a one-line reason");
    if (reason.size() > 500) reason.resize(500);
    if (t.scope == ContentScope::StatisticsOnly && kind == "plan")
        return {false, "orch.songtool.change: refused, nothing staged: this task shares statistics only, and a complete plan would replace a song you "
                       "cannot see; propose an MGL patch instead"};
    if (t.scope == ContentScope::StatisticsOnly) {  // MG-1227: staged after the check without notes; the review decides
        auto c = checkWithoutNotes(*t.snapshot, t.role, kind, in["change"].asString());
        if (!c.request) return {false, "refused, nothing staged: " + (c.issues.empty() ? std::string("the change cannot be applied") : c.issues.front())};
        c.request->rationale = reason;
        auto receipt = t.propose(ProposedChange{*c.request, reason, Footprint{}});
        if (!receipt.ok()) return err(receipt.error().code, receipt.error().message);
        Json j = Json::object();
        for (const auto& [k, v] : receipt.value().asObject())
            if (k != "footprint") j[k] = v;
        j["regions"] = c.regions;
        j["checked"] = Json(kCheckedWithoutNotes);
        return ok(j);
    }
    auto c = checkChange(*t.snapshot, t.role, kind, in["change"].asString());
    if (!c.issues.empty() || !c.request) {
        std::string all;
        for (std::size_t i = 0; i < c.issues.size() && i < 4; ++i) all += (i ? "; " : "") + c.issues[i];
        return {false, "refused, nothing staged: " + all};
    }
    c.request->rationale = reason;
    auto receipt = t.propose(ProposedChange{*c.request, reason, c.footprint});
    if (!receipt.ok()) return err(receipt.error().code, receipt.error().message);
    return ok(receipt.value());
}

}  // namespace

mgl::Project songWithoutNotes(const mgl::Project& song) {
    mgl::Project p = song;
    for (auto& t : p.score.tracks) {
        t.notes.clear();
        t.controls.clear();
    }
    for (auto& m : p.score.motifs) {
        m.degrees.clear();
        m.durations.clear();
        m.provenance.clear();
    }
    for (auto& t : p.plan.themes) {
        t.from.reset();
        t.intervals.reset();
        t.transforms.clear();
        t.development.reset();
        t.motif = {"C4"};
        t.rhythm = {mgl::Duration::parse("1/4").value()};
    }
    for (auto& ph : p.plan.phrases)
        for (auto& item : ph.items) item.transforms.clear();
    p.plan.patches.clear();
    return p;
}

const std::vector<SongToolSpec>& songToolSpecs() {
    static const std::vector<SongToolSpec> specs = buildSpecs();
    return specs;
}

const SongToolSpec* findSongTool(std::string_view name) {
    for (const auto& s : songToolSpecs())
        if (s.name == name) return &s;
    return nullptr;
}

std::string songToolProviderName(std::string_view name) {
    std::string out(name);
    std::replace(out.begin(), out.end(), '.', '_');
    return out;
}

Result<ChangeRequest> parseDraftChange(const Snapshot& base, const std::string& role, std::string_view kind, const std::string& text) {
    auto bad = [](std::string m) { return Result<ChangeRequest>::fail("orch.songtool.change", std::move(m)); };
    if (kind == "transaction") {
        auto j = Json::parse(text);
        if (!j.ok() || !j.value().isObject()) return bad("the MGL patch is not a JSON object");
        Json patch = j.value();
        patch["mgl_patch"] = Json(mgl::kPatchFormatVersion);
        patch["base_revision"] = Json(base.contentRevision);
        auto tx = mgl::loadTransactionJson(patch.dump());
        if (!tx.ok()) {
            std::string m = "the MGL patch is invalid";
            if (!tx.diagnostics.empty()) m += ": [" + tx.diagnostics.front().code + "] " + tx.diagnostics.front().message;
            return bad(m);
        }
        ChangeRequest r = requestOn(base, role, ChangeKind::Transaction);
        r.transaction = std::move(*tx.transaction);
        r.transaction.baseRevision = base.contentRevision;
        return r;
    }
    if (kind == "plan") {
        auto p = mgl::parseText(text);
        if (!p.ok()) {
            std::string m = "the MGL plan does not parse";
            if (!p.diagnostics.empty()) m += ": [" + p.diagnostics.front().code + "] " + p.diagnostics.front().message;
            return bad(m);
        }
        ChangeRequest r = requestOn(base, role, ChangeKind::PlanRevision);
        r.plan = std::move(*p.document);
        r.seed = base.project.score.seed ? base.project.score.seed : 1;
        return r;
    }
    return bad("kind must be transaction or plan");
}

ai::ToolOutcome runSongTool(std::string_view name, const Json& input, const SongToolTarget& t) {
    if (!t.snapshot) return err("orch.songtool.unavailable", "no song version is bound");
    const Composition& c = t.snapshot->project.score;
    if (t.scope == ContentScope::StatisticsOnly && isWithheldTool(name))
        return err("orch.songtool.unavailable", "this task shares statistics only; the song's notes, plan and motifs are not given out");
    if (name == "song.summary") {
        Json s = summary(c);
        if (t.scope == ContentScope::StatisticsOnly) addHandles(s, t.snapshot->project.plan);
        return ok(s);
    }
    if (name == "song.sections") return ok(sections(c));
    if (name == "song.notes") return notes(input, c);
    if (name == "song.harmony") return harmony(input, c);
    if (name == "song.motifs") return ok(motifs(c));
    if (name == "song.plan") return plan(t.snapshot->project);
    if (name == "song.metrics") return metrics(input, c);
    if (name == kDraftCheckTool) return checkDraft(input, t);
    if (name == kSessionProposeTool) return propose(input, t);
    return err("orch.songtool.unknown", "no song tool '" + std::string(name) + "'");
}

ai::ClientTool songClientTool(const SongToolSpec& spec, SongToolTarget target) {
    ai::ClientTool tool;
    tool.definition.name = songToolProviderName(spec.name);
    tool.definition.description = spec.description;
    if (target.scope == ContentScope::StatisticsOnly) {  // MG-1227: say what this scope's answers leave out
        if (spec.name == "song.summary")
            tool.definition.description += " Themes and harmonies of the plan are listed under neutral names (theme_1, harmony_1) for use in a patch.";
        else if (spec.name == kDraftCheckTool)
            tool.definition.description =
                "Check a draft before you give it: kind 'transaction' (an MGL patch object with ops replace_motif, revise_chord, "
                "regenerate_phrase, adjust_track) or 'plan' (a complete MGL plan text) is checked against the song's structure and its "
                "locked tracks, sections and chords; kind 'answer' checks your final JSON answer against its required shape and that its "
                "bars and tracks exist. In a patch, name themes and harmonies as song_summary lists them (theme_1, harmony_1). "
                "This task shares statistics only: notes, locked notes and metrics of the draft are not "
                "reported, so leave family empty. Nothing is stored or changed.";
        else if (spec.name == kSessionProposeTool)
            tool.definition.description =
                "Stage a change as your proposal: kind 'transaction' (an MGL patch object). Name themes and harmonies as song_summary "
                "lists them (theme_1, harmony_1). Kind 'plan' is refused: a complete plan would replace a song you cannot see. "
                "The patch is checked like song_check_draft, without the song's notes, and then waits for the review and the person's "
                "approval in the session; it never changes the song by itself.";
    }
    tool.definition.inputSchema = spec.inputSchema;
    tool.definition.strict = true;
    const std::string name = spec.name;
    tool.handler = [name, target = std::move(target)](const Json& input) { return runSongTool(name, input, target); };
    return tool;
}

}  // namespace mg::orch
