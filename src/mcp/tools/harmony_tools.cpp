// MG-188 harmony tools (contract: specs/188-mg-188-harmony-tools/contracts/harmony-tools.md).
// Read-only theory tools over the MidiGenesis theory library (grammar progressions, voice leading, modulation planning,
// substitutions, cadence planning) and harmony.apply, which turns bar revisions of a plan harmony into one MGL transaction of
// revise_chord operations stored as a workspace candidate. Plan lock ranges are refused before the transaction is built; chord
// events locked in the score are refused by the transaction engine; nothing is written to disk.
#include <cstdlib>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/analysis/harmony_cadence_rows.h"
#include "midigenesis/mcp/music_tools.h"
#include "midigenesis/mcp/tool_registry.h"
#include "midigenesis/mcp/workspace.h"
#include "midigenesis/mgl/transaction.h"
#include "midigenesis/orchestration/lock_check.h"
#include "midigenesis/theory/theory.h"
#include "../music_context.h"
#include "tool_support.h"

namespace mg::mcp {

namespace {

using namespace support;
using namespace music;

constexpr int kToolVersion = 1;

const std::vector<std::string>& styles() {
    static const std::vector<std::string> s{"ambient", "classical", "jazz", "modal", "pop", "trance"};
    return s;
}

std::string functionName(theory::HarmonicFunction f) {
    switch (f) {
        case theory::HarmonicFunction::Predominant: return "predominant";
        case theory::HarmonicFunction::Dominant: return "dominant";
        case theory::HarmonicFunction::Tonic: break;
    }
    return "tonic";
}

theory::Cadence cadenceFrom(const std::string& s) {
    if (s == "authentic") return theory::Cadence::Authentic;
    if (s == "half") return theory::Cadence::Half;
    if (s == "plagal") return theory::Cadence::Plagal;
    if (s == "deceptive") return theory::Cadence::Deceptive;
    return theory::Cadence::None;
}

bool isMinor(const KeySignature& k) {
    auto s = theory::findScale(k.scale);
    return s.ok() && s.value().intervals.size() >= 3 && s.value().intervals[2] == 3;
}

Json intArray(const std::vector<int>& v) {
    JsonArray a;
    for (int x : v) a.emplace_back(x);
    return Json(std::move(a));
}

// Chord record for a roman numeral in a key (symbol empty and root -1 when the numeral cannot be realized).
Json romanRecord(const std::string& roman, const KeySignature& key, bool flats) {
    Json e = Json::object();
    e["roman"] = Json(roman);
    auto c = theory::romanToChord(roman, key);
    e["symbol"] = Json(c.ok() ? c.value().symbol(flats) : std::string());
    e["root"] = Json(c.ok() ? c.value().root : -1);
    e["pitch_classes"] = c.ok() ? intArray(c.value().pitchClasses()) : Json(JsonArray{});
    e["function"] = Json(functionName(theory::functionOf(roman)));
    return e;
}

const char* kChordRecordSchema = R"({"type":"object","required":["roman","symbol","root","pitch_classes","function"],"properties":{
    "roman":{"type":"string"},"symbol":{"type":"string"},"root":{"type":"integer","minimum":-1,"maximum":11},
    "pitch_classes":{"type":"array","items":{"type":"integer","minimum":0,"maximum":11}},"function":{"type":"string","enum":["tonic","predominant","dominant"]}}})";

Json stepsSchema() {
    Json item = parse(kChordRecordSchema);
    item["properties"]["bars"] = parse(R"({"type":"integer","minimum":1})");
    item["properties"]["exception"] = parse(R"({"type":"boolean"})");
    item["properties"]["note"] = parse(R"({"type":"string"})");
    Json s = Json::object();
    s["type"] = Json("array");
    s["items"] = std::move(item);
    return s;
}

Json provenance(const char* tool, std::initializer_list<std::pair<const char*, Json>> extra) {
    Json p = Json::object();
    p["tool"] = Json(tool);
    p["tool_version"] = Json(kToolVersion);
    p["library"] = Json("midigenesis theory (MG-021..MG-029)");
    for (const auto& [k, v] : extra) p[k] = v;
    return p;
}

