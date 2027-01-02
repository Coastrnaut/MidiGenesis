// MG-186 read-only inspection tools (contract: specs/186-mg-186-read-only-inspection-tools/contracts/inspection.md).
// Score views read an open session project or one of its candidates and never change the session; catalog views read the
// built-in generator and metric registries. Every list is paged (offset/limit/total/next_offset, -1 at the end), page sizes are
// bounded by the input schemas, free text is cut to 512 bytes and every result is held to 256 KiB.
#include "midigenesis/generators/performance_edit.h"
#include <algorithm>
#include <cctype>
#include <limits>
#include <set>
#include <string>
#include <vector>

#include "midigenesis/core/lanes.h"
#include "midigenesis/core/text.h"
#include "midigenesis/analysis/metric_registry.h"
#include "midigenesis/analysis/originality_screen.h"
#include "midigenesis/analysis/shared_motifs.h"
#include "midigenesis/mgl/engine_coverage.h"
#include "midigenesis/mgl/song_flags.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/form_specialist.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/generators/math.h"
#include "midigenesis/mcp/harmony_view.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/theory/theory.h"
#include "tool_support.h"

namespace mg::mcp {

// MG-627: roman numerals for score.harmony (see harmony_view.h).
RomanView romanNumeralOf(const Composition& c, const ChordEvent& chord) {
    if (!chord.roman.empty()) return {chord.roman, "score"};
    const int bar = c.timeMap.tickToBar(chord.start).bar;
    KeySignature key = c.key;
    for (const auto& kc : c.keyChanges)
        if (kc.bar <= bar) key = kc.key;
    auto scale = theory::findScale(key.scale);
    if (!scale.ok() || !scale.value().heptatonic()) return {"", "none"};
    const int root = ((chord.root % 12) + 12) % 12;
    // quality suffix: from the symbol (slash bass dropped), else by matching the pitch classes
    std::string quality;
    bool known = false;
    if (!chord.symbol.empty()) {
        const auto slash = chord.symbol.find('/');
        auto parsed = theory::parseChordSymbol(slash == std::string::npos ? chord.symbol : chord.symbol.substr(0, slash));
        if (parsed.ok() && parsed.value().root == root) {
            quality = parsed.value().quality.symbol;
            known = true;
        }
    }
    if (!known) {
        std::set<int> rel;
        for (int p : chord.pitchClasses) rel.insert(((p - root) % 12 + 12) % 12);
        for (const auto& q : theory::chordQualities()) {
            if (std::any_of(q.intervals.begin(), q.intervals.end(), [](int iv) { return iv >= 12; })) continue;
            if (std::set<int>(q.intervals.begin(), q.intervals.end()) == rel) {
                quality = q.symbol;
                known = true;
                break;
            }
        }
    }
    if (!known) return {"", "none"};
    static const char* upper[] = {"I", "II", "III", "IV", "V", "VI", "VII"};
    static const char* lowerCase[] = {"i", "ii", "iii", "iv", "v", "vi", "vii"};
    std::string accidental;
    int degree = theory::degreeOf(root, key.tonic, scale.value());
    if (degree < 0) {
        const int up = theory::degreeOf(root + 1, key.tonic, scale.value()), down = theory::degreeOf(root + 11, key.tonic, scale.value());
        if (up >= 0) { degree = up; accidental = "b"; }
        else if (down >= 0) { degree = down; accidental = "#"; }
    }
    if (degree < 0 || degree > 6) return {"", "none"};
    const bool minor = (quality.rfind("m", 0) == 0 && quality.rfind("maj", 0) != 0) || quality.rfind("dim", 0) == 0;
    std::string rest = quality;
    if (rest.rfind("m", 0) == 0 && rest.rfind("maj", 0) != 0) rest = rest.substr(1);
    if (rest.rfind("dim", 0) == 0) rest = "o" + rest.substr(3);
    return {accidental + (minor ? lowerCase[degree] : upper[degree]) + rest, "derived"};
}

namespace {

using namespace support;

constexpr std::int64_t kNotesMax = 500, kNotesDefault = 100, kListMax = 200, kListDefault = 50;
constexpr std::size_t kMaxThemes = 200;

const char* kScoreCaps[] = {"score.read", "workspace.session"};

std::vector<std::string> scoreCaps() { return {kScoreCaps[0], kScoreCaps[1]}; }

std::string lower(std::string s) { return mg::text::asciiLower(s); }  // MG-1023: shared helper

std::vector<std::string> roleNames() {
    std::vector<std::string> v;
    for (int i = 0; i <= static_cast<int>(TrackRole::Other); ++i) v.push_back(roleName(static_cast<TrackRole>(i)));
    return v;
}

Json targetSchema(std::initializer_list<std::pair<const char*, Json>> extra, std::initializer_list<const char*> required = {}) {
    Json s = objectSchema({{"session_id", parse(kSessionIdSchema)}, {"project_id", parse(kProjectIdSchema)},
                           {"candidate_id", parse(kCandidateIdSchema)}},
                          {"session_id", "project_id"});
    for (const auto& [k, v] : extra) s["properties"][k] = v;
    for (const char* r : required) s["required"].push(Json(r));
    return s;
}

Json barSchema(const char* what) { return intSchema(1, 100000, std::string(what) + " (1-based, inclusive)"); }

// Optional 1-based inclusive bar range -> tick window [t0, t1). Error when from > to.
Result<std::pair<Tick, Tick>> barWindow(const Json& a, const Composition& c) {
    const std::int64_t from = a["from_bar"].asInt(1);
    const std::int64_t to = a.contains("to_bar") ? a["to_bar"].asInt() : -1;
    if (to >= 0 && from > to) return Error{"mcp.inspect.bar_range", "from_bar must not exceed to_bar"};
    const Tick t0 = from <= 1 ? std::numeric_limits<Tick>::min() : c.timeMap.barToTick(static_cast<int>(from - 1));
    const Tick t1 = to < 0 ? std::numeric_limits<Tick>::max() : c.timeMap.barToTick(static_cast<int>(to));
    return std::make_pair(t0, t1);
}

std::string articulationName(Articulation a) {
    switch (a) {
        case Articulation::Staccato: return "staccato";
        case Articulation::Legato: return "legato";
        case Articulation::Accent: return "accent";
        case Articulation::Tenuto: return "tenuto";
        case Articulation::Marcato: return "marcato";
        case Articulation::Normal: break;
    }
    return "normal";
}

Json intArray(const std::vector<int>& v) {
    JsonArray a;
    for (int x : v) a.emplace_back(x);
    return Json(std::move(a));
}

// MG-627: a track is active in a section when one of its notes starts inside the section's tick window.
bool activeIn(const Track& t, const Composition& c, const Section& s) {
    const Tick a = c.timeMap.barToTick(s.startBar), b = c.timeMap.barToTick(s.startBar + s.bars);
    return std::any_of(t.notes.begin(), t.notes.end(), [&](const Note& n) { return n.start >= a && n.start < b; });
}

// ---------------- score.summary ----------------

// MG-1982: an output schema with the optional list of song flags.
Json withSongFlags(const char* schema) {
    Json s = parse(schema);
    s["properties"]["flags"] = parse(mgl::songFlagsSchema());
    return s;
}

// MG-2232: score.summary also has the optional list of engines of a track.
Json summarySchema(const char* schema) {
    Json s = withSongFlags(schema);
    s["properties"]["tracks"]["items"]["properties"]["engines"] = parse(mgl::engineListSchema());
    return s;
}

ToolOutcome summary(const Json& a, ToolContext& ctx) {
    auto t = resolveTarget(a, ctx);
    if (!t.ok()) return fail(t.error());
    const Composition& c = t.value().shown();
    Json r = Json::object();
    r["revision"] = Json(t.value().revision);
    r["candidate"] = Json(t.value().candidate);
    r["title"] = Json(clip(c.title));
    if (const auto flags = mgl::songFlags(c); !flags.empty()) r["flags"] = mgl::songFlagsJson(flags);  // MG-1982
    Json key = Json::object();
    key["tonic"] = Json(theory::spellPitchClass(c.key.tonic, theory::keyPrefersFlats(c.key.tonic, c.key.scale)));
    key["scale"] = Json(c.key.scale);
    r["key"] = std::move(key);
    r["bpm"] = Json(c.timeMap.bpmAt(0));
    const MeterChange m = c.timeMap.meterAtBar(0);
    Json meter = Json::object();
    meter["numerator"] = Json(m.numerator);
    meter["denominator"] = Json(m.denominator);
    r["meter"] = std::move(meter);
    r["ppq"] = Json(c.timeMap.ppq());
    r["bars"] = Json(c.totalBars());
    r["end_tick"] = Json(static_cast<std::int64_t>(c.endTick()));
    r["seed"] = Json(c.seed);
    std::int64_t notes = 0;
    JsonArray tracks;
    for (std::size_t ti = 0; ti < c.tracks.size(); ++ti) {
        const Track& tr = c.tracks[ti];
        notes += static_cast<std::int64_t>(tr.notes.size());
        int lo = 128, hi = -1;
        for (const auto& n : tr.notes) {
            lo = std::min(lo, n.pitch);
            hi = std::max(hi, n.pitch);
        }
        Json e = Json::object();
        e["name"] = Json(tr.name);
        e["role"] = Json(roleName(tr.role));
        e["channel"] = Json(tr.channel + 1);
        e["program"] = Json(tr.program);
        e["engine"] = Json(tr.engine);
        const mgl::Project& pr = *t.value().project;  // the plan knows the tracks by their own names
        if (auto engines = mgl::engineListJson(pr.plan, pr.score, pr.score.tracks[ti])) e["engines"] = std::move(*engines);  // MG-2232
        e["notes"] = Json(static_cast<std::int64_t>(tr.notes.size()));
        e["low"] = Json(tr.notes.empty() ? -1 : lo);
        e["high"] = Json(hi);
        e["locked"] = Json(tr.locked);
        e["muted"] = Json(tr.muted);
        e["index"] = Json(static_cast<std::int64_t>(ti));       // MG-627: 0-based, as gate track_index
        e["id"] = Json(static_cast<std::int64_t>(tr.id));       // MG-627: stable id, as gate track_id
        JsonArray active;
        for (const auto& s : c.sections)
            if (activeIn(tr, c, s)) active.emplace_back(clip(s.label));
        e["active_sections"] = Json(std::move(active));
        tracks.push_back(std::move(e));
    }
    Json counts = Json::object();
    counts["tracks"] = Json(static_cast<std::int64_t>(c.tracks.size()));
    counts["sections"] = Json(static_cast<std::int64_t>(c.sections.size()));
    counts["chords"] = Json(static_cast<std::int64_t>(c.chords.size()));
    counts["motifs"] = Json(static_cast<std::int64_t>(c.motifs.size()));
    counts["key_changes"] = Json(static_cast<std::int64_t>(c.keyChanges.size()));
    counts["notes"] = Json(notes);
    r["counts"] = std::move(counts);
    r["tracks"] = Json(std::move(tracks));
    return ok(std::move(r));
}

// ---------------- score.sections ----------------

ToolOutcome sections(const Json& a, ToolContext& ctx) {
    auto t = resolveTarget(a, ctx);
    if (!t.ok()) return fail(t.error());
    const Composition& c = t.value().shown();
    const Page p = pageOf(a, kListDefault);
    const auto [first, last] = pageRange(p, c.sections.size());
    JsonArray items;
    for (std::size_t i = first; i < last; ++i) {
        const Section& s = c.sections[i];
        Json e = Json::object();
        e["index"] = Json(static_cast<std::int64_t>(i));
        e["label"] = Json(clip(s.label));
        e["type"] = Json(clip(s.type));
        e["start_bar"] = Json(s.startBar + 1);
        e["bars"] = Json(s.bars);
        e["energy"] = Json(s.energy);
        e["tension"] = Json(s.tension);
        e["locked"] = Json(s.locked);
        JsonArray active;  // MG-627
        for (const auto& tr : c.tracks)
            if (activeIn(tr, c, s)) active.emplace_back(tr.name);
        e["active_tracks"] = Json(std::move(active));
        items.push_back(std::move(e));
    }
    return ok(pageResult(p, c.sections.size(), std::move(items)));
}

// ---------------- score.form (MG-4172) ----------------
// The MG-214 form review of the opened project or candidate, unchanged (formReviewToJson), offline: a default role
// context has no provider. The review reads the plain-name score an answer shows (MG-3551); MCP projects carry no intent
// constraints. Not paged: one object per song version.
ToolOutcome formReview(const Json& a, ToolContext& ctx) {
    auto t = resolveTarget(a, ctx);
    if (!t.ok()) return fail(t.error());
    mgl::Project shown{t.value().project->plan, t.value().shown()};
    const orch::FormReview review = orch::analyseForm(orch::buildSnapshot(std::move(shown), {}, 1, 0));
    if (!review.error.empty())
        return fail(review.error, review.error == "orch.form.no_sections" ? "the song has no sections; the form review needs at least one"
                                                                         : "the form review could not be made");
    Json r = Json::object();
    r["revision"] = Json(t.value().revision);
    r["candidate"] = Json(t.value().candidate);
    r["review"] = orch::formReviewToJson(review);
    return ok(std::move(r));
}

// ---------------- score.notes ----------------

ToolOutcome notes(const Json& a, ToolContext& ctx) {
    auto t = resolveTarget(a, ctx);
    if (!t.ok()) return fail(t.error());
    const Composition& c = t.value().shown();
    // MG-3580 with MG-3551: a name is first mapped to the shown song's name; "id:<n>" is used as it is. A shared name is
    // refused, never the last match.
    const std::string asked = a["track"].asString();
    const auto lane = findLane(c, asked.rfind("id:", 0) == 0 ? asked : t.value().shownTrack(asked));
    if (!lane.ok() && lane.error().code == "lane.ambiguous") return fail("mcp.inspect.ambiguous_track", lane.error().message, "/track");
    if (!lane.ok()) return fail("mcp.inspect.unknown_track", "the score has no track with that name; see score.summary", "/track");
    const Track* tr = &c.tracks[lane.value()];
    auto w = barWindow(a, c);
    if (!w.ok()) return fail(w.error());
    const auto [t0, t1] = w.value();
    std::vector<const Note*> sel;
    for (const auto& n : tr->notes)
        if (n.start >= t0 && n.start < t1) sel.push_back(&n);
    std::stable_sort(sel.begin(), sel.end(), [](const Note* x, const Note* y) { return x->start != y->start ? x->start < y->start : x->pitch < y->pitch; });
    const Page p = pageOf(a, kNotesDefault);
    const auto [first, last] = pageRange(p, sel.size());
    JsonArray items;
    for (std::size_t i = first; i < last; ++i) {
        const Note& n = *sel[i];
        const BarPosition bp = c.timeMap.tickToBar(n.start);
        Json e = Json::object();
        e["id"] = Json(static_cast<std::int64_t>(n.id));
        e["start"] = Json(static_cast<std::int64_t>(n.start));
        e["duration"] = Json(static_cast<std::int64_t>(n.duration));
        e["end"] = Json(static_cast<std::int64_t>(n.end()));
        e["bar"] = Json(bp.bar + 1);
        e["tick_in_bar"] = Json(static_cast<std::int64_t>(bp.tickInBar));
        e["pitch"] = Json(n.pitch);
        e["velocity"] = Json(n.velocity);
        e["articulation"] = Json(articulationName(n.articulation));
        e["locked"] = Json(n.locked);
        items.push_back(std::move(e));
    }
    Json r = pageResult(p, sel.size(), std::move(items));
    r["track"] = Json(tr->name);
    return ok(std::move(r));
}

// ---------------- score.harmony ----------------

ToolOutcome harmony(const Json& a, ToolContext& ctx) {
    auto t = resolveTarget(a, ctx);
    if (!t.ok()) return fail(t.error());
    const Composition& c = t.value().shown();
    auto w = barWindow(a, c);
    if (!w.ok()) return fail(w.error());
    const auto [t0, t1] = w.value();
    std::vector<std::size_t> sel;
    for (std::size_t i = 0; i < c.chords.size(); ++i)
        if (c.chords[i].start >= t0 && c.chords[i].start < t1) sel.push_back(i);
    const Page p = pageOf(a, kListDefault);
    const auto [first, last] = pageRange(p, sel.size());
    JsonArray items;
    for (std::size_t k = first; k < last; ++k) {
        const ChordEvent& ch = c.chords[sel[k]];
        Json e = Json::object();
        e["index"] = Json(static_cast<std::int64_t>(sel[k]));
        e["start"] = Json(static_cast<std::int64_t>(ch.start));
        e["duration"] = Json(static_cast<std::int64_t>(ch.duration));
        e["bar"] = Json(c.timeMap.tickToBar(ch.start).bar + 1);
        e["symbol"] = Json(clip(ch.symbol, 64));
        const RomanView rv = romanNumeralOf(c, ch);  // MG-627: derived from the key in force when not stored
        e["roman"] = Json(clip(rv.roman, 64));
        e["roman_source"] = Json(rv.source);
        e["root"] = Json(ch.root);
        e["pitch_classes"] = intArray(ch.pitchClasses);
        e["bass"] = Json(ch.bass);
        e["locked"] = Json(ch.locked);
        if (ch.estimated) e["estimated"] = Json(true);  // MG-1602
        items.push_back(std::move(e));
    }
    return ok(pageResult(p, sel.size(), std::move(items)));
}

// ---------------- score.motifs ----------------

ToolOutcome motifs(const Json& a, ToolContext& ctx) {
    auto t = resolveTarget(a, ctx);
    if (!t.ok()) return fail(t.error());
    const mgl::Project& pr = *t.value().project;
    const Composition& c = t.value().shown();
    const Page p = pageOf(a, kListDefault);
    const auto [first, last] = pageRange(p, c.motifs.size());
    JsonArray items;
    for (std::size_t i = first; i < last; ++i) {
        const MotifDef& m = c.motifs[i];
        Json e = Json::object();
        e["id"] = Json(clip(m.id, 128));
        JsonArray deg, dur;
        for (std::size_t k = 0; k < m.degrees.size() && k < 256; ++k) deg.emplace_back(m.degrees[k]);
        for (std::size_t k = 0; k < m.durations.size() && k < 256; ++k) dur.emplace_back(static_cast<std::int64_t>(m.durations[k]));
        e["degrees"] = Json(std::move(deg));
        e["durations"] = Json(std::move(dur));
        e["provenance"] = Json(clip(m.provenance));
        items.push_back(std::move(e));
    }
    Json r = pageResult(p, c.motifs.size(), std::move(items));
    JsonArray themes;
    for (std::size_t i = 0; i < pr.plan.themes.size() && i < kMaxThemes; ++i) {
        const mgl::ThemeStmt& th = pr.plan.themes[i];
        Json e = Json::object();
        e["name"] = Json(th.name);
        JsonArray mot, rhy;
        for (std::size_t k = 0; k < th.motif.size() && k < 256; ++k) mot.emplace_back(th.motif[k]);
        for (std::size_t k = 0; k < th.rhythm.size() && k < 256; ++k) rhy.emplace_back(th.rhythm[k].toString());
        e["motif"] = Json(std::move(mot));
        e["rhythm"] = Json(std::move(rhy));
        e["development"] = Json(th.development.value_or(""));
        e["from"] = Json(th.from.value_or(""));
        themes.push_back(std::move(e));
    }
    r["themes"] = Json(std::move(themes));
    r["themes_truncated"] = Json(pr.plan.themes.size() > kMaxThemes);
    // MG-2045: figures shared by two or more parts with the same rhythm and the same intervals (a transposed copy
    // counts, a rhythm-only match does not); not paged, at most 64 entries.
    const auto shared = analysis::findSharedMotifs(c);
    r["shared"] = analysis::sharedMotifsJson(shared);
    r["shared_truncated"] = Json(shared.truncated);
    return ok(std::move(r));
}

// ---------------- engines.search ----------------

ToolOutcome engines(const Json& a, ToolContext&) {
    const auto list = gen::GeneratorRegistry::builtin().list();
    const std::string q = lower(a["query"].asString(""));
    const std::string cat = a["category"].asString("");
    const std::string role = a["role"].asString("");
    std::vector<const gen::StrategyInfo*> sel;
    for (const auto& s : list) {
        if (a.contains("accepts_shape_notes") && gen::performanceEditor(s.id) != a["accepts_shape_notes"].asBool()) continue;
        if (!cat.empty() && s.category != cat) continue;
        if (!role.empty() && std::none_of(s.roles.begin(), s.roles.end(), [&](TrackRole r) { return roleName(r) == role; })) continue;
        if (!q.empty() && lower(s.id + "\n" + s.name + "\n" + s.category + "\n" + s.description).find(q) == std::string::npos) continue;
        sel.push_back(&s);
    }
    const Page p = pageOf(a, kListDefault);
    const auto [first, last] = pageRange(p, sel.size());
    JsonArray items;
    for (std::size_t i = first; i < last; ++i) {
        const gen::StrategyInfo& s = *sel[i];
        Json e = Json::object();
        e["id"] = Json(s.id);
        e["name"] = Json(clip(s.name, 128));
        e["version"] = Json(s.version);
        e["category"] = Json(s.category);
        JsonArray roles, params;
        for (auto r : s.roles) roles.emplace_back(roleName(r));
        for (const auto& pp : s.params) params.emplace_back(pp.name);
        e["roles"] = Json(std::move(roles));
        if (a.contains("accepts_shape_notes")) e["accepts_shape_notes"] = Json(gen::performanceEditor(s.id));
        e["params"] = Json(std::move(params));
        e["description"] = Json(clip(s.description));
        items.push_back(std::move(e));
    }
    return ok(pageResult(p, sel.size(), std::move(items)));
}

// ---------------- metrics.catalog ----------------

ToolOutcome metrics(const Json& a, ToolContext&) {
    const auto& reg = analysis::metricRegistry();
    const std::string family = a["family"].asString("");
    const std::string kind = a["kind"].asString("");
    std::vector<const analysis::MetricSpec*> sel;
    for (const auto& m : reg) {
        if (!family.empty() && m.family != family) continue;
        if (!kind.empty() && analysis::kindName(m.kind) != kind) continue;
        sel.push_back(&m);
    }
    const Page p = pageOf(a, kListDefault);
    const auto [first, last] = pageRange(p, sel.size());
    JsonArray items;
    for (std::size_t i = first; i < last; ++i) {
        const analysis::MetricSpec& m = *sel[i];
        Json e = Json::object();
        e["id"] = Json(m.id);
        e["family"] = Json(m.family);
        e["category"] = Json(analysis::categoryName(m.category));
        e["kind"] = Json(analysis::kindName(m.kind));
        e["version"] = Json(m.version);
        e["baseline"] = Json(m.baseline);
        e["units"] = Json(clip(m.units, 128));
        e["direction"] = Json(clip(m.direction));
        e["scope"] = Json(clip(m.scope, 128));
        e["target_low"] = Json(m.targetLow);
        e["target_high"] = Json(m.targetHigh);
        e["card"] = analysis::metricCardJson(m.card);  // MG-730: the registry validity card, never clipped
        items.push_back(std::move(e));
    }
    Json r = pageResult(p, sel.size(), std::move(items));
    r["schema_version"] = Json(analysis::kMetricSchemaVersion);
    return ok(std::move(r));
}

Json pageOut(const char* itemSchema, std::initializer_list<std::pair<const char*, Json>> extra = {}) {
    return pageOutputSchema(parse(itemSchema), extra);
}

// ---------------- score.screen (MG-669, R6-008) ----------------
// The near-literal screen (MG-085 screenOriginality through analysis::originalityScreenJson) of an opened project or
// candidate against reference melodies given inline with their label and declared provenance. Read only.

ToolOutcome screen(const Json& a, ToolContext& ctx) {
    auto t = resolveTarget(a, ctx);
    if (!t.ok()) return fail(t.error());
    const Composition& c = t.value().shown();
    analysis::ScreenOptions options;  // MG-4007
    if (a.contains("mode")) options.mode = *analysis::screenModeFromName(a["mode"].asString());  // the input form lets only the three words in
    std::vector<analysis::ScreenSource> sources;
    for (const auto& e : a["references"].asArray()) {
        analysis::ScreenSource s;
        s.label = e["label"].asString();
        s.provenance = e["provenance"].asString();
        std::vector<Note> notes;
        for (const auto& n : e["notes"].asArray()) {
            Note x;
            x.pitch = static_cast<int>(n["pitch"].asInt());
            x.start = static_cast<Tick>(n["start"].asInt());
            x.duration = static_cast<Tick>(n["duration"].asInt());
            notes.push_back(x);
        }
        Track tr;
        tr.name = "melody";
        tr.role = TrackRole::Lead;
        tr.notes = std::move(notes);
        Composition ref;
        ref.tracks.push_back(std::move(tr));
        s.lines = analysis::screenLinesOf(ref);
        s.notesGiven = true;  // MG-4009: the report calls the grid stated or assumed
        if (e.contains("ppq")) s.ppq = static_cast<int>(e["ppq"].asInt());
        if (options.mode != analysis::ScreenMode::Top) {  // MG-4007: these modes also read the notes below the top line
            if (s.ppq && *s.ppq >= 1 && *s.ppq <= 32767) ref.timeMap = TimeMap(*s.ppq);  // any other ppq is refused by the screen
            s.score = std::move(ref);
        }
        sources.push_back(std::move(s));
    }
    if (sources.empty()) return fail("mcp.screen.references", "give 1 to 64 reference sources");
    const bool callerThreshold = a.contains("threshold");
    auto rep = analysis::originalityScreenJson(c, sources, callerThreshold ? a["threshold"].asDouble() : analysis::kScreenDefaultThreshold,
                                               callerThreshold, options);
    if (!rep.ok()) return fail(rep.error());
    Json r = Json::object();
    r["revision"] = Json(t.value().revision);
    r["screen"] = std::move(rep).take();
    return ok(std::move(r));
}

}  // namespace

void registerInspectionTools(ToolRegistry& r) {
    const Json offset = offsetSchema();
    addTool(r, "score.summary", "Summarize a score",
            "Summarizes an opened project (or one of its candidates): revision, title, key, tempo, meter, PPQ, bars, counts and "
            "per track name, role, channel, program, asked engine, note count, pitch range, lock/mute flags, 0-based index (as gate "
            "track_index), stable id (as gate track_id) and active_sections (sections in which the track has a note onset), the asked "
            "engines with their bars when there was more than one or when the engine was changed but the notes were not written again (when another "
            "engine played, engine_swaps in the answer that made the notes says so); flags when "
            "the song or a section has no notes or every pitched track repeats one pitch class. Read only.",
            targetSchema({}),
            summarySchema(R"({"type":"object","required":["revision","candidate","title","key","bpm","meter","ppq","bars","end_tick","seed","counts","tracks"],
              "properties":{"revision":{"type":"string"},"candidate":{"type":"boolean"},"title":{"type":"string"},
              "key":{"type":"object","required":["tonic","scale"],"properties":{"tonic":{"type":"string"},"scale":{"type":"string"}}},
              "bpm":{"type":"number"},"meter":{"type":"object","required":["numerator","denominator"],"properties":{"numerator":{"type":"integer"},"denominator":{"type":"integer"}}},
              "ppq":{"type":"integer"},"bars":{"type":"integer","minimum":0},"end_tick":{"type":"integer","minimum":0},"seed":{"type":"integer"},
              "counts":{"type":"object","required":["tracks","sections","chords","motifs","notes","key_changes"],"properties":{"tracks":{"type":"integer"},"sections":{"type":"integer"},"chords":{"type":"integer"},"motifs":{"type":"integer"},"notes":{"type":"integer"},"key_changes":{"type":"integer"}}},
              "tracks":{"type":"array","items":{"type":"object","required":["name","role","channel","program","engine","notes","low","high","locked","muted","index","id","active_sections"],"properties":{
                "index":{"type":"integer","minimum":0},"id":{"type":"integer","minimum":0},"active_sections":{"type":"array","items":{"type":"string"}},
                "name":{"type":"string"},"role":{"type":"string"},"channel":{"type":"integer","minimum":1,"maximum":16},"program":{"type":"integer","minimum":0,"maximum":127},
                "engine":{"type":"string"},"notes":{"type":"integer","minimum":0},"low":{"type":"integer","minimum":-1,"maximum":127},"high":{"type":"integer","minimum":-1,"maximum":127},
                "locked":{"type":"boolean"},"muted":{"type":"boolean"}}}}}})"),
            scoreCaps(), SideEffect::ReadOnly, summary);
    addTool(r, "score.sections", "List score sections",
            "Lists the sections of an opened project or candidate in score order (label, type, 1-based start bar, bars, energy, "
            "tension, lock flag, active_tracks: tracks with a note onset in the section), paged. Read only.",
            targetSchema({{"offset", offset}, {"limit", limitSchema(kListMax, kListDefault)}}),
            pageOut(R"({"type":"object","required":["index","label","type","start_bar","bars","energy","tension","locked","active_tracks"],"properties":{
              "active_tracks":{"type":"array","items":{"type":"string"}},
              "index":{"type":"integer","minimum":0},"label":{"type":"string"},"type":{"type":"string"},"start_bar":{"type":"integer","minimum":1},
              "bars":{"type":"integer","minimum":0},"energy":{"type":"number"},"tension":{"type":"number"},"locked":{"type":"boolean"}}})"),
            scoreCaps(), SideEffect::ReadOnly, sections);
    addTool(r, "score.form", "Form review of a score",
            "Gives the form review of an opened project or candidate (MG-214, offline, unchanged): per section the label, 1-based first "
            "bar, bars, energy, pitched-note density, similarity to earlier sections, role (theme, return, development, contrast, empty "
            "or unknown), reference, scheme letter and exact-return flag; the letter scheme, the climax, recurrence constraints, "
            "form-aware findings with section and first bar, metrics and a summary. Not paged. Read only.",
            targetSchema({}),
            parse(R"({"type":"object","required":["revision","candidate","review"],"properties":{
              "revision":{"type":"string"},"candidate":{"type":"boolean"},
              "review":{"type":"object","required":["sections","scheme","climax","constraints","findings","metrics","summary"],"properties":{
                "sections":{"type":"array","items":{"type":"object","required":["label","bar","bars","role","letter"],"properties":{
                  "label":{"type":"string"},"bar":{"type":"integer","minimum":1},"bars":{"type":"integer","minimum":0},"role":{"type":"string"},"letter":{"type":"string"}}}},
                "scheme":{"type":"string"},"climax":{"type":"string"},"constraints":{"type":"array","items":{"type":"object"}},"findings":{"type":"array","items":{"type":"object"}},
                "metrics":{"type":"object"},"summary":{"type":"string"}}}}})"),
            scoreCaps(), SideEffect::ReadOnly, formReview);
    addTool(r, "score.notes", "List the notes of a track",
            "Lists the notes of one track that start inside an optional 1-based inclusive bar range, ordered by start then pitch, "
            "with id, ticks, 1-based bar, tick in bar, pitch, velocity, articulation and lock flag; paged (at most 500 per page). "
            "Read only.",
            targetSchema({{"track", stringSchema(1, 64, "track name as in score.summary, or id:<n> when names repeat")}, {"from_bar", barSchema("first bar")},
                          {"to_bar", barSchema("last bar")}, {"offset", offset}, {"limit", limitSchema(kNotesMax, kNotesDefault)}},
                         {"track"}),
            pageOut(R"({"type":"object","required":["id","start","duration","end","bar","tick_in_bar","pitch","velocity","articulation","locked"],"properties":{
              "id":{"type":"integer","minimum":0},"start":{"type":"integer","minimum":0},"duration":{"type":"integer","minimum":0},"end":{"type":"integer","minimum":0},
              "bar":{"type":"integer","minimum":1},"tick_in_bar":{"type":"integer","minimum":0},"pitch":{"type":"integer","minimum":0,"maximum":127},
              "velocity":{"type":"integer","minimum":0,"maximum":127},"articulation":{"type":"string"},"locked":{"type":"boolean"}}})",
                    {{"track", parse(R"({"type":"string"})")}}),
            scoreCaps(), SideEffect::ReadOnly, notes);
    addTool(r, "score.harmony", "List the chord timeline",
            "Lists the chords of an opened project or candidate in time order (ticks, 1-based bar, symbol, roman numeral, root, "
            "pitch classes, bass, lock flag), optionally within a 1-based inclusive bar range; paged. A roman numeral the score does not "
            "store is derived from the key in force at the chord (degree and quality, b/# for chromatic roots, no inversions); "
            "roman_source says score, derived or none. Read only.",
            targetSchema({{"from_bar", barSchema("first bar")}, {"to_bar", barSchema("last bar")}, {"offset", offset},
                          {"limit", limitSchema(kListMax, kListDefault)}}),
            pageOut(R"({"type":"object","required":["index","start","duration","bar","symbol","roman","roman_source","root","pitch_classes","bass","locked"],"properties":{
              "roman_source":{"type":"string","enum":["score","derived","none"]},
              "index":{"type":"integer","minimum":0},"start":{"type":"integer","minimum":0},"duration":{"type":"integer","minimum":0},"bar":{"type":"integer","minimum":1},
              "symbol":{"type":"string"},"roman":{"type":"string"},"root":{"type":"integer","minimum":0,"maximum":11},
              "pitch_classes":{"type":"array","items":{"type":"integer","minimum":0,"maximum":11}},"bass":{"type":"integer","minimum":-1,"maximum":11},"locked":{"type":"boolean"},
              "estimated":{"type":"boolean","description":"true: a guess made at the import; absent otherwise"}}})"),
            scoreCaps(), SideEffect::ReadOnly, harmony);
    addTool(r, "score.motifs", "List motifs and themes",
            "Lists the motif definitions of the score (id, scale degrees, durations, provenance), paged, the themes of the MGL "
            "plan (name, motif pitches, rhythm, development), and the 4-note figures that two or more parts share with the same "
            "rhythm and the same intervals (shared; a transposed copy counts, a rhythm-only match does not). Read only.",
            targetSchema({{"offset", offset}, {"limit", limitSchema(kListMax, kListDefault)}}),
            pageOut(R"({"type":"object","required":["id","degrees","durations","provenance"],"properties":{
              "id":{"type":"string"},"degrees":{"type":"array","items":{"type":"integer"}},"durations":{"type":"array","items":{"type":"integer","minimum":0}},
              "provenance":{"type":"string","maxLength":512}}})",
                    {{"themes", parse(R"({"type":"array","items":{"type":"object","required":["name","motif","rhythm","development","from"],"properties":{
                        "name":{"type":"string"},"motif":{"type":"array","items":{"type":"string"}},"rhythm":{"type":"array","items":{"type":"string"}},
                        "development":{"type":"string"},"from":{"type":"string"}}}})")},
                     {"themes_truncated", parse(R"({"type":"boolean"})")},
                     {"shared", parse(R"({"type":"array","maxItems":64,"items":{"type":"object","required":["offsets","durations","intervals","parts"],"properties":{
                        "offsets":{"type":"array","items":{"type":"integer","minimum":0}},"durations":{"type":"array","items":{"type":"integer","minimum":0}},
                        "intervals":{"type":"array","items":{"type":"integer"}},
                        "parts":{"type":"array","minItems":2,"items":{"type":"object","required":["track","start","first_pitch","transposition"],"properties":{
                          "track":{"type":"integer","minimum":0},"start":{"type":"integer","minimum":0},"first_pitch":{"type":"integer","minimum":0,"maximum":127},
                          "transposition":{"type":"integer"}}}}}}})")},
                     {"shared_truncated", parse(R"({"type":"boolean"})")}}),
            scoreCaps(), SideEffect::ReadOnly, motifs);
    addTool(r, "engines.search", "Search generator engines",
            "Searches the registered generator strategies (engines) by case-insensitive text over id, name, category and "
            "description, by category and by track role, in registry order; paged. Read only.",
            objectSchema({{"accepts_shape_notes", parse(R"({"type":"boolean","description":"Select existing-part compatibility"})")},
                          {"query", stringSchema(1, 64, "text to look for")}, {"category", stringSchema(1, 64, "strategy category, e.g. melody, bass")},
                          {"role", enumSchema(roleNames(), "track role the strategy serves")}, {"offset", offset},
                          {"limit", limitSchema(kListMax, kListDefault)}},
                         {}),
            pageOut(R"({"type":"object","required":["id","name","version","category","roles","params","description"],"properties":{
              "id":{"type":"string"},"name":{"type":"string"},"version":{"type":"integer","minimum":1},"category":{"type":"string"},
              "roles":{"type":"array","items":{"type":"string"}},"params":{"type":"array","items":{"type":"string"}},"description":{"type":"string","maxLength":512}}})"),
            {"catalog.read"}, SideEffect::ReadOnly, engines);
    addTool(r, "metrics.catalog", "Browse the metric catalog",
            "Lists the registered metrics (id, family, category, kind, units, what a higher value means, scope, advisory range) "
            "in registry order, optionally by family or kind; paged. Each item carries its validity card (evidence status checked, literature-only or unchecked; construct; reference; known failure modes; one card text). Metrics describe measurable properties, not quality. Read only.",
            objectSchema({{"family", stringSchema(1, 64, "metric family, e.g. pitch")},
                          {"kind", enumSchema({"conformance", "descriptor", "guard"}, "metric kind")}, {"offset", offset},
                          {"limit", limitSchema(kListMax, kListDefault)}},
                         {}),
            pageOut(R"({"type":"object","required":["id","family","category","kind","version","baseline","units","direction","scope","target_low","target_high","card"],"properties":{
              "id":{"type":"string"},"family":{"type":"string"},"category":{"type":"string"},"kind":{"type":"string"},"version":{"type":"integer"},
              "baseline":{"type":"boolean"},"units":{"type":"string"},"direction":{"type":"string","maxLength":512},"scope":{"type":"string"},
              "target_low":{"type":"number"},"target_high":{"type":"number"},
              "card":{"type":"object","required":["construct","evidence_status","reference","known_failure_modes","interpretation","text"],"properties":{
                "construct":{"type":"string"},"evidence_status":{"type":"string","enum":["checked","literature-only","unchecked"]},
                "reference":{"type":"string"},"known_failure_modes":{"type":"string"},"interpretation":{"type":"string"},"text":{"type":"string"}}}}})",
                    {{"schema_version", parse(R"({"type":"string"})")}}),
            {"catalog.read"}, SideEffect::ReadOnly, metrics);
    // MG-669 (R6-008): the near-literal originality screen as a read-only tool.
    {
        Json note = objectSchema({{"pitch", intSchema(0, 127, "MIDI pitch")}, {"start", intSchema(0, 1000000000, "onset in ticks")},
                                  {"duration", intSchema(1, 1000000000, "length in ticks")}},
                                 {"pitch", "start", "duration"});
        Json notesArr = Json::object();
        notesArr["type"] = Json("array");
        notesArr["minItems"] = Json(1);
        notesArr["maxItems"] = Json(10000);
        notesArr["items"] = std::move(note);
        Json ref = objectSchema({{"label", stringSchema(1, analysis::kMaxScreenLabelBytes, "source label, unique, kept in the report")},
                                 {"provenance", stringSchema(1, 256, "declared provenance: original or approved:<note> (others are refused)")},
                                 {"notes", std::move(notesArr)},
                                 // MG-4009: wide limits here, so that the refusal with the label comes from the screen (1 to 32767)
                                 {"ppq", intSchema(-1000000000, 1000000000, "ticks per quarter note of start and duration; 480 is assumed when left out")}},
                                {"label", "provenance", "notes"});
        Json refs = Json::object();
        refs["type"] = Json("array");
        refs["minItems"] = Json(1);
        refs["maxItems"] = Json(static_cast<std::int64_t>(analysis::kMaxScreenSources));
        refs["items"] = std::move(ref);
        Json thr = numberSchema(0.000001, 1, "hit threshold in (0, 1]; default 0.35, uncalibrated until E04");
        Json mode = enumSchema({"top", "all_voice", "combined"},
                               "which notes are searched: top = the highest line of each pitched track (default); all_voice = also every voice line; "
                               "combined = all tracks read together, also inner voices");
        addTool(r, "score.screen", "Near-literal originality screen",
                "Screens an opened project or candidate against reference melodies given inline (label, declared provenance "
                "original or approved:<note>, notes) with the shipped near-literal n-gram detector (top line of each pitched "
                "track, intervals and duration ratios, so transposition-invariant). Reports the detector name and version, the "
                "threshold with its status (0.35 uncalibrated, or caller_set), every source with its label and provenance, every "
                "match with its overlap, and the outcome: hit, clear (every reference was compared), not_all_compared, not_compared or "
                "not_screened. mode top searches only the highest line of each pitched track; all_voice and combined also search inner "
                "voices. Drums are never searched. A near-literal screen, not a judgement of overlap risk or "
                "merit. Read only.",
                targetSchema({{"references", std::move(refs)}, {"threshold", std::move(thr)}, {"mode", std::move(mode)}}, {"references"}),
                parse(R"({"type":"object","required":["revision","screen"],"properties":{"revision":{"type":"string"},
                  "screen":{"type":"object","required":["schema","kind","statement","disclaimer","mode","detector","threshold","outcome","max_overlap","song_lines","sources","matches","error_rates"],"properties":{
                    "mode":{"type":"string","enum":["top","all_voice","combined"]},"error_rates":{"type":"object"},
                    "schema":{"type":"string"},"kind":{"type":"string"},"statement":{"type":"string"},"disclaimer":{"type":"string"},
                    "detector":{"type":"object","required":["name","version"],"properties":{"name":{"type":"string"},"version":{"type":"string"}}},
                    "threshold":{"type":"object","required":["value","status"],"properties":{"value":{"type":"number"},"status":{"type":"string"}}},
                    "outcome":{"type":"string","enum":["hit","clear","not_all_compared","not_compared","not_screened"]},"left_out":{"type":"array","items":{"type":"object"}},"max_overlap":{"type":"number"},
                    "song_lines":{"type":"array","items":{"type":"object"}},"sources":{"type":"array","items":{"type":"object"}},"matches":{"type":"array","items":{"type":"object"}}}}}})"),
                scoreCaps(), SideEffect::ReadOnly, screen);
    }
}

}  // namespace mg::mcp
