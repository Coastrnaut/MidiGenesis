// Song tools (MG-611). See include/midigenesis/orchestration/song_tools.h and
// specs/611-mg-611-role-tool-sets-and-tool-use-prompting/contracts/role-tool-use.md.
#include "midigenesis/orchestration/song_tools.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <map>
#include <set>

#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/sent_names.h"
#include "midigenesis/ai/structured.h"
#include "midigenesis/analysis/calibration.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/playing_report.h"
#include "midigenesis/core/lanes.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/text.h"
#include "midigenesis/mgl/chart.h"
#include "midigenesis/mgl/chart_text.h"
#include "midigenesis/orchestration/chart_patch.h"
#include "midigenesis/orchestration/role.h"
#include "midigenesis/workspace/chart_project.h"
#include "midigenesis/mgl/format.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/preview.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/lock_check.h"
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
        // MG-3601 (design v2: chart excerpt and readback merged into one chart_read, and lane_info).
        {"chart.read", C::Read, A::Both,
         "Read the MG Chart of the current song version: one section (its SECTION block and the PAT blocks it uses) or the whole "
         "chart as text, the SHA-256 of the source and of each block (for chart_patch), and a readback per lane over the section's "
         "bars: lane id, notes, bars with notes, velocity low/mean/high, mean length in ticks, pitch range, locked notes. Read only.",
         strictObject({{"section", typed("string", "a section name of the chart, or an empty string for the whole song")}})},
        {"lane.info", C::Read, A::Both,
         "Describe the lanes (tracks) of the current song version: stable id, name, chart lane code and kind, channel, program, "
         "lock, notes, the pitch range the song uses and the voices the chart dialect writes on the lane (drum names on drum "
         "lanes). The loaded instrument's playable range is not known here and is reported as unknown. Read only.",
         strictObject({{"lane", typed("string", "a lane code (e.g. BASS), a track name or id:<n>, or an empty string for every lane")}})},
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