// Shared progression generation for harmony.progression and harmony.cadence.
struct Generated {
    std::vector<theory::ProgressionStep> steps;
    KeySignature key;
    bool minor = false;
    bool flats = false;
    std::string grammar;
};

std::optional<ToolOutcome> generate(const Json& a, int bars, int barsPerChord, theory::Cadence cadence, Generated& out) {
    std::string tonic;
    if (auto e = keyFrom(a, out.key, tonic)) return contextFailure(*e);
    out.minor = isMinor(out.key);
    out.flats = prefersFlats(out.key, tonic);
    const auto grammar = theory::grammarFor(a["style"].asString("pop"), out.minor);
    out.grammar = grammar.name;
    theory::ProgressionRequest req;
    req.bars = bars;
    req.barsPerChord = barsPerChord;
    req.endCadence = cadence;
    req.exceptionRate = a["exception_rate"].asDouble(0.0);
    RandomStream rng(static_cast<std::uint64_t>(a["seed"].asInt()));
    auto r = theory::generateProgression(grammar, req, rng);
    if (!r.ok()) return fail(r.error());
    out.steps = r.value();
    return std::nullopt;
}

Json stepsJson(const Generated& g) {
    JsonArray steps;
    for (const auto& s : g.steps) {
        Json e = romanRecord(s.roman, g.key, g.flats);
        e["bars"] = Json(s.bars);
        e["exception"] = Json(s.exception);
        e["note"] = Json(clip(s.note, 256));
        steps.push_back(std::move(e));
    }
    return Json(std::move(steps));
}

std::string formedCadence(const Generated& g) {
    if (g.steps.size() < 2) return "none";
    return theory::cadenceName(theory::classifyCadence(g.steps[g.steps.size() - 2].roman, g.steps.back().roman));
}

ToolOutcome progression(const Json& a, ToolContext&) {
    Generated g;
    const std::string cadence = a["cadence"].asString("authentic");
    if (auto e = generate(a, static_cast<int>(a["bars"].asInt(8)), static_cast<int>(a["bars_per_chord"].asInt(1)), cadenceFrom(cadence), g)) return *e;
    Json r = Json::object();
    r["steps"] = stepsJson(g);
    Json c = Json::object();
    c["requested"] = Json(cadence);
    c["formed"] = Json(formedCadence(g));
    r["cadence"] = std::move(c);
    r["provenance"] = provenance("harmony.progression", {{"grammar", Json(g.grammar)}, {"minor", Json(g.minor)}, {"seed", Json(a["seed"].asInt())}});
    return ok(std::move(r));
}

ToolOutcome cadence(const Json& a, ToolContext&) {
    Generated g;
    const std::string type = a["type"].asString();
    if (auto e = generate(a, static_cast<int>(a["bars"].asInt(4)), 1, cadenceFrom(type), g)) return *e;
    Json r = Json::object();
    r["steps"] = stepsJson(g);
    r["requested"] = Json(type);
    r["formed"] = Json(formedCadence(g));
    r["provenance"] = provenance("harmony.cadence", {{"grammar", Json(g.grammar)}, {"minor", Json(g.minor)}, {"seed", Json(a["seed"].asInt())}});
    return ok(std::move(r));
}

