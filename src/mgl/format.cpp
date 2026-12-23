// MGL canonical formatter and version migration (MG-156). Contract: specs/156-mg-156-canonical-formatter/contracts/
// formatter.md. The printer walks the AST in a fixed order; every printed construct is re-read by the MG-149 parser
// into the same AST (verified by tests over all fixtures and generated plans).
#include "midigenesis/core/private_marks.h"
#include "midigenesis/mgl/format.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <set>
#include <sstream>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/lexer.h"
#include "midigenesis/theory/theory.h"

namespace mg::mgl {
namespace {

std::string upper(std::string s) {
    for (char& c : s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}

class Printer {
public:
    explicit Printer(DiagnosticSink& sink) : sink_(sink) {}

    std::string document(const Document& d) {
        if (d.version != kMglVersion) refuse("/mgl_version", "only MGL " + std::to_string(kMglVersion) + " can be printed");
        line("MGL " + std::to_string(kMglVersion));
        if (d.title) line("COMPOSITION " + quoted(*d.title));
        if (d.genre) line("GENRE " + upper(*d.genre));
        if (d.style) line("STYLE " + upper(*d.style));  // MG-1959
        if (d.repeatChannels) line("CHANNELS REPEAT");
        if (d.arrangeEnergy) line("ARRANGE ENERGY");  // MG-3756
        if (d.ppq) line("PPQ " + std::to_string(*d.ppq));
        if (d.pickup) line("PICKUP " + d.pickup->toString());
        if (d.key) line("KEY " + d.key->tonic + "_" + upper(d.key->mode));
        if (d.scale) line("SCALE " + upper(*d.scale));
        if (d.tuning) {  // MG-1424
            std::string s = "TUNING " + upper(d.tuning->name);
            for (std::size_t i = 0; i < d.tuning->cents.size(); ++i) s += " " + number(d.tuning->cents[i], "/tuning/cents/" + std::to_string(i));
            line(s);
        }
        for (std::size_t i = 0; i < d.tempos.size(); ++i) {
            const TempoStmt& t = d.tempos[i];
            std::string s = "TEMPO " + number(t.bpm, "/tempos/" + std::to_string(i) + "/bpm");
            if (t.at) s += " AT " + position(*t.at);
            line(s);
        }
        if (d.cueSeconds) line("CUE " + number(*d.cueSeconds, "/cue_seconds") + " SECONDS");  // MG-2339
        for (std::size_t i = 0; i < d.meters.size(); ++i) {
            const MeterStmt& m = d.meters[i];
            std::string s = meterText(m.numerator, m.denominator, "/meters/" + std::to_string(i));
            if (m.bar) s += " AT BAR " + std::to_string(*m.bar);
            line(s);
        }
        for (std::size_t i = 0; i < d.sections.size(); ++i) section(d.sections[i], "/sections/" + std::to_string(i));
        for (std::size_t i = 0; i < d.harmonies.size(); ++i) harmony(d.harmonies[i], "/harmonies/" + std::to_string(i));
        for (std::size_t i = 0; i < d.themes.size(); ++i) theme(d.themes[i], "/themes/" + std::to_string(i));
        for (std::size_t i = 0; i < d.phrases.size(); ++i) phrase(d.phrases[i], "/phrases/" + std::to_string(i));
        for (std::size_t i = 0; i < d.tracks.size(); ++i) track(d.tracks[i], "/tracks/" + std::to_string(i));
        for (std::size_t i = 0; i < d.patches.size(); ++i) patch(d.patches[i], "/patches/" + std::to_string(i));
        return out_;
    }

private:
    DiagnosticSink& sink_;
    std::string out_;

    void line(const std::string& s) { out_ += s + "\n"; }
    void refuse(const std::string& path, const std::string& why) {
        sink_.error("mgl.fmt.unrepresentable", "the canonical text cannot express this value: " + why, path, {},
                    "keep the plan as JSON or change the value");
    }
    static std::string block(const std::vector<std::string>& items) {
        if (items.empty()) return "{ }";
        std::string s = "{ ";
        for (std::size_t i = 0; i < items.size(); ++i) s += (i ? "; " : "") + items[i];
        return s + " }";
    }

    // Shortest exact decimal without exponent, within the lexer's 18-digit limits.
    std::string number(double v, const std::string& path) {
        if (!std::isfinite(v)) { refuse(path, "non-finite number"); return "0"; }
        if (v == 0.0) return "0";
        char buf[512];
        auto r = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::fixed);
        if (r.ec != std::errc()) { refuse(path, "number out of printable range"); return "0"; }
        std::string s(buf, r.ptr);
        const std::string digits = s[0] == '-' ? s.substr(1) : s;
        const auto dot = digits.find('.');
        const std::size_t intLen = dot == std::string::npos ? digits.size() : dot;
        const std::size_t fracLen = dot == std::string::npos ? 0 : digits.size() - dot - 1;
        if (intLen > 18 || fracLen > 18) refuse(path, "number " + s.substr(0, 40) + " needs more than 18 digits before or after the point");
        return s;
    }

    // The text form of a metre takes one to six digits on each side; a JSON plan can hold any whole number.
    std::string meterText(int numerator, int denominator, const std::string& path) {
        if (numerator < 0 || numerator > 999999) refuse(path + "/numerator", "a metre has 1 to 6 digits on each side");
        if (denominator < 0 || denominator > 999999) refuse(path + "/denominator", "a metre has 1 to 6 digits on each side");
        return "METER " + std::to_string(numerator) + "/" + std::to_string(denominator);
    }

    std::string nameOnly(const std::string& n, const std::string& path) {
        if (isKeyword(n)) refuse(path, "'" + n + "' is a keyword where the grammar accepts only identifiers");
        return n;
    }

    static std::string position(const BeatPosition& p) {
        std::string s = "BAR " + std::to_string(p.bar);
        if (!(p.beat == Rational(1))) s += " BEAT " + beatToString(p.beat);
        return s;
    }

    static std::string quoted(const std::string& t) {
        std::string s = "\"";
        for (unsigned char c : t) {
            switch (c) {
                case '"': s += "\\\""; break;
                case '\\': s += "\\\\"; break;
                case '\n': s += "\\n"; break;
                case '\t': s += "\\t"; break;
                case '\r': s += "\\r"; break;
                default:
                    if (c < 0x20 || c == 0x7F) {
                        char buf[16];
                        std::snprintf(buf, sizeof buf, "\\u{%X}", static_cast<unsigned>(c));
                        s += buf;
                    } else {
                        s.push_back(static_cast<char>(c));
                    }
            }
        }
        return s + "\"";
    }

    void section(const SectionStmt& s, const std::string& p) {
        std::vector<std::string> items;
        if (s.type) items.push_back("TYPE " + upper(*s.type));
        if (s.energy) {
            std::string e = "ENERGY " + number(*s.energy, p + "/energy");
            if (s.energyTo) e += " TO " + number(*s.energyTo, p + "/energy_to");
            items.push_back(e);
        } else if (s.energyTo) {
            refuse(p + "/energy_to", "an energy ramp end without a start energy");
        }
        if (s.tension) items.push_back("TENSION " + number(*s.tension, p + "/tension"));
        if (s.velocity) items.push_back("VELOCITY " + std::to_string(*s.velocity) + (s.velocityTo ? " TO " + std::to_string(*s.velocityTo) : ""));
        else if (s.velocityTo) refuse(p + "/velocity_to", "an end velocity without a start velocity");
        if (s.harmony) items.push_back("HARMONY " + *s.harmony);
        for (std::size_t k = 0; k < s.levels.size(); ++k) {  // MG-1404
            const BarLevel& b = s.levels[k];
            const std::string bp = p + "/levels/" + std::to_string(k);
            if (!b.intensity && !b.polyphony) refuse(bp, "a bar level without an intensity or a polyphony");
            items.push_back((b.from == b.to ? "BAR " + std::to_string(b.from) : "BARS " + std::to_string(b.from) + ".." + std::to_string(b.to)) +
                            (b.intensity ? " INTENSITY " + number(*b.intensity, bp + "/intensity") : "") +
                            (b.polyphony ? " POLYPHONY " + std::to_string(*b.polyphony) : ""));
        }
        if (s.ending) {  // MG-3759
            std::string e = "ENDING " + upper(*s.ending);
            if (s.endingBeat) e += " AT BEAT " + beatToString(*s.endingBeat);
            if (s.endingBars) e += " " + std::to_string(*s.endingBars) + " BARS";
            items.push_back(e);
        } else if (s.endingBeat || s.endingBars) {
            refuse(p + "/ending", "an ending beat or length without an ENDING");
        }
        std::string l = "SECTION " + s.name + " " + std::to_string(s.bars) + " BARS";
        if (!items.empty()) l += " " + block(items);
        line(l);
    }

    std::string bars(const std::vector<HarmonyBar>& bs, const std::string& p) {
        std::string s;
        for (std::size_t i = 0; i < bs.size(); ++i) {
            if (i) s += " | ";
            const HarmonyBar& b = bs[i];
            const std::string bp = p + "/" + std::to_string(i);
            if (b.isGroup()) {
                s += "[ " + bars(b.group, bp + "/bars") + " ]";
                if (b.repeat < 1 || b.repeat > 999999) refuse(bp + "/repeat", "repeat count outside 1..999999");
                else if (b.repeat != 1) s += " x" + std::to_string(b.repeat);
            } else {
                for (std::size_t c = 0; c < b.chords.size(); ++c) s += (c ? " " : "") + b.chords[c];
            }
        }
        return s;
    }

    void harmony(const HarmonyStmt& h, const std::string& p) {
        std::vector<std::string> items;
        if (h.voicing) items.push_back("VOICING " + upper(*h.voicing));
        for (const auto& c : h.cadences) items.push_back("CADENCE " + upper(c.type) + (c.bar ? " AT BAR " + std::to_string(*c.bar) : ""));
        for (const auto& m : h.modulations) items.push_back("MODULATE " + m.tonic + "_" + upper(m.mode) + " AT BAR " + std::to_string(m.bar));
        for (const auto& l : h.locks)
            items.push_back(l.from == l.to ? "LOCK BAR " + std::to_string(l.from) : "LOCK BARS " + std::to_string(l.from) + ".." + std::to_string(l.to));
        std::string body = bars(h.bars, p + "/bars");
        for (const auto& it : items) body += "; " + it;
        line("HARMONY " + h.name + " { " + body + " }");
    }

    std::string transform(const MotifTransform& t, const std::string& p) {
        const bool semis = t.semitones.has_value(), axis = t.axis.has_value(), factor = t.factor.has_value(), range = t.from || t.to;
        auto shapeOk = [&](bool s, bool a, bool f, bool r) { return !t.steps && semis == s && axis == a && factor == f && range == r; };
        if (t.op == "diatonic" && t.steps && !semis && !axis && !factor && !range) return "DIATONIC " + std::to_string(*t.steps);
        if (t.op == "transpose" && shapeOk(true, false, false, false)) return "TRANSPOSE " + std::to_string(*t.semitones);
        if (t.op == "invert" && shapeOk(false, true, false, false)) return "INVERT " + *t.axis;
        if (t.op == "retrograde" && shapeOk(false, false, false, false)) return "RETROGRADE";
        if ((t.op == "augment" || t.op == "diminish") && shapeOk(false, false, true, false) && t.factor->num > 0)
            return upper(t.op) + " " + beatToString(*t.factor);
        if (t.op == "fragment" && t.from && t.to && shapeOk(false, false, false, true))
            return "FRAGMENT " + std::to_string(*t.from) + ".." + std::to_string(*t.to);
        refuse(p, "transform '" + t.op + "' with arguments that do not match the operation");
        return "RETROGRADE";
    }

    void theme(const ThemeStmt& t, const std::string& p) {
        std::vector<std::string> items;
        if (t.meter) items.push_back(meterText(t.meter->numerator, t.meter->denominator, p + "/meter"));  // MG-1400
        if (t.pickup) items.push_back("PICKUP " + t.pickup->toString());  // MG-1478
        if (!t.motif.empty()) {
            std::string s = "MOTIF";
            for (const auto& m : t.motif) s += " " + (m == kRest ? std::string("R") : m);
            items.push_back(s);
        }
        if (t.intervals) {
            std::string s = "INTERVALS " + t.intervals->start;
            for (const auto& st : t.intervals->steps) s += " " + (st ? std::to_string(*st) : std::string("R"));
            items.push_back(s);
        }
        if (!t.rhythm.empty()) {
            std::string s = "RHYTHM";
            for (const auto& d : t.rhythm) s += " " + d.toString();
            items.push_back(s);
        }
        if (t.development) items.push_back("DEVELOPMENT " + upper(*t.development));
        for (std::size_t k = 0; k < t.transforms.size(); ++k)
            items.push_back("TRANSFORM " + transform(t.transforms[k], p + "/transforms/" + std::to_string(k)));
        line("THEME " + t.name + (t.from ? " FROM " + *t.from : "") + " " + block(items));
    }

    void phrase(const PhraseStmt& ph, const std::string& p) {
        std::vector<std::string> items;
        for (std::size_t k = 0; k < ph.items.size(); ++k) {
            const PhraseItem& it = ph.items[k];
            const std::string ip = p + "/items/" + std::to_string(k);
            if (it.rest) {
                items.push_back("REST " + it.rest->toString());
                continue;
            }
            const std::string ref = it.ref.value_or("");
            if (ref == "REST") refuse(ip + "/ref", "a reference named REST reads as a rest");
            std::string s = ref;
            for (std::size_t q = 0; q < it.transforms.size(); ++q) s += " " + transform(it.transforms[q], ip + "/transforms/" + std::to_string(q));
            items.push_back(s);
        }
        line("PHRASE " + ph.name + " " + block(items));
    }

    void track(const TrackStmt& t, const std::string& p) {
        std::vector<std::string> items;
        if (t.engine) items.push_back("ENGINE " + nameOnly(*t.engine, p + "/engine"));
        if (t.role) items.push_back("ROLE " + upper(*t.role));
        if (t.follow) {
            if (t.follow->kind == FollowKind::Harmony)
                items.push_back("FOLLOW HARMONY " + nameOnly(t.follow->target, p + "/follow/target") +
                                (t.follow->mode ? (*t.follow->mode == FollowMode::Transpose ? " TRANSPOSE" : *t.follow->mode == FollowMode::Relative ? " RELATIVE" : " SNAP") : ""));
            else items.push_back("FOLLOW TRACK " + t.follow->target);
        }
        if (t.registerLow && t.registerHigh) items.push_back("REGISTER " + *t.registerLow + ".." + *t.registerHigh);
        if (t.theme) items.push_back("THEME " + *t.theme);
        if (t.variation) items.push_back("VARIATION " + number(*t.variation, p + "/variation"));
        for (const auto& [k, v] : t.params)
            items.push_back("PARAM " + nameOnly(k, p + "/params/" + k) + " = " + number(v, p + "/params/" + k));
        if (!t.sections.empty()) {
            std::string s = "SECTIONS ";
            for (std::size_t i = 0; i < t.sections.size(); ++i) s += (i ? ", " : "") + t.sections[i];
            items.push_back(s);
        }
        if (t.channel) items.push_back("CHANNEL " + std::to_string(*t.channel));
        if (t.program) items.push_back("PROGRAM " + std::to_string(*t.program));
        if (!t.drumMap.empty()) {
            std::string notes = "DRUM_MAP";
            for (const int n : t.drumMap) notes += " " + std::to_string(n);
            items.push_back(notes);
        }
        if (t.maxLeap) items.push_back("MAX_LEAP " + std::to_string(*t.maxLeap));
        if (t.keyChange) items.push_back("KEY_CHANGE " + upper(*t.keyChange));  // MG-3760
        if (t.instrument) items.push_back("INSTRUMENT " + *t.instrument);
        if (t.density) items.push_back("DENSITY " + number(*t.density, p + "/density"));
        for (std::size_t k = 0; k < t.overrides.size(); ++k) {
            const SectionOverride& o = t.overrides[k];
            const std::string op = p + "/overrides/" + std::to_string(k);
            std::vector<std::string> ov;
            if (o.engine) ov.push_back("ENGINE " + nameOnly(*o.engine, op + "/engine"));
            if (o.theme) {  // MG-617; MG-880: a keyword is a valid theme name (parser name rule)
                std::string s = "THEME " + *o.theme;
                for (std::size_t q = 0; q < o.themeTransforms.size(); ++q)  // MG-2370: phrase-item form
                    s += " " + transform(o.themeTransforms[q], op + "/theme_transforms/" + std::to_string(q));
                ov.push_back(s);
            }
            for (const AnchorStmt& n : o.anchors)  // MG-3812
                ov.push_back("ANCHOR " + n.pitch + " AT " + position(n.at) + " LENGTH " + n.length.toString() +
                             (n.velocity ? " VELOCITY " + std::to_string(*n.velocity) : ""));
            if (o.density) ov.push_back("DENSITY " + number(*o.density, op + "/density"));
            for (const auto& [pk, pv] : o.params) ov.push_back("PARAM " + nameOnly(pk, op + "/params/" + pk) + " = " + number(pv, op + "/params/" + pk));
            if (o.variation) ov.push_back("VARIATION " + number(*o.variation, op + "/variation"));
            for (const auto& curve : o.controllers)
                ov.push_back("CC " + std::to_string(curve.controller) + " = " + std::to_string(curve.from) + (curve.to ? " TO " + std::to_string(*curve.to) : ""));
            if (o.mute) ov.push_back("MUTE");
            items.push_back("IN " + o.section + " " + block(ov));
        }
        line("TRACK " + t.name + " " + block(items));
    }

    void patch(const PatchStmt& ps, const std::string& p) {
        std::vector<std::string> ops;
        for (std::size_t k = 0; k < ps.ops.size(); ++k) {
            const PatchOp& o = ps.ops[k];
            const std::string op = p + "/ops/" + std::to_string(k);
            const bool hasTarget = o.target.has_value(), hasPitch = o.pitch.has_value(), hasAt = o.at.has_value(), hasLen = o.length.has_value(),
                       hasVel = o.velocity.has_value(), hasArt = o.articulation.has_value(), hasCtl = o.controller.has_value(), hasVal = o.value.has_value();
            const int argCount = int(hasTarget) + int(hasPitch) + int(hasAt) + int(hasLen) + int(hasVel) + int(hasArt) + int(hasCtl) + int(hasVal);
            std::string s;
            if (o.op == "clear" && argCount == int(hasTarget)) {
                s = "CLEAR " + upper(o.target.value_or("all"));
            } else if (o.op == "note" && hasPitch && hasAt && hasLen && !hasTarget && !hasCtl && !hasVal) {
                s = "NOTE " + *o.pitch + " AT " + position(*o.at) + " LENGTH " + o.length->toString();
                if (hasVel) s += " VELOCITY " + std::to_string(*o.velocity);
                if (hasArt) s += " ARTICULATION " + upper(*o.articulation);
            } else if (o.op == "velocity" && hasVel && argCount == 1) {
                s = "VELOCITY " + std::to_string(*o.velocity);
            } else if (o.op == "articulation" && hasArt && argCount == 1) {
                s = "ARTICULATION " + upper(*o.articulation);
            } else if (o.op == "cc" && hasCtl && hasVal && hasAt && argCount == 3) {
                s = "CC " + std::to_string(*o.controller) + " = " + std::to_string(*o.value) + " AT " + position(*o.at);
            } else if (o.op == "bend" && hasVal && hasAt && argCount == 2) {
                s = "BEND " + std::to_string(*o.value) + " AT " + position(*o.at);
            } else if (o.op == "pressure" && hasVal && hasAt && argCount == 2 + int(hasPitch)) {
                s = "PRESSURE " + (hasPitch ? *o.pitch + " " : std::string()) + std::to_string(*o.value) + " AT " + position(*o.at);
            } else {
                refuse(op, "patch operation '" + o.op + "' with arguments that do not match the operation");
                continue;
            }
            ops.push_back(s);
        }
        const std::string region = ps.from == ps.to ? "BAR " + std::to_string(ps.from) : "BARS " + std::to_string(ps.from) + ".." + std::to_string(ps.to);
        line("PATCH TRACK " + ps.track + " " + region + " " + block(ops));
    }
};

Diagnostic note(const std::string& code, const std::string& message, const std::string& path, const std::string& hint) {
    Diagnostic d;
    d.severity = Severity::Note;
    d.code = code;
    d.message = message;
    d.path = path;
    d.hint = hint;
    return d;
}

Diagnostic error(const std::string& code, const std::string& message, const std::string& path, const std::string& hint) {
    Diagnostic d = note(code, message, path, hint);
    d.severity = Severity::Error;
    return d;
}

// ---------------- legacy round-1 song plan (version 0) -> MGL 1 ----------------
Result<Json> legacyToMgl1(const Json& in, std::vector<Diagnostic>& notes) {
    auto bad = [](const std::string& why) { return Result<Json>::fail("mgl.migrate.invalid_legacy", why); };
    if (!in.isObject()) return bad("a legacy plan must be a JSON object");
    JsonObject out;
    out["mgl_version"] = Json(1);
    static const std::set<std::string> kKnown = {"title", "tempo", "key", "meter", "sections", "tracks"};
    for (const auto& [k, v] : in.asObject())
        if (!kKnown.count(k))
            notes.push_back(note("mgl.migrate.dropped_field", "legacy field '" + sanitizeText(k, 256) + "' has no MGL 1 equivalent and was dropped", "/" + sanitizeText(k, 256),
                                 "keep it outside the plan if it is still needed"));
    if (in.contains("title")) {
        if (!in["title"].isString()) return bad("title must be a string");
        const std::string t = in["title"].asString();
        if (!t.empty()) {
            if (t.size() > kMaxTitleBytes || !isValidUtf8(t)) return bad("title is not a valid MGL title");
            out["title"] = Json(t);
        }
    }
    if (!in["tempo"].isNumber()) return bad("tempo must be a number");
    JsonObject tempo;
    tempo["bpm"] = Json(in["tempo"].asDouble());
    out["tempos"] = Json(JsonArray{Json(std::move(tempo))});
    const Json& key = in["key"];
    if (!key.isObject() || !key["tonic"].isInt() || key["tonic"].asInt() < 0 || key["tonic"].asInt() > 11 || !key["scale"].isString() ||
        !isEnumWord(key["scale"].asString()))
        return bad("key needs tonic 0..11 and a lowercase scale name");
    const int tonic = static_cast<int>(key["tonic"].asInt());
    const std::string scale = key["scale"].asString();
    JsonObject k;
    k["tonic"] = Json(theory::spellPitchClass(tonic, theory::keyPrefersFlats(tonic, scale)));
    k["mode"] = Json(scale);
    out["key"] = Json(std::move(k));
    const Json& meter = in["meter"];
    if (!meter.isArray() || meter.asArray().size() != 2 || !meter.asArray()[0].isInt() || !meter.asArray()[1].isInt())
        return bad("meter must be [numerator, denominator]");
    // docs/lab/macos.md MAC-TEST-028: values the MGL text cannot carry are refused here instead of being cast and printed
    // as text that does not parse again (METER -1/4, a bar count wrapped to 0).
    {
        const std::int64_t num = meter.asArray()[0].asInt();
        const std::int64_t den = meter.asArray()[1].asInt();
        if (num < 1 || num > std::numeric_limits<std::int32_t>::max())
            return bad("meter numerator must be a whole number from 1 (got " + std::to_string(num) + ")");
        if (den < 1 || den > std::numeric_limits<std::int32_t>::max() || (den & (den - 1)) != 0)
            return bad("meter denominator must be a power of two (got " + std::to_string(den) + ")");
    }
    JsonObject m;
    m["numerator"] = Json(static_cast<int>(meter.asArray()[0].asInt()));
    m["denominator"] = Json(static_cast<int>(meter.asArray()[1].asInt()));
    out["meters"] = Json(JsonArray{Json(std::move(m))});
    if (!in["sections"].isArray()) return bad("sections must be an array");
    JsonArray sections, harmonies;
    for (std::size_t i = 0; i < in["sections"].asArray().size(); ++i) {
        const Json& s = in["sections"].asArray()[i];
        if (!s.isObject() || !s["label"].isString() || !s["bars"].isInt()) return bad("section " + std::to_string(i) + " needs a label and integer bars");
        const std::string label = s["label"].asString();
        if (!isIdentifier(label) || label.size() + 8 > kMaxIdentifierLength)
            return bad("section label '" + label + "' is not an MGL identifier (letters, digits, '_'; at most 56 characters)");
        if (s["bars"].asInt() < 0 || s["bars"].asInt() > std::numeric_limits<std::int32_t>::max())
            return bad("section '" + label + "' bars must be a whole number from 0 to 2147483647 (got " + std::to_string(s["bars"].asInt()) + ")");
        JsonObject o;
        o["name"] = Json(label);
        o["bars"] = Json(static_cast<int>(s["bars"].asInt()));
        if (s["type"].isString() && !s["type"].asString().empty()) {
            if (!isEnumWord(s["type"].asString())) return bad("section type '" + s["type"].asString() + "' is not a lowercase word");
            o["type"] = Json(s["type"].asString());
        }
        if (s["energy"].isNumber()) o["energy"] = Json(s["energy"].asDouble());
        if (s["harmony"].isString() && !s["harmony"].asString().empty()) {
            std::istringstream words(s["harmony"].asString());
            JsonArray bars;
            for (std::string w; words >> w;) {
                if (!isRomanNumeral(w) && !isChordSymbol(w)) return bad("harmony item '" + w + "' in section '" + label + "' is not a chord or roman numeral");
                bars.emplace_back(JsonArray{Json(w)});
            }
            if (!bars.empty()) {
                const std::string hname = label + "_harmony";
                JsonObject h;
                h["name"] = Json(hname);
                h["bars"] = Json(std::move(bars));
                harmonies.emplace_back(std::move(h));
                o["harmony"] = Json(hname);
            }
        }
        sections.emplace_back(std::move(o));
    }
    if (!sections.empty()) out["sections"] = Json(std::move(sections));
    if (!harmonies.empty()) out["harmonies"] = Json(std::move(harmonies));
    if (!in["tracks"].isArray()) return bad("tracks must be an array");
    JsonArray tracks;
    std::map<std::string, int> roleCount;
    for (std::size_t i = 0; i < in["tracks"].asArray().size(); ++i) {
        const Json& t = in["tracks"].asArray()[i];
        if (!t.isObject() || !t["role"].isString() || !roleFromName(t["role"].asString()).ok())
            return bad("track " + std::to_string(i) + " has no known role");
        const std::string role = t["role"].asString();
        const int n = ++roleCount[role];
        JsonObject o;
        o["name"] = Json(upper(role) + (n > 1 ? "_" + std::to_string(n) : ""));
        o["role"] = Json(role);
        for (const char* f : {"engine", "instrument"}) {
            if (!t[f].isString() || t[f].asString().empty()) continue;
            if (!isIdentifier(t[f].asString())) return bad(std::string("track ") + std::to_string(i) + " " + f + " '" + t[f].asString() + "' is not an identifier");
            o[f] = Json(t[f].asString());
        }
        if (t.contains("notes"))
            notes.push_back(note("mgl.migrate.dropped_field", "legacy track notes have no MGL 1 equivalent and were dropped",
                                 "/tracks/" + std::to_string(i) + "/notes", "keep the notes outside the plan if they are still needed"));
        tracks.emplace_back(std::move(o));
    }
    if (!tracks.empty()) out["tracks"] = Json(std::move(tracks));
    return Json(std::move(out));
}

}  // namespace

static FormatResult formatTextImpl(const Document& doc) {
    DiagnosticSink sink(200);
    Printer printer(sink);
    std::string text = printer.document(doc);
    FormatResult r;
    if (!sink.hasErrors()) r.text = doc.privateText ? withPrivateLine(std::move(text)) : std::move(text);  // MG-4340
    r.diagnostics = sink.take();
    return r;
}

const MigrationRegistry& MigrationRegistry::builtin() {
    static const MigrationRegistry reg = [] {
        MigrationRegistry r;
        r.steps.push_back(MigrationStep{kLegacyPlanVersion, "round1_song_plan_to_mgl1", legacyToMgl1});
        return r;
    }();
    return reg;
}

VersionInfo detectVersion(const Json& j, int current) {
    VersionInfo info;
    if (!j.isObject()) {
        info.error = error("mgl.migrate.unknown_format", "the document is not a JSON object", "", "an MGL document is a JSON object with \"mgl_version\"");
        return info;
    }
    if (j.contains("mgl_version")) {
        const Json& v = j["mgl_version"];
        if (!v.isInt()) {
            info.error = error("mgl.migrate.bad_version", "mgl_version must be an integer", "/mgl_version", "write \"mgl_version\": " + std::to_string(current));
            return info;
        }
        const std::int64_t n = v.asInt();
        if (n > current) {
            info.error = error("mgl.migrate.newer_version",
                               "the document is MGL " + std::to_string(n) + " but this build supports up to MGL " + std::to_string(current), "/mgl_version",
                               "use a newer MidiGenesis; documents are never down-converted");
            return info;
        }
        if (n < 1) {
            info.error = error("mgl.migrate.unsupported_version", "MGL version " + std::to_string(n) + " was never released", "/mgl_version",
                               "use mgl_version 1, or omit it only for a legacy round-1 song plan");
            return info;
        }
        info.version = static_cast<int>(n);
        return info;
    }
    if (j.contains("genre") && j.contains("tempo") && j.contains("sections") && j.contains("tracks")) {
        info.version = kLegacyPlanVersion;
        return info;
    }
    info.error = error("mgl.migrate.unknown_format", "the document has no mgl_version and is not a legacy round-1 song plan", "/mgl_version",
                       "add \"mgl_version\": " + std::to_string(current));
    return info;
}

MigrationResult migrateJson(const Json& j, const MigrationRegistry& registry, int target) {
    MigrationResult r;
    VersionInfo v = detectVersion(j, target);
    if (!v.version) {
        r.diagnostics.push_back(*v.error);
        return r;
    }
    r.fromVersion = *v.version;
    Json doc = j;
    for (int at = *v.version; at < target; ++at) {
        auto step = std::find_if(registry.steps.begin(), registry.steps.end(), [&](const MigrationStep& s) { return s.from == at; });
        if (step == registry.steps.end()) {
            r.diagnostics.push_back(error("mgl.migrate.no_path", "no migration from version " + std::to_string(at) + " to " + std::to_string(at + 1), "",
                                          "this document cannot be converted by this build"));
            return r;
        }
        auto next = step->apply(doc, r.diagnostics);
        if (!next.ok()) {
            const std::string code = next.error().code.rfind("mgl.migrate.", 0) == 0 ? next.error().code : std::string("mgl.migrate.step_failed");
            r.diagnostics.push_back(error(code, "migration step '" + step->name + "' failed: " + next.error().message, "",
                                          "fix the document so it can be converted, or rewrite it in the current version"));
            return r;
        }
        doc = std::move(next.value());
        r.applied.push_back(step->name);
    }
    r.json = std::move(doc);
    return r;
}

static FormatResult formatSourceImpl(std::string_view source, OutputForm form, const ParseLimits& limits) {
    FormatResult out;
    std::size_t i = source.substr(0, 3) == "\xEF\xBB\xBF" ? 3 : 0;
    while (i < source.size() && (source[i] == ' ' || source[i] == '\t' || source[i] == '\n' || source[i] == '\r')) ++i;
    std::optional<Document> doc;
    if (i < source.size() && (source[i] == '{' || source[i] == '[')) {
        if (source.size() > limits.lex.maxBytes) {
            out.diagnostics.push_back(error("mgl.schema.too_large", "document is " + std::to_string(source.size()) + " bytes; limit is " +
                                                                        std::to_string(limits.lex.maxBytes), "", "split the plan"));
            return out;
        }
        Json::Limits jl;
        jl.maxBytes = limits.lex.maxBytes;
        auto parsed = Json::parse(source.substr(i), jl);
        if (!parsed.ok()) {
            out.diagnostics.push_back(error("mgl.schema.json_parse", parsed.error().message + " (" + parsed.error().code + ")", "",
                                            "the document must be one well-formed JSON object"));
            return out;
        }
        MigrationResult m = migrateJson(parsed.value());
        out.diagnostics = m.diagnostics;
        if (!m.ok()) return out;
        LoadResult loaded = fromJson(*m.json);
        for (auto& d : loaded.diagnostics) out.diagnostics.push_back(std::move(d));
        if (!loaded.ok()) return out;
        doc = std::move(loaded.document);
    } else {
        ParseResult parsed = parseText(source, limits);
        out.diagnostics = parsed.diagnostics;
        if (!parsed.ok()) return out;
        std::size_t comments = lex(source, limits.lex).comments;
        if (parsed.document->privateText && comments > 0) --comments;  // MG-4340: this remark stays
        if (comments > 0)
            out.diagnostics.push_back(note("mgl.fmt.comments_dropped",
                                           std::to_string(comments) + (comments == 1 ? " comment was" : " comments were") +
                                               " dropped (comments are not part of the plan)",
                                           "", "keep notes in the COMPOSITION title or outside the plan"));
        doc = std::move(parsed.document);
    }
    if (form == OutputForm::Json) {
        if (doc->privateText) {  // MG-4340
            out.diagnostics.push_back(error("private.no_json", "this plan comes from a song with private parts, and the JSON form can't say so", "", "write the plan as MGL text"));
            return out;
        }
        out.text = dumpCanonical(*doc);
        return out;
    }
    FormatResult printed = formatText(*doc);
    for (auto& d : printed.diagnostics) out.diagnostics.push_back(std::move(d));
    out.text = std::move(printed.text);
    return out;
}

// MG-166: results of the public entry points carry bounded, sanitized diagnostics.
FormatResult formatText(const Document& doc) {
    FormatResult r = formatTextImpl(doc);
    boundDiagnostics(r.diagnostics);
    return r;
}

FormatResult formatSource(std::string_view source, OutputForm form, const ParseLimits& limits) {
    FormatResult r = formatSourceImpl(source, form, limits);
    boundDiagnostics(r.diagnostics);
    return r;
}

}  // namespace mg::mgl