// `name` is the sent name of the track asked for.
ai::ToolOutcome notes(const Json& in, const Composition& c, const std::string& name) {
    int from = 0, to = 0;
    std::string why;
    if (!barRange(in, c, from, to, why)) return err("orch.songtool.range", why);
    const Tick t0 = c.timeMap.barToTick(from - 1), t1 = c.timeMap.barToTick(to);
    for (const auto& t : c.tracks) {
        if (t.name != name) continue;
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
        if (ch.estimated) x["estimated"] = Json(true);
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

// TRACK, FOLLOW TRACK and PATCH TRACK are bare identifiers. The display name
// sent by song.summary can contain spaces and cannot safely occupy these slots.
template <typename Doc, typename F>
void visitPlanTracks(Doc& doc, F visit) {
    for (auto& t : doc.tracks) {
        visit(t.name);
        if (t.follow && t.follow->kind == mgl::FollowKind::Track) visit(t.follow->target);
    }
    for (auto& patch : doc.patches) visit(patch.track);
}

constexpr std::size_t kShortNameBytes = 3;  // below this the privacy layer cannot tell a name from a word

struct PlanNames {
    std::map<std::string, std::string> sent, original;

    // With `withheld` (MG-4315) names of one or two letters get an alias too. They come last: the other aliases stay the same.
    explicit PlanNames(const mgl::Project& p, bool withheld = true) {
        std::set<std::string> taken;
        for (const auto& t : p.score.tracks) taken.insert(t.name);
        const auto& plan = p.plan;
        visitPlanTracks(plan, [&](const std::string& name) { taken.insert(name); });
        int next = 1;
        const auto plain = [](const std::string& name) { return mgl::isIdentifier(name) && ai::nameForProvider(name, ai::PrivacyPolicy{}) == name; };
        const auto add = [&](const std::string& name) {
            if (sent.count(name)) return;
            std::string alias;
            do { alias = "mg_track_" + std::to_string(next++); } while (!taken.insert(alias).second);
            sent.emplace(name, alias);
            original.emplace(alias, name);
        };
        visitPlanTracks(plan, [&](const std::string& name) { if (!plain(name)) add(name); });
        if (withheld) visitPlanTracks(plan, [&](const std::string& name) { if (name.size() < kShortNameBytes) add(name); });
    }

    void restore(std::string& name) const {
        if (auto i = original.find(name); i != original.end()) name = i->second;
    }
};

ai::ToolOutcome plan(const mgl::Project& p, bool withheld) {
    Json j = Json::object();
    if (p.plan.sections.empty() && p.plan.tracks.empty()) {
        j["plan"] = Json("");
        j["note"] = Json("this song version has no MGL plan; MGL patches and plan revisions cannot be applied to it");
        return ok(j);
    }
    const PlanNames names(p, withheld);
    auto doc = p.plan;
    visitPlanTracks(doc, [&](std::string& name) {
        if (auto i = names.sent.find(name); i != names.sent.end()) name = i->second;
    });
    auto f = mgl::formatText(doc);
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

constexpr const char* kPlayingFamily = "playing";

ai::ToolOutcome metrics(const Json& in, const Composition& c) {
    const std::string family = in["family"].asString();
    Json j = Json::object();
    j["family"] = Json(family);
    if (family == kPlayingFamily) {  // MG-3056: a report of its own, not a registered metric
        j["playing"] = analysis::playingReportToJson(analysis::playingReport(c));
        j["aesthetic_judgement"] = Json(false);
        return ok(j);
    }
    const auto all = analysis::computeSymbolicMetrics(c);
    const auto vals = familyValues(all, family);
    if (vals.empty()) {
        j["metrics"] = Json::array();
        j["available_families"] = familiesOf(all);
        j["available_families"].push(Json(kPlayingFamily));
        return {false, "orch.songtool.family: unknown metric family '" + family + "'; available: " + j["available_families"].dump()};
    }
    Json rows = Json::array();
    for (const auto& [id, v] : vals) rows.push(metricRow(*v));
    j["metrics"] = rows;
    j["aesthetic_judgement"] = Json(false);
    return ok(j);
}

// Every "bar" number and "track"/"tracks" name in an answer must exist in the song.
void referenceIssues(const Json& node, const Composition& c, const PlanNames& planNames, const ai::SentTrackNames& trackNames,
                     const ToolTrackNames& shown,
                     std::vector<std::string>& issues, const std::string& path) {
    if (issues.size() >= kSongToolMaxIssues) return;
    if (node.isArray()) {
        std::size_t i = 0;
        for (const auto& x : node.asArray()) referenceIssues(x, c, planNames, trackNames, shown, issues, path + "/" + std::to_string(i++));
        return;
    }
    if (!node.isObject()) return;
    const int total = c.totalBars();
    for (const auto& [k, v] : node.asObject()) {
        const std::string p = path + "/" + k;
        if ((k == "bar" || k == "from_bar" || k == "to_bar" || k == "start_bar") && v.isInt() && (v.asInt() < 1 || v.asInt() > std::max(1, total)))
            issues.push_back("orch.songtool.answer " + p + ": bar " + std::to_string(v.asInt()) + " is outside 1.." + std::to_string(std::max(1, total)));
        auto trackKnown = [&](std::string name) {
            if (name.empty()) return true;
            planNames.restore(name);
            shown.restore(name);
            return !trackNames.tracksNamed(name).empty();
        };
        if (k == "track" && v.isString() && !trackKnown(v.asString()))
            issues.push_back("orch.songtool.answer " + p + ": no track named '" + v.asString() + "'");
        if (k == "tracks" && v.isArray())
            for (const auto& t : v.asArray())
                if (t.isString() && !trackKnown(t.asString())) issues.push_back("orch.songtool.answer " + p + ": no track named '" + t.asString() + "'");
        referenceIssues(v, c, planNames, trackNames, shown, issues, p);
    }
}

struct ChangeCheck {
    std::optional<ChangeRequest> request;
    std::vector<std::string> issues;
    Footprint footprint;
    std::optional<mgl::Project> result;
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: in the new notes of `result`
};

// MG-4315: why a change is refused, worked out on a copy of the song whose tracks have their shown names, so that no text is made
// from a name that is not shown. `why` stays when the names of the song are the shown ones.
std::string refusalForModel(const Snapshot& base, ChangeRequest r, const ToolTrackNames& names, std::string why) {
    if (names.sameAsSong()) return why;
    Snapshot named = base;
    const auto show = [&](std::string& name) { names.show(name); };
    visitPlanTracks(named.project.plan, show);
    for (std::size_t i = 0; i < named.project.score.tracks.size(); ++i) named.project.score.tracks[i].name = names.at(i);
    for (auto& op : r.transaction.ops) names.show(op.track);
    if (r.plan) visitPlanTracks(*r.plan, show);
    std::string shown;
    (void)footprintOf(named, r, &shown);
    return shown.empty() ? "the change cannot be applied to this song" : shown;
}

ChangeCheck checkChange(const Snapshot& base, const std::string& role, std::string_view kind, const std::string& text, const ToolTrackNames& names) {
    ChangeCheck out;
    auto req = parseDraftChange(base, role, kind, text);
    if (!req.ok()) {
        out.issues.push_back(req.error().code + ": " + req.error().message);
        return out;
    }
    std::string why;
    out.footprint = footprintOf(base, req.value(), &why);
    if (!why.empty()) {
        why = refusalForModel(base, req.value(), names, std::move(why));
        out.issues.push_back((why.rfind("lock violation", 0) == 0 ? std::string("orch.songtool.locked: ") : std::string("orch.songtool.change: ")) + why);
        return out;
    }
    if (req.value().kind == ChangeKind::Transaction) {
        auto dry = detail::dryRun(base.project, req.value().transaction);
        out.engineSwaps = std::move(dry.engineSwaps);
        if (dry.ok) out.result = std::move(dry.project);
    } else if (req.value().plan) {
        auto dry = detail::planDryRun(base.project, *req.value().plan, req.value().seed.value_or(1));
        out.engineSwaps = std::move(dry.engineSwaps);
        if (dry.ok) out.result = std::move(dry.project);
    }
    for (auto& s : out.engineSwaps) names.show(s.track);
    out.request = std::move(req).take();
    return out;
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

struct NotelessCheck {
    std::optional<ChangeRequest> request;  // set when nothing was found
    std::vector<std::string> issues;
    Json regions = Json::array();  // what the change addresses: [{what, track?, from_bar, to_bar}]
    std::vector<gen::EngineSwap> engineSwaps;  // MG-4278: worked out without the song's notes; told without reason or pitch
};

NotelessCheck checkWithoutNotes(const Snapshot& base, const std::string& role, std::string_view kind, const std::string& text, const ToolTrackNames& names) {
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
        if (!track.empty()) r["track"] = Json(names.shownFor(track).front());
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
        out.engineSwaps = dry.engineSwaps;
        for (auto& s : out.engineSwaps) names.show(s.track);
        out.request = std::move(req).take();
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
    if (!lockViolations(song.score, changed.score).empty() || !heardOtherwiseKeys(song.score, changed.score).empty()) {
        out.issues.push_back(generalIssue("mgl.tx.locked_track"));
        return out;
    }
    out.engineSwaps = receipt.engineSwaps;
    for (auto& s : out.engineSwaps) names.show(s.track);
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
    const auto c = checkWithoutNotes(*t.snapshot, t.role, kind, in["draft"].asString(), ToolTrackNames(t.snapshot->project.score, t.namesWithheld));
    Json j = Json::object();
    j["kind"] = Json(kind);
    j["accepted"] = Json(c.issues.empty());
    Json issues = Json::array();
    for (const auto& i : c.issues) issues.push(Json(i));
    j["issues"] = issues;
    if (c.issues.empty()) {
        j["regions"] = c.regions;
        gen::addEngineSwapNames(j, c.engineSwaps);
    }
    j["note"] = Json(kCheckedWithoutNotes);
    return ok(j);
}

ai::ToolOutcome checkDraft(const Json& in, const SongToolTarget& t) {
    const Snapshot& base = *t.snapshot;
    const ToolTrackNames names(base.project.score, t.namesWithheld);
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
            referenceIssues(parsed.value(), base.project.score, PlanNames(base.project), ai::SentTrackNames(base.project.score), names, found, "");
        }
        for (std::size_t i = 0; i < found.size() && i < kSongToolMaxIssues; ++i) issues.push(Json(found[i]));
        j["accepted"] = Json(found.empty());
        j["issues"] = issues;
        if (!t.answerSchema) j["note"] = Json("no answer shape is known for this request; only bars and tracks were checked");
        return ok(j);
    }
    if (kind != "transaction" && kind != "plan") return err("orch.songtool.input", "kind must be answer, transaction or plan");
    if (t.scope == ContentScope::StatisticsOnly) return checkDraftWithoutNotes(in, t, kind);
    auto c = checkChange(base, t.role, kind, in["draft"].asString(), names);
    for (std::size_t i = 0; i < c.issues.size() && i < kSongToolMaxIssues; ++i) issues.push(Json(c.issues[i]));
    j["accepted"] = Json(c.issues.empty());
    j["issues"] = issues;
    if (c.issues.empty()) {
        j["footprint"] = footprintForModel(c.footprint, names);
        gen::addEngineSwaps(j, c.engineSwaps);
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
    // MG-2534: the role policy, independent of the tool set the role was offered; nothing reaches the sink.
    if (!roleMayPropose(t.role)) return err("orch.songtool.not_permitted", "this role does not propose changes");
    const std::string kind = in["kind"].asString();
    if (kind != "transaction" && kind != "plan") return err("orch.songtool.input", "kind must be transaction or plan");
    std::string reason = in["reason"].asString();
    if (reason.empty()) return err("orch.songtool.input", "give a one-line reason");
    if (reason.size() > 500) reason.resize(500);
    const ToolTrackNames names(t.snapshot->project.score, t.namesWithheld);
    if (t.scope == ContentScope::StatisticsOnly) {  // MG-1227: staged after the check without notes; the review decides
        auto c = checkWithoutNotes(*t.snapshot, t.role, kind, in["change"].asString(), names);
        if (!c.request) return {false, "refused, nothing staged: " + (c.issues.empty() ? std::string("the change cannot be applied") : c.issues.front())};
        c.request->rationale = reason;
        auto receipt = t.propose(ProposedChange{*c.request, reason, Footprint{}});
        if (!receipt.ok()) return err(receipt.error().code, receipt.error().message);
        Json j = Json::object();
        for (const auto& [k, v] : receipt.value().asObject())
            if (k != "footprint") j[k] = v;
        j["regions"] = c.regions;
        gen::addEngineSwapNames(j, c.engineSwaps);
        j["checked"] = Json(kCheckedWithoutNotes);
        return ok(j);
    }
    auto c = checkChange(*t.snapshot, t.role, kind, in["change"].asString(), names);
    if (!c.issues.empty() || !c.request) {
        std::string all;
        for (std::size_t i = 0; i < c.issues.size() && i < 4; ++i) all += (i ? "; " : "") + c.issues[i];
        return {false, "refused, nothing staged: " + all};
    }
    c.request->rationale = reason;
    auto receipt = t.propose(ProposedChange{*c.request, reason, c.footprint});
    if (!receipt.ok()) return err(receipt.error().code, receipt.error().message);
    Json answer = receipt.value();
    gen::addEngineSwaps(answer, c.engineSwaps);
    return ok(answer);
}

// ---- MG-3601: chart.read and lane.info ----
// The chart lane code of a track: the dialect lane whose track name it has ("" when none or not a chart song).
std::string laneCodeOf(const chart::DialectInfo* info, const Track& t) {
    if (!info) return "";
    for (const auto& l : info->lanes)
        if (l.trackName == t.name) return l.code;
    return "";
}
const chart::DialectInfo* dialectOf(const Composition& song) {
    const auto d = song.metadata.find(ws::chartproj::kDialectKey);
    if (d == song.metadata.end()) return nullptr;
    const auto dialect = chart::dialectFromName(d->second);
    return dialect ? &chart::dialectInfo(*dialect) : nullptr;
}
// The voices the chart reader writes on a lane: drum names on drum lanes, mute/open on guitars, the anvil sizes on the
// lanes the industrial ANVIL part covers, main elsewhere.
Json voicesOf(const chart::DialectInfo& info, const std::string& code) {
    Json v = Json::array();
    const std::string kind = info.kindOf(code);
    if (kind == "drums") {
        for (const auto& [name, pitch] : info.drums)
            if (info.drumLaneOfName(name) == code) v.push(Json(name));
        return v;
    }
    if (kind == "guitar") {
        v.push(Json("mute"));
        v.push(Json("open"));
        return v;
    }
    v.push(Json("main"));
    if (!info.funk())
        for (const auto& c : info.covers("ANVIL"))
            if (c == code)
                for (const char* s : {"large", "small", "far"}) v.push(Json(s));
    return v;
}

ai::ToolOutcome chartRead(const Json& in, const Composition& song, const Composition& c) {
    const auto src = ws::chartproj::chartSourceOf(song);
    const chart::DialectInfo* info = dialectOf(song);
    if (!src.ok() || !info) return err("orch.songtool.chart", "this song version is not an MG Chart song (no kept chart source and dialect)");
    const std::string& text = src.value();
    chart::ChartDocument doc = chart::readChart(text, info->dialect);
    const std::string want = in["section"].asString();
    // Bar ranges (0-based, half-open) of the asked section's occurrences, in the chart's section order.
    std::vector<std::pair<int, int>> ranges;
    std::vector<const chart::Section*> chosen;
    int bar = 0;
    std::string names;
    for (const auto& s : doc.sections) {
        if (want.empty() || s.name == want) {
            ranges.push_back({bar, bar + s.bars});
            chosen.push_back(&s);
        }
        names += (names.empty() ? "" : ", ") + plainChartName(s.name);
        bar += s.bars;
    }
    if (!want.empty() && chosen.empty())
        return err("orch.songtool.chart", "no section '" + plainChartName(want) + "'; sections: " + plainChartName(names));
    // The excerpt: the whole source, or the section's SECTION blocks and the PAT blocks they use (source order).
    const auto spans = chartpatch::blocksOf(text, info->dialect);
    std::set<std::string> used;
    for (const auto* s : chosen)
        for (const auto& u : s->uses) used.insert(u.pattern);
    Json blocks = Json::array();
    std::string excerpt;
    for (const auto& b : spans) {
        const bool take = want.empty() || (b.ref.kind == "SECTION" && b.ref.name == want) || (b.ref.kind == "PAT" && used.count(b.ref.name));
        if (!take) continue;
        const std::string bt = chartpatch::blockText(text, b);
        Json x = Json::object();
        x["kind"] = Json(b.ref.kind);
        x["name"] = Json(plainChartName(b.ref.name));
        x["line"] = Json(b.firstLine);
        x["sha256"] = Json(sha256Hex(bt));
        blocks.push(x);
        if (!want.empty()) excerpt += (excerpt.empty() ? "" : "\n\n") + bt;
    }
    if (want.empty()) excerpt = text;
    excerpt = plainChartText(excerpt);  // MG-3551: comments dropped, plain redacted lines; the notes stay
    const bool cut = excerpt.size() > kSongToolMaxChartBytes;
    if (cut) excerpt.resize(kSongToolMaxChartBytes);
    // Readback per lane over the chosen bars.
    std::vector<std::pair<Tick, Tick>> ticks;
    int barsIn = 0;
    for (const auto& [a, b] : ranges) {
        ticks.push_back({song.timeMap.barToTick(a), song.timeMap.barToTick(b)});
        barsIn += b - a;
    }
    auto inRange = [&](Tick t) {
        for (const auto& [a, b] : ticks)
            if (t >= a && t < b) return true;
        return false;
    };
    Json lanes = Json::array();
    int lockedLanes = 0, lockedNotes = 0;
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        const Track& t = song.tracks[i];
        int n = 0, lockedHere = 0, vlo = 128, vhi = 0, plo = 128, phi = -1;
        double vsum = 0, lsum = 0;
        std::set<int> bars;
        for (const auto& note : t.notes) {
            if (!inRange(note.start)) continue;
            ++n;
            vsum += note.velocity;
            lsum += static_cast<double>(note.duration);
            vlo = std::min(vlo, note.velocity);
            vhi = std::max(vhi, note.velocity);
            plo = std::min(plo, note.pitch);
            phi = std::max(phi, note.pitch);
            lockedHere += note.locked ? 1 : 0;
            bars.insert(song.timeMap.tickToBar(note.start).bar);
        }
        lockedLanes += t.locked ? 1 : 0;
        lockedNotes += lockedHere;
        Json x = Json::object();
        x["id"] = Json(static_cast<std::int64_t>(t.id));
        x["name"] = Json(i < c.tracks.size() ? c.tracks[i].name : t.name);
        x["code"] = Json(laneCodeOf(info, t));
        x["notes"] = Json(n);
        x["bars_with_notes"] = Json(static_cast<std::int64_t>(bars.size()));
        x["velocity_low"] = Json(n ? vlo : -1);
        x["velocity_mean"] = Json(n ? std::round(vsum / n * 10.0) / 10.0 : -1.0);
        x["velocity_high"] = Json(n ? vhi : -1);
        x["length_mean_ticks"] = Json(n ? std::round(lsum / n * 10.0) / 10.0 : -1.0);
        x["pitch_low"] = Json(n ? plo : -1);
        x["pitch_high"] = Json(n ? phi : -1);
        x["locked_notes"] = Json(lockedHere);
        x["locked"] = Json(t.locked);
        lanes.push(x);
    }
    Json j = Json::object();
    j["dialect"] = Json(std::string(chart::dialectName(info->dialect)));
    j["section"] = Json(plainChartName(want));
    j["source_sha256"] = Json(sha256Hex(text));
    j["excerpt"] = Json(excerpt);
    j["truncated"] = Json(cut);
    j["blocks"] = blocks;
    j["tempo"] = Json(doc.tempo);
    j["metre"] = Json(std::to_string(doc.metre.num) + "/" + std::to_string(doc.metre.den));
    if (info->funk()) {
        double swing = doc.swing;
        if (!want.empty() && !chosen.empty() && chosen.front()->swing) swing = *chosen.front()->swing;
        j["swing"] = Json(swing);
    }
    j["bars"] = Json(barsIn);
    j["occurrences"] = Json(static_cast<std::int64_t>(ranges.size()));
    j["locked_lanes"] = Json(lockedLanes);
    j["locked_notes"] = Json(lockedNotes);
    j["lanes"] = lanes;
    return ok(j);
}

ai::ToolOutcome laneInfo(const Json& in, const Composition& song, const Composition& c) {
    const chart::DialectInfo* info = dialectOf(song);
    const std::string ref = in["lane"].asString();
    std::vector<std::size_t> pick;
    if (ref.empty()) {
        for (std::size_t i = 0; i < song.tracks.size(); ++i) pick.push_back(i);
    } else {
        for (std::size_t i = 0; i < song.tracks.size() && info; ++i)
            if (laneCodeOf(info, song.tracks[i]) == ref) pick.push_back(i);
        if (pick.empty()) {
            auto found = findLane(c, ref);  // the names the model was shown, or id:<n>
            if (!found.ok()) return err(found.error().code, found.error().message);
            pick.push_back(found.value());
        }
    }
    Json lanes = Json::array();
    for (std::size_t i : pick) {
        const Track& t = song.tracks[i];
        const std::string code = laneCodeOf(info, t);
        int lo = 128, hi = -1;
        for (const auto& n : t.notes) {
            lo = std::min(lo, n.pitch);
            hi = std::max(hi, n.pitch);
        }
        Json x = Json::object();
        x["id"] = Json(static_cast<std::int64_t>(t.id));
        x["name"] = Json(i < c.tracks.size() ? c.tracks[i].name : t.name);
        x["code"] = Json(code);
        x["kind"] = Json(info && !code.empty() ? info->kindOf(code) : std::string());
        x["role"] = Json(roleName(t.role));
        x["channel"] = Json(t.channel);
        x["program"] = Json(t.program);
        x["locked"] = Json(t.locked);
        x["notes"] = Json(static_cast<std::int64_t>(t.notes.size()));
        x["used_low"] = Json(hi < 0 ? -1 : lo);
        x["used_high"] = Json(hi);
        x["voices"] = info && !code.empty() ? voicesOf(*info, code) : Json::array();
        x["kit_range"] = Json("unknown");
        lanes.push(x);
    }
    Json j = Json::object();
    j["dialect"] = Json(info ? std::string(chart::dialectName(info->dialect)) : std::string());
    j["lanes"] = lanes;
    j["note"] = Json("kit_range is unknown: no lane manifest of the loaded instrument is bound; unknown is never a pass");
    return ok(j);
}

}  // namespace

ToolTrackNames::ToolTrackNames(const Composition& song, bool withheld) {
    const ai::SentTrackNames sent(song);
    const auto aliases = ai::trackAliasNames(song);
    const auto isTrack = [&](const std::string& alias) {
        return std::any_of(song.tracks.begin(), song.tracks.end(), [&](const Track& t) {
            return std::equal(t.name.begin(), t.name.end(), alias.begin(), alias.end(),
                              [](char a, char b) { return std::tolower(static_cast<unsigned char>(a)) == b; });
        });
    };
    for (std::size_t i = 0; i < song.tracks.size(); ++i) {
        own_.push_back(song.tracks[i].name);
        sent_.push_back(sent.at(i));
        const bool unusual = own_[i] != sent_[i] || own_[i].size() < kShortNameBytes;
        // An alias that is another track's real name would mean that track.
        alias_.push_back(unusual && !isTrack(aliases[i]) ? aliases[i] : std::string());
        shown_.push_back(withheld && !alias_[i].empty() ? alias_[i] : sent_[i]);
    }
}

std::vector<std::string> ToolTrackNames::shownFor(const std::string& songName) const {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < own_.size(); ++i)
        if (own_[i] == songName && std::find(out.begin(), out.end(), shown_[i]) == out.end()) out.push_back(shown_[i]);
    if (out.empty()) out.push_back(songName);
    return out;
}