ToolOutcome modulation(const Json& a, ToolContext&) {
    KeySignature from, to;
    std::string fromName, toName;
    Json fa = Json::object(), ta = Json::object();
    fa["key"] = a["from"];
    ta["key"] = a["to"];
    if (auto e = keyFrom(fa, from, fromName)) {
        e->path = "/from" + e->path.substr(4);
        return contextFailure(*e);
    }
    if (auto e = keyFrom(ta, to, toName)) {
        e->path = "/to" + e->path.substr(4);
        return contextFailure(*e);
    }
    if (from == to) return fail("mcp.harmony.same_key", "the source and target keys are the same", "/to");
    auto plan = theory::planModulation(from, to);
    if (!plan.ok()) return fail(plan.error());
    JsonArray before, after;
    for (const auto& r : plan.value().fromKeyRomans) before.push_back(romanRecord(r, from, prefersFlats(from, fromName)));
    for (const auto& r : plan.value().toKeyRomans) after.push_back(romanRecord(r, to, prefersFlats(to, toName)));
    Json r = Json::object();
    r["method"] = Json(plan.value().method);
    r["pivot"] = Json(plan.value().pivot);
    r["before"] = Json(std::move(before));
    r["after"] = Json(std::move(after));
    r["provenance"] = provenance("harmony.modulation", {{"from", Json(fromName + " " + from.scale)}, {"to", Json(toName + " " + to.scale)}});
    return ok(std::move(r));
}

ToolOutcome substituteTool(const Json& a, ToolContext&) {
    KeySignature key;
    std::string tonic;
    if (auto e = keyFrom(a, key, tonic)) return contextFailure(*e);
    std::vector<std::string> romans;
    const auto& in = a["romans"].asArray();
    for (std::size_t i = 0; i < in.size(); ++i) {
        const std::string r = in[i].asString();
        if (!theory::parseRoman(r).ok()) return fail("mcp.harmony.bad_roman", "'" + r + "' is not a roman numeral", "/romans/" + std::to_string(i));
        romans.push_back(r);
    }
    std::vector<bool> locked(romans.size(), false);
    if (a["locked"].isArray()) {
        const auto& l = a["locked"].asArray();
        for (std::size_t i = 0; i < l.size(); ++i) {
            const std::int64_t idx = l[i].asInt();
            if (idx >= static_cast<std::int64_t>(romans.size()))
                return fail("mcp.harmony.locked_index", "locked index " + std::to_string(idx) + " is outside the progression", "/locked/" + std::to_string(i));
            locked[static_cast<std::size_t>(idx)] = true;
        }
    }
    theory::SubstitutionOptions opt;
    opt.diatonic = a["diatonic"].asBool(true);
    opt.borrowed = a["borrowed"].asBool(true);
    opt.tritone = a["tritone"].asBool(false);
    opt.probability = a["probability"].asDouble(0.5);
    RandomStream rng(static_cast<std::uint64_t>(a["seed"].asInt()));
    const auto records = theory::substitute(romans, locked, isMinor(key), opt, rng);
    JsonArray outR, outS, recs;
    const bool flats = prefersFlats(key, tonic);
    for (const auto& r : romans) {
        outR.emplace_back(r);
        auto c = theory::romanToChord(r, key);
        outS.emplace_back(c.ok() ? c.value().symbol(flats) : std::string());
    }
    for (const auto& rec : records) {
        Json e = Json::object();
        e["index"] = Json(static_cast<std::int64_t>(rec.index));
        e["from"] = Json(rec.from);
        e["to"] = Json(rec.to);
        e["rule"] = Json(rec.rule);
        recs.push_back(std::move(e));
    }
    Json r = Json::object();
    r["romans"] = Json(std::move(outR));
    r["symbols"] = Json(std::move(outS));
    r["records"] = Json(std::move(recs));
    r["provenance"] = provenance("harmony.substitute", {{"seed", Json(a["seed"].asInt())}, {"minor", Json(isMinor(key))}});
    return ok(std::move(r));
}

