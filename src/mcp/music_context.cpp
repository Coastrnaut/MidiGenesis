// MG-187+ musical context for MCP tools (see music_context.h).
#include "music_context.h"

#include <utility>

#include "midigenesis/mgl/ast.h"
#include "midigenesis/theory/theory.h"
#include "tools/tool_support.h"

namespace mg::mcp::music {

using namespace support;

Json seedSchema() { return intSchema(0, kMaxSeed, "random seed; the same seed and inputs always give the same result"); }

Json keySchema() {
    return objectSchema({{"tonic", stringSchema(1, 2, "tonic pitch class, e.g. C, F#, Bb", "^[A-G](#|b)?$")},
                         {"scale", stringSchema(1, 32, "registered scale or mode name, e.g. major, minor, dorian", "^[a-z][a-z0-9_]*$")}},
                        {"tonic", "scale"});
}

Json meterSchema() {
    Json den = Json::object();
    den["type"] = Json("integer");
    JsonArray e;
    for (int d : {1, 2, 4, 8, 16, 32}) e.emplace_back(d);
    den["enum"] = Json(std::move(e));
    den["description"] = Json("beat unit (power of two)");
    return objectSchema({{"numerator", intSchema(1, 32, "beats per bar")}, {"denominator", den}}, {"numerator", "denominator"});
}

Json chordsSchema() {
    Json s = Json::object();
    s["type"] = Json("array");
    s["maxItems"] = Json(static_cast<std::int64_t>(kMaxChords));
    s["items"] = stringSchema(1, 32, "chord symbol (e.g. Dm7, F/A) or roman numeral in the key (e.g. ii7, V/V)");
    s["description"] = Json("one chord per bar from start_bar, repeated cyclically; default the key's tonic triad");
    return s;
}

std::vector<std::string> roleNames() {
    std::vector<std::string> v;
    for (int i = 0; i <= static_cast<int>(TrackRole::Other); ++i) v.push_back(roleName(static_cast<TrackRole>(i)));
    return v;
}

Json roleSchema() { return enumSchema(roleNames(), "track role the material is for"); }

void addContextProperties(Json& s, bool withRole) {
    Json& p = s["properties"];
    p["key"] = keySchema();
    p["meter"] = meterSchema();
    p["bpm"] = numberSchema(20, 400, "tempo in quarter notes per minute (default 120)");
    p["start_bar"] = intSchema(1, 1000, "first bar, 1-based (default 1)");
    p["bars"] = intSchema(1, kMaxBars, "number of bars (default 8)");
    p["chords"] = chordsSchema();
    p["low"] = intSchema(0, 127, "lowest MIDI pitch (default by role)");
    p["high"] = intSchema(0, 127, "highest MIDI pitch (default by role)");
    if (withRole) p["role"] = roleSchema();
}

void defaultRegister(TrackRole role, int& low, int& high) {
    switch (role) {
        case TrackRole::Drums: case TrackRole::Percussion: low = 27; high = 87; break;
        case TrackRole::Bass: low = 28; high = 60; break;
        case TrackRole::Pad: case TrackRole::Strings: case TrackRole::Piano: case TrackRole::Chords: low = 48; high = 84; break;
        case TrackRole::Arpeggio: low = 55; high = 91; break;
        default: low = 60; high = 91; break;
    }
}

std::optional<ContextError> keyFrom(const Json& args, KeySignature& key, std::string& tonicName) {
    tonicName = "C";
    std::string scale = "major";
    if (args.contains("key")) {
        tonicName = args["key"]["tonic"].asString();
        scale = args["key"]["scale"].asString();
    }
    auto pcr = theory::pitchClassFromName(tonicName);
    if (!pcr.ok()) return ContextError{"mcp.context.bad_tonic", "unknown tonic '" + tonicName + "'", "/key/tonic"};
    if (!theory::findScale(scale).ok())
        return ContextError{"mcp.context.unknown_scale", "unknown scale '" + scale + "'; use a registered scale name", "/key/scale"};
    key = KeySignature{pcr.value(), scale};
    return std::nullopt;
}

bool prefersFlats(const KeySignature& key, const std::string& tonicName) {
    if (tonicName.size() > 1 && tonicName[1] == 'b') return true;
    if (tonicName.size() > 1 && tonicName[1] == '#') return false;
    return theory::keyPrefersFlats(key.tonic, key.scale);
}

Result<theory::Chord> chordFrom(const std::string& text, const KeySignature& key) {
    if (mgl::isRomanNumeral(text)) {
        auto r = theory::romanToChord(text, key);
        if (!r.ok()) return Error{"mcp.context.bad_chord", "roman numeral '" + text + "' cannot be realized in the key: " + r.error().message};
        return r;
    }
    auto c = theory::parseChordSymbol(text);
    if (!c.ok()) return Error{"mcp.context.bad_chord", "'" + text + "' is neither a chord symbol nor a roman numeral"};
    return c;
}

namespace {

std::string tonicTriad(const KeySignature& key, const std::string& tonicName) {
    auto s = theory::findScale(key.scale);
    if (!s.ok() || s.value().intervals.size() < 5) return tonicName;
    const int third = s.value().intervals[2], fifth = s.value().intervals[4];
    if (third == 3 && fifth == 6) return tonicName + "dim";
    if (third == 3) return tonicName + "m";
    if (third == 4 && fifth == 8) return tonicName + "aug";
    return tonicName;
}

}  // namespace

std::optional<ContextError> buildContext(const Json& args, TrackRole role, BuiltContext& out) {
    gen::StrategyInput& in = out.input;
    in.role = role;
    if (auto e = keyFrom(args, in.ctx.key, out.tonicName)) return e;
    out.preferFlats = prefersFlats(in.ctx.key, out.tonicName);
    const double bpm = args["bpm"].asDouble(120.0);
    in.ctx.timeMap = TimeMap(480);
    in.ctx.timeMap.setTempo(0, bpm);
    const int num = static_cast<int>(args["meter"]["numerator"].asInt(4));
    const int den = static_cast<int>(args["meter"]["denominator"].asInt(4));
    if (num != 4 || den != 4) in.ctx.timeMap.setMeter(0, num, den);
    in.startBar = static_cast<int>(args["start_bar"].asInt(1)) - 1;
    in.bars = static_cast<int>(args["bars"].asInt(8));
    defaultRegister(role, in.low, in.high);
    if (args.contains("low")) in.low = static_cast<int>(args["low"].asInt());
    if (args.contains("high")) in.high = static_cast<int>(args["high"].asInt());
    if (in.low >= in.high) return ContextError{"mcp.context.register", "low must be below high", "/low"};
    std::vector<std::string> texts;
    if (args.contains("chords") && args["chords"].size() > 0)
        for (const auto& c : args["chords"].asArray()) texts.push_back(c.asString());
    else
        texts.push_back(tonicTriad(in.ctx.key, out.tonicName));
    std::vector<std::pair<theory::Chord, std::string>> chords;
    for (std::size_t i = 0; i < texts.size(); ++i) {
        auto c = chordFrom(texts[i], in.ctx.key);
        if (!c.ok()) return ContextError{c.error().code, c.error().message, "/chords/" + std::to_string(i)};
        chords.emplace_back(c.value(), texts[i]);
    }
    in.ctx.chords.clear();
    out.chordTexts.clear();
    for (int b = 0; b < in.bars; ++b) {
        const auto& [ch, text] = chords[static_cast<std::size_t>(b) % chords.size()];
        const int bar = in.startBar + b;
        ChordEvent e;
        e.start = in.ctx.timeMap.barToTick(bar);
        e.duration = in.ctx.timeMap.ticksPerBar(bar);
        e.symbol = ch.symbol(out.preferFlats);
        if (mgl::isRomanNumeral(text)) e.roman = text;
        e.root = ch.root;
        e.pitchClasses = ch.pitchClasses();
        e.bass = ch.bass;
        in.ctx.chords.push_back(std::move(e));
        out.chordTexts.push_back(text);
    }
    Json sum = Json::object();
    sum["tonic"] = Json(out.tonicName);
    sum["scale"] = Json(in.ctx.key.scale);
    Json meter = Json::object();
    meter["numerator"] = Json(num);
    meter["denominator"] = Json(den);
    sum["meter"] = std::move(meter);
    sum["bpm"] = Json(bpm);
    sum["ppq"] = Json(in.ctx.timeMap.ppq());
    sum["start_bar"] = Json(in.startBar + 1);
    sum["bars"] = Json(in.bars);
    sum["low"] = Json(in.low);
    sum["high"] = Json(in.high);
    sum["role"] = Json(roleName(role));
    JsonArray used;
    for (std::size_t i = 0; i < chords.size(); ++i) used.emplace_back(chords[i].second);
    sum["chords"] = Json(std::move(used));
    out.summary = std::move(sum);
    return std::nullopt;
}

ToolOutcome contextFailure(const ContextError& e) { return errorOutcome(e.code + ": " + e.message, e.path); }

Json notesJson(const std::vector<Note>& notes, const TimeMap& tm) {
    JsonArray a;
    for (const auto& n : notes) {
        const BarPosition bp = tm.tickToBar(n.start);
        Json e = Json::object();
        e["start"] = Json(static_cast<std::int64_t>(n.start));
        e["duration"] = Json(static_cast<std::int64_t>(n.duration));
        e["end"] = Json(static_cast<std::int64_t>(n.end()));
        e["bar"] = Json(bp.bar + 1);
        e["tick_in_bar"] = Json(static_cast<std::int64_t>(bp.tickInBar));
        e["pitch"] = Json(n.pitch);
        e["velocity"] = Json(n.velocity);
        a.push_back(std::move(e));
    }
    return Json(std::move(a));
}

Json noteItemSchema() {
    return parse(R"({"type":"object","required":["start","duration","end","bar","tick_in_bar","pitch","velocity"],"properties":{
        "start":{"type":"integer","minimum":0},"duration":{"type":"integer","minimum":0},"end":{"type":"integer","minimum":0},
        "bar":{"type":"integer","minimum":1},"tick_in_bar":{"type":"integer","minimum":0},
        "pitch":{"type":"integer","minimum":0,"maximum":127},"velocity":{"type":"integer","minimum":0,"maximum":127}}})");
}

}  // namespace mg::mcp::music