void ToolTrackNames::restore(std::string& name) const {
    if (name.empty() || std::find(own_.begin(), own_.end(), name) != own_.end()) return;
    for (std::size_t i = 0; i < own_.size(); ++i)
        if ((sent_[i] == name || alias_[i] == name) && !own_[i].empty() && std::count(own_.begin(), own_.end(), own_[i]) == 1) {
            name = own_[i];
            return;
        }
}

Json footprintForModel(const Footprint& f, const ToolTrackNames& names) {
    Footprint shown = f;
    if (!names.sameAsSong()) {
        shown.cells.clear();
        shown.tracks.clear();
        for (const auto& [track, bar] : f.cells)
            for (const auto& name : names.shownFor(track)) shown.cells.insert({name, bar});
        for (const auto& track : f.tracks)
            for (const auto& name : names.shownFor(track)) shown.tracks.insert(name);
    }
    Json a = Json::array();
    const auto d = shown.describe();
    for (std::size_t i = 0; i < d.size() && i < 40; ++i) a.push(Json(text::oneLine(d[i])));
    return a;
}

std::string plainChartName(std::string_view name) { return ai::nameForProvider(name, ai::PrivacyPolicy{}); }

std::string plainChartText(std::string_view source) {
    std::vector<std::string> out;
    const auto lines = text::split(source, '\n');
    for (std::size_t i = 0; i < lines.size(); ++i) {
        std::string line = lines[i];
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (i + 1 == lines.size() && line.empty()) break;  // the text's own final line end
        const std::string code = text::trim(chart::py::cutComment(line));
        if (code.empty() || code[0] == '#' || code.rfind("```", 0) == 0) {
            if (text::trim(line).empty()) out.emplace_back();  // a blank line stays, a comment line goes
            continue;
        }
        std::string plain = ai::redactText(text::oneLine(code), ai::PrivacyPolicy{});
        std::string head = plain.substr(0, 4);
        for (auto& ch : head) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 'a' + 'A' : ch);
        if (head == "SONG") plain = text::cutBetweenLetters(std::move(plain), ai::kMaxNameBytes + 8);
        out.push_back(std::move(plain));
    }
    std::string joined = text::join(out, "\n");
    if (!source.empty() && source.back() == '\n') joined += '\n';
    return joined;
}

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
        const PlanNames names(base.project);
        const ToolTrackNames shown(base.project.score, true);
        for (auto& op : r.transaction.ops) {
            names.restore(op.track);
            shown.restore(op.track);
        }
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
        const PlanNames names(base.project);
        const ToolTrackNames shown(base.project.score, true);
        visitPlanTracks(*r.plan, [&](std::string& name) {
            names.restore(name);
            shown.restore(name);
        });
        r.seed = base.project.score.seed ? base.project.score.seed : 1;
        return r;
    }
    return bad("kind must be transaction or plan");
}