ToolOutcome voicing(const Json& a, ToolContext&) {
    KeySignature key;
    std::string tonic;
    if (auto e = keyFrom(a, key, tonic)) return contextFailure(*e);
    std::vector<theory::Chord> chords;
    std::vector<std::string> texts;
    const auto& in = a["chords"].asArray();
    for (std::size_t i = 0; i < in.size(); ++i) {
        auto c = chordFrom(in[i].asString(), key);
        if (!c.ok()) return errorOutcome(c.error().code + ": " + c.error().message, "/chords/" + std::to_string(i));
        chords.push_back(c.value());
        texts.push_back(in[i].asString());
    }
    theory::VoiceLeadingOptions opt;
    if (a["voices"].isArray()) {
        opt.voices.clear();
        for (const auto& v : a["voices"].asArray()) {
            if (v["low"].asInt() > v["high"].asInt()) return fail("mcp.context.register", "a voice range has low above high", "/voices");
            opt.voices.push_back({static_cast<int>(v["low"].asInt()), static_cast<int>(v["high"].asInt())});
        }
    }
    opt.forbidCrossing = a["forbid_crossing"].asBool(true);
    opt.maxSpacing = static_cast<int>(a["max_spacing"].asInt(12));
    opt.requireRoot = a["require_root"].asBool(true);
    auto res = theory::voiceLead(chords, opt);
    if (!res.ok()) return fail(res.error());
    if (res.value().size() != chords.size()) return fail("mcp.harmony.voicing", "no voicing satisfies the ranges and rules");
    const bool flats = prefersFlats(key, tonic);
    JsonArray vs;
    std::int64_t total = 0;
    for (std::size_t k = 0; k < chords.size(); ++k) {
        const auto& p = res.value()[k];
        std::int64_t move = 0;
        if (k)
            for (std::size_t i = 0; i < p.size() && i < res.value()[k - 1].size(); ++i) move += std::llabs(static_cast<long long>(p[i] - res.value()[k - 1][i]));
        total += move;
        JsonArray names;
        for (int x : p) names.emplace_back(theory::spellPitchClass(theory::pc(x), flats) + std::to_string(x / 12 - 1));
        Json e = Json::object();
        e["chord"] = Json(texts[k]);
        e["symbol"] = Json(chords[k].symbol(flats));
        e["pitches"] = intArray(p);
        e["names"] = Json(std::move(names));
        e["movement"] = Json(move);
        vs.push_back(std::move(e));
    }
    Json r = Json::object();
    r["voicings"] = Json(std::move(vs));
    r["total_movement"] = Json(total);
    r["provenance"] = provenance("harmony.voicing", {{"voices", Json(static_cast<std::int64_t>(opt.voices.size()))}});
    return ok(std::move(r));
}

// ---------------- harmony.apply ----------------