ai::ToolOutcome runSongTool(std::string_view name, const Json& input, const SongToolTarget& t) {
    if (!t.snapshot) return err("orch.songtool.unavailable", "no song version is bound");
    if (t.scope == ContentScope::StatisticsOnly && isWithheldTool(name))
        return err("orch.songtool.unavailable", "this task shares statistics only; the song's notes, plan and motifs are not given out");
    const Composition& song = t.snapshot->project.score;
    const ToolTrackNames shown(song, t.namesWithheld);
    const bool plain = ai::hasPlainNames(song) && shown.sameAsSong();
    Composition cleaned = plain ? Composition{} : ai::songForProvider(song);  // MG-3551: names from files as plain lines
    for (std::size_t i = 0; i < cleaned.tracks.size(); ++i) cleaned.tracks[i].name = shown.at(i);
    const Composition& c = plain ? song : cleaned;
    if (name == "song.summary") return ok(summary(c));
    if (name == "song.sections") return ok(sections(c));
    if (name == "song.notes") {
        const ai::SentTrackNames names(song);
        std::string track = input["track"].asString();
        PlanNames(t.snapshot->project).restore(track);
        shown.restore(track);
        const auto asked = names.tracksNamed(track);
        return notes(input, c, asked.empty() ? input["track"].asString() : shown.at(asked.front()));
    }
    if (name == "song.harmony") return harmony(input, c);
    if (name == "song.motifs") return ok(motifs(c));
    if (name == "song.plan") return plan(t.snapshot->project, t.namesWithheld);
    if (name == "song.metrics") return metrics(input, c);
    if (name == "chart.read") return chartRead(input, song, c);
    if (name == "lane.info") return laneInfo(input, song, c);
    if (name == kDraftCheckTool) return checkDraft(input, t);
    if (name == kSessionProposeTool) return propose(input, t);
    return err("orch.songtool.unknown", "no song tool '" + std::string(name) + "'");
}