ToolOutcome apply(const Json& a, ToolContext& ctx) {
    auto target = resolveTarget(a, ctx);
    if (!target.ok()) return fail(target.error());
    const std::string name = a["harmony"].asString();
    const mgl::HarmonyStmt* h = nullptr;
    for (const auto& x : target.value().project->plan.harmonies)
        if (x.name == name) h = &x;
    if (!h) return fail("mcp.harmony.unknown_harmony", "the plan has no harmony with that name", "/harmony");
    mgl::Transaction tx;
    tx.baseRevision = a["base_revision"].asString();
    JsonArray bars;
    const auto& revs = a["revisions"].asArray();
    for (std::size_t i = 0; i < revs.size(); ++i) {
        const int bar = static_cast<int>(revs[i]["bar"].asInt());
        for (const auto& l : h->locks)
            if (bar >= l.from && bar <= l.to)
                return fail("mcp.harmony.locked_bar", "bar " + std::to_string(bar) + " of harmony '" + name + "' is locked in the plan",
                            "/revisions/" + std::to_string(i) + "/bar");
        mgl::TxOp op;
        op.kind = mgl::TxOpKind::ReviseChord;
        op.harmony = name;
        op.bar = bar;
        for (const auto& c : revs[i]["chords"].asArray()) op.chords.push_back(c.asString());
        tx.ops.push_back(std::move(op));
        bars.emplace_back(bar);
    }
    // MG-2362: the cadence rows (planned, ensemble, goal) of every section that uses the harmony, before and after.
    auto cadence = [&](Json& r, const mgl::Project& before, const mgl::Project& after) {
        const auto rows = analysis::harmonyCadenceRows(before, after, name);
        r["cadence"] = analysis::harmonyCadenceRowsJson(rows);
        r["truncated"] = Json(rows.truncated);
        r["cadence_note"] = Json(analysis::kHarmonyCadenceNote);
    };
    if (a["preview"].asBool(false)) {
        // Preview: the same transaction on a copy of the target, kept in memory only; no candidate is stored.
        mgl::Project work = *target.value().project;
        const mgl::Project before = work;
        auto receipt = mgl::applyTransaction(work, tx);
        if (!receipt.ok) {
            std::string msg = "transaction refused";
            for (const auto& d : receipt.diagnostics)
                if (d.severity == mgl::Severity::Error) { msg = d.code + ": " + d.message; break; }
            return fail("mcp.workspace.transaction_refused", msg);
        }
        if (const auto st = orch::checkLocksBeforeSaving(before.score, work.score); !st.ok())
            return fail("mcp.workspace.transaction_refused", st.error().code + ": " + st.error().message);
        Json r = Json::object();
        r["preview"] = Json(true);
        r["project_id"] = Json(a["project_id"].asString());
        r["base_revision"] = Json(receipt.beforeRevision);
        r["chords_changed"] = Json(static_cast<std::int64_t>(receipt.diff.chordsChanged.size()));
        cadence(r, before, work);
        noteEngineSwaps(r, receipt.engineSwaps);
        r["provenance"] = provenance("harmony.apply", {{"harmony", Json(name)}, {"bars", Json(std::move(bars))}, {"preview", Json(true)},
                                                       {"transaction", Json(clip(mgl::transactionToJson(tx).dump(), 8192))}});
        return ok(std::move(r));
    }
    auto c = ctx.workspace->createCandidate(a["session_id"].asString(), a["project_id"].asString(), tx, a["candidate_id"].asString(""));
    if (!c.ok()) return fail(c.error());
    const Candidate& cand = *c.value();
    Json r = Json::object();
    r["candidate_id"] = Json(cand.id);
    r["project_id"] = Json(cand.projectId);
    r["base_revision"] = Json(cand.baseRevision);
    r["revision"] = Json(cand.revision);
    r["chords_changed"] = Json(static_cast<std::int64_t>(cand.diff.chordsChanged.size()));
    cadence(r, *target.value().project, cand.project);
    noteEngineSwaps(r, cand.engineSwaps);
    r["provenance"] = provenance("harmony.apply", {{"harmony", Json(name)}, {"bars", Json(std::move(bars))},
                                                   {"transaction", Json(clip(mgl::transactionToJson(tx).dump(), 8192))}});
    return ok(std::move(r));
}

Json styleSchema() { return enumSchema(styles(), "harmonic style grammar (default pop)"); }

}  // namespace

void registerHarmonyTools(ToolRegistry& r) {
    const std::vector<std::string> cadences{"authentic", "half", "plagal", "deceptive", "none"};
    const std::vector<std::string> cadenceTypes{"authentic", "half", "plagal", "deceptive"};
    Json progIn = objectSchema({{"key", keySchema()}, {"style", styleSchema()}, {"bars", intSchema(1, 64, "length in bars (default 8)")},
                                {"bars_per_chord", intSchema(1, 8, "bars per chord (default 1); bars must be divisible by it")},
                                {"cadence", enumSchema(cadences, "ending cadence (default authentic)")},
                                {"exception_rate", numberSchema(0, 1, "probability of a labelled out-of-grammar chord (default 0)")},
                                {"seed", seedSchema()}},
                               {"seed"});
    Json progOut = parse(R"({"type":"object","required":["steps","cadence","provenance"],"properties":{
        "cadence":{"type":"object","required":["requested","formed"],"properties":{"requested":{"type":"string"},"formed":{"type":"string"}}},
        "provenance":{"type":"object"}}})");
    progOut["properties"]["steps"] = stepsSchema();
    addTool(r, "harmony.progression", "Generate a chord progression",
            "Generates a chord progression in a key from a style grammar (pop, classical, jazz, trance, ambient, modal) with a given "
            "length, bars per chord and ending cadence, deterministically from a seed. Returns roman numerals, chord symbols, pitch "
            "classes and harmonic functions, and the cadence actually formed. Changes nothing.",
            std::move(progIn), std::move(progOut), {"catalog.read"}, SideEffect::ReadOnly, progression);

    Json cadIn = objectSchema({{"key", keySchema()}, {"type", enumSchema(cadenceTypes, "cadence to plan")}, {"style", styleSchema()},
                               {"bars", intSchema(2, 16, "length of the approach in chords/bars (default 4)")}, {"seed", seedSchema()}},
                              {"type", "seed"});
    Json cadOut = parse(R"({"type":"object","required":["steps","requested","formed","provenance"],"properties":{
        "requested":{"type":"string"},"formed":{"type":"string"},"provenance":{"type":"object"}}})");
    cadOut["properties"]["steps"] = stepsSchema();
    addTool(r, "harmony.cadence", "Plan a cadence",
            "Plans a short progression in a key that ends with the requested cadence (authentic V-I, half ending on V, plagal IV-I, "
            "deceptive V-vi) and reports the cadence the ending actually forms. Deterministic from a seed; changes nothing.",
            std::move(cadIn), std::move(cadOut), {"catalog.read"}, SideEffect::ReadOnly, cadence);

    Json recList = Json::object();
    recList["type"] = Json("array");
    recList["items"] = parse(kChordRecordSchema);
    Json modOut = parse(R"({"type":"object","required":["method","pivot","before","after","provenance"],"properties":{
        "method":{"type":"string","enum":["pivot","direct"]},"pivot":{"type":"string"},"provenance":{"type":"object"}}})");
    modOut["properties"]["before"] = recList;
    modOut["properties"]["after"] = recList;
    addTool(r, "harmony.modulation", "Plan a modulation",
            "Plans a modulation between two keys: through a pivot chord common to both keys when one exists (preferring a "
            "pre-dominant in the new key), otherwise directly, ending with V7-I in the new key. Returns the chords before and after "
            "the boundary as roman numerals and symbols. Changes nothing.",
            objectSchema({{"from", keySchema()}, {"to", keySchema()}}, {"from", "to"}), std::move(modOut), {"catalog.read"},
            SideEffect::ReadOnly, modulation);

    Json romans = Json::object();
    romans["type"] = Json("array");
    romans["minItems"] = Json(1);
    romans["maxItems"] = Json(64);
    romans["items"] = stringSchema(1, 16, "roman numeral, e.g. I, ii7, V/V, bVI");
    Json lockedIdx = Json::object();
    lockedIdx["type"] = Json("array");
    lockedIdx["maxItems"] = Json(64);
    lockedIdx["items"] = intSchema(0, 63, "0-based position that must not change");
    Json subOut = parse(R"({"type":"object","required":["romans","symbols","records","provenance"],"properties":{
        "romans":{"type":"array","items":{"type":"string"}},"symbols":{"type":"array","items":{"type":"string"}},
        "records":{"type":"array","items":{"type":"object","required":["index","from","to","rule"],"properties":{
          "index":{"type":"integer","minimum":0},"from":{"type":"string"},"to":{"type":"string"},"rule":{"type":"string"}}}},
        "provenance":{"type":"object"}}})");
    addTool(r, "harmony.substitute", "Propose chord substitutions",
            "Proposes chord substitutions on a roman-numeral progression in a key (diatonic, borrowed and tritone rule families, "
            "probability) deterministically from a seed. Locked positions are never changed; every substitution names its rule. "
            "Changes nothing.",
            objectSchema({{"romans", romans}, {"key", keySchema()}, {"locked", lockedIdx}, {"diatonic", parse(R"({"type":"boolean"})")},
                          {"borrowed", parse(R"({"type":"boolean"})")}, {"tritone", parse(R"({"type":"boolean"})")},
                          {"probability", numberSchema(0, 1, "chance of substituting an eligible chord (default 0.5)")}, {"seed", seedSchema()}},
                         {"romans", "seed"}),
            std::move(subOut), {"catalog.read"}, SideEffect::ReadOnly, substituteTool);

    Json voices = Json::object();
    voices["type"] = Json("array");
    voices["minItems"] = Json(2);
    voices["maxItems"] = Json(6);
    voices["items"] = objectSchema({{"low", intSchema(0, 127, "lowest pitch")}, {"high", intSchema(0, 127, "highest pitch")}}, {"low", "high"});
    voices["description"] = Json("voice ranges from bass to top (default 48-64, 55-69, 60-74, 64-79)");
    Json chordList = chordsSchema();
    chordList["minItems"] = Json(1);
    Json voiceOut = parse(R"({"type":"object","required":["voicings","total_movement","provenance"],"properties":{
        "voicings":{"type":"array","items":{"type":"object","required":["chord","symbol","pitches","names","movement"],"properties":{
          "chord":{"type":"string"},"symbol":{"type":"string"},"pitches":{"type":"array","items":{"type":"integer","minimum":0,"maximum":127}},
          "names":{"type":"array","items":{"type":"string"}},"movement":{"type":"integer","minimum":0}}}},
        "total_movement":{"type":"integer","minimum":0},"provenance":{"type":"object"}}})");
    addTool(r, "harmony.voicing", "Voice a chord sequence",
            "Voices chords (symbols or roman numerals in a key) for configurable voice ranges with minimal total voice movement, "
            "no crossing and bounded spacing by default. Returns pitches low to high, note names and per-chord movement. Changes "
            "nothing.",
            objectSchema({{"chords", chordList}, {"key", keySchema()}, {"voices", voices}, {"forbid_crossing", parse(R"({"type":"boolean"})")},
                          {"max_spacing", intSchema(1, 24, "largest interval between adjacent upper voices (default 12)")},
                          {"require_root", parse(R"({"type":"boolean"})")}},
                         {"chords"}),
            std::move(voiceOut), {"catalog.read"}, SideEffect::ReadOnly, voicing);

    Json revChords = Json::object();
    revChords["type"] = Json("array");
    revChords["minItems"] = Json(1);
    revChords["maxItems"] = Json(4);
    revChords["items"] = stringSchema(1, 32, "chord symbol or roman numeral, as in MGL harmony bars");
    Json revs = Json::object();
    revs["type"] = Json("array");
    revs["minItems"] = Json(1);
    revs["maxItems"] = Json(64);
    revs["items"] = objectSchema({{"bar", intSchema(1, 10000, "1-based bar over the expanded progression")}, {"chords", revChords}}, {"bar", "chords"});
    addTool(r, "harmony.apply", "Revise harmony bars as a candidate",
            "Revises bars of a named harmony of an opened project (or of one of its candidates) as a temporary candidate through one "
            "MGL transaction: all revisions or none, the base revision must match, bars locked in the plan and chords locked in the "
            "score are refused, and neither the project nor any file is changed.",
            objectSchema({{"session_id", parse(kSessionIdSchema)}, {"project_id", parse(kProjectIdSchema)}, {"candidate_id", parse(kCandidateIdSchema)},
                          {"base_revision", parse(kRevisionSchema)}, {"harmony", stringSchema(1, 64, "harmony name in the plan")}, {"revisions", revs},
                          {"preview", parse(R"j({"type":"boolean","description":"MG-2362: true returns the cadence rows without storing a candidate (default false)"})j")}},
                         {"session_id", "project_id", "base_revision", "harmony", "revisions"}),
            parse(R"j({"type":"object","required":["project_id","base_revision","chords_changed","provenance"],"properties":{
              "candidate_id":{"type":"string","pattern":"^c_[0-9a-f]{32}$","description":"present unless preview"},"project_id":{"type":"string"},
              "base_revision":{"type":"string"},"revision":{"type":"string","description":"present unless preview"},
              "chords_changed":{"type":"integer","minimum":0},"preview":{"type":"boolean"},
              "cadence":{"type":"array","maxItems":64,"description":"MG-2362: one row per section using the harmony (planned, ensemble, agrees, goal, goal_met; before and after)","items":{"type":"object"}},
              "truncated":{"type":"boolean"},"cadence_note":{"type":"string"},"provenance":{"type":"object"}}})j"),
            {"candidate.write", "score.read"}, SideEffect::CandidateWrite, apply);
}

}  // namespace mg::mcp