ai::ClientTool songClientTool(const SongToolSpec& spec, SongToolTarget target) {
    ai::ClientTool tool;
    tool.definition.name = songToolProviderName(spec.name);
    tool.definition.description = spec.description;
    if (target.scope == ContentScope::StatisticsOnly) {  // MG-1227: say what this scope's answers leave out
        if (spec.name == kDraftCheckTool)
            tool.definition.description =
                "Check a draft before you give it: kind 'transaction' (an MGL patch object with ops replace_motif, revise_chord, "
                "regenerate_phrase, adjust_track) or 'plan' (a complete MGL plan text) is checked against the song's structure and its "
                "locked tracks, sections and chords; kind 'answer' checks your final JSON answer against its required shape and that its "
                "bars and tracks exist. This task shares statistics only: notes, locked notes and metrics of the draft are not "
                "reported, so leave family empty. Nothing is stored or changed.";
        else if (spec.name == kSessionProposeTool)
            tool.definition.description =
                "Stage a change as your proposal: kind 'transaction' (an MGL patch object) or 'plan' (a complete revised MGL plan text). "
                "It is checked like song_check_draft, without the song's notes, and then waits for the review and the person's "
                "approval in the session; it never changes the song by itself.";
    }
    tool.definition.inputSchema = spec.inputSchema;
    tool.definition.strict = true;
    const std::string name = spec.name;
    tool.handler = [name, target = std::move(target)](const Json& input) { return runSongTool(name, input, target); };
    return tool;
}

}  // namespace mg::orch
