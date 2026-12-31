// MG-2994: the readable report of `studio theory check --report` (see the header).
#include "midigenesis/theory/check_report.h"

#include <string>
#include <vector>

#include "midigenesis/theory/checkers.h"

namespace mg::theory {

namespace {

struct Convention {
    const char* rule;
    const char* document;
    int version;
    const char* section;  // a number in the document, or the version 2 label
    const char* title;
};

// The written conventions: theory-definitions.md sections 3-11 (version 1) and theory-definitions-v2.md V11.
const Convention kConventions[] = {
    {"vl.parallel_fifths", "theory-definitions.md", 1, "3", "parallel fifths"},
    {"vl.parallel_octaves_unisons", "theory-definitions.md", 1, "4", "parallel octaves and unisons"},
    {"vl.hidden_outer", "theory-definitions.md", 1, "5", "hidden (direct) fifths and octaves in the outer voices"},
    {"vl.voice_crossing", "theory-definitions.md", 1, "6", "voice crossing"},
    {"vl.spacing_upper", "theory-definitions.md", 1, "7", "spacing wider than an octave between adjacent upper voices"},
    {"vl.range", "theory-definitions.md", 1, "8", "range against the instrument profile"},
    {"vl.unresolved_leading_tone", "theory-definitions.md", 1, "9", "unresolved leading tone"},
    {"vl.unresolved_seventh", "theory-definitions.md", 1, "10", "unresolved chordal seventh"},
    {"cad.type", "theory-definitions.md", 1, "11", "cadence type at phrase ends (a classification, not a fault)"},
    {"vl.dim_to_perfect_fifth", "theory-definitions-v2.md", 2, "V11", "diminished to perfect fifth in similar motion"},
};

const Convention* conventionOf(const std::string& rule) {
    for (const auto& c : kConventions)
        if (rule == c.rule) return &c;
    return nullptr;
}

std::string familyOfRule(const std::string& rule) {
    if (rule.rfind("metric.", 0) == 0) return "metric";
    if (rule.rfind("cad.", 0) == 0) return "cadence";
    return "voice";
}

std::string pitchName(int pitch) {
    static const char* names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    if (pitch < 0 || pitch > 127) return "pitch not recorded";
    return std::string(names[pitch % 12]) + std::to_string(pitch / 12 - 1);  // 60 = C4
}

const JsonArray& arrayOf(const Json& j) {
    static const JsonArray empty;
    return j.isArray() ? j.asArray() : empty;
}

struct Place {
    int bar = 0;
    double beat = 1.0;
};

// As the checkers locate a tick: the song's meter, or 4/4 at 480 ticks per quarter for a note list.
Place placeOf(const Composition* song, Tick t) {
    if (song) {
        const auto bp = song->timeMap.tickToBar(t);
        const Tick perBeat = song->timeMap.ticksPerBeat(bp.bar);
        return {bp.bar + 1, 1.0 + double(bp.tickInBar) / double(perBeat > 0 ? perBeat : 480)};
    }
    return {int(t / 1920) + 1, 1.0 + double(t % 1920) / 480.0};
}

class Locator {
public:
    Locator(const Json& finding, const Composition* song) : f_(finding), song_(song) {
        for (const auto& v : arrayOf(f_["voices"])) voices_.push_back(v.asString());
        for (const auto& t : arrayOf(f_["tracks"])) tracks_.push_back(t);
    }

    Json notes() const {
        Json out = Json::array();
        const bool metric = f_["evidence"]["witness"].isObject();
        const Json& src = metric ? f_["evidence"]["witness"] : f_["evidence"];
        const std::size_t nv = voices_.empty() ? 1 : voices_.size();
        if (src["from"]["pitches"].isArray() && src["to"]["pitches"].isArray()) {
            for (const char* role : {"from", "to"}) {
                const Json& side = src[role];
                const auto& ps = side["pitches"].asArray();
                for (std::size_t k = 0; k < nv; ++k) {
                    std::size_t idx = k;
                    if (metric && src["ranks"].isArray() && k < src["ranks"].size()) idx = static_cast<std::size_t>(src["ranks"].asArray()[k].asInt());
                    const Json pitch = idx < ps.size() && ps[idx].isInt() ? ps[idx] : Json();
                    out.push(note(k, pitch, side["tick"].isInt() ? side["tick"].asInt() : f_["tick"].asInt(), role));
                }
            }
            return out;
        }
        if (src["pitch"].isInt()) {
            const Tick t = src["tick"].isInt() ? src["tick"].asInt() : f_["tick"].asInt();
            for (std::size_t k = 0; k < nv; ++k) out.push(note(k, k == 0 ? src["pitch"] : Json(), t, "at"));
            return out;
        }
        for (std::size_t k = 0; k < nv; ++k) out.push(note(k, Json(), f_["tick"].asInt(), "at"));
        return out;
    }

private:
    Json note(std::size_t k, const Json& pitch, Tick tick, const char* role) const {
        Json n = Json::object();
        n["voice"] = k < voices_.size() ? voices_[k] : std::string("(no voice)");
        if (tracks_.size() == voices_.size() && k < tracks_.size()) n["track"] = tracks_[k];
        else if (tracks_.size() == 1) n["track"] = tracks_[0];
        else n["track"] = Json();
        n["pitch"] = pitch;
        n["pitch_name"] = pitch.isInt() ? pitchName(static_cast<int>(pitch.asInt())) : std::string("pitch not recorded");
        n["tick"] = Json(static_cast<std::int64_t>(tick));
        if (tick == f_["tick"].asInt() && f_["bar"].isInt() && f_["beat"].isNumber()) {
            n["bar"] = f_["bar"];  // the finding's own place
            n["beat"] = Json(f_["beat"].asDouble());
        } else {
            const Place p = placeOf(song_, tick);
            n["bar"] = p.bar;
            n["beat"] = p.beat;
        }
        n["role"] = role;
        return n;
    }

    const Json& f_;
    const Composition* song_;
    std::vector<std::string> voices_;
    std::vector<Json> tracks_;
};

// Every finding object (it has a rule_id) of every `findings` list inside a family, and every not-applicable entry of
// every `not_applicable` list, in document order. The cadence family holds two readings of the song (its field `mode`);
// each of their findings and entries gets the field `reading`.
void collect(const Json& j, bool cadence, std::vector<Json>& findings, std::vector<Json>& notApplicable) {
    if (!j.isObject()) return;
    const std::size_t firstFinding = findings.size(), firstEntry = notApplicable.size();
    for (const auto& [key, value] : j.asObject()) {
        if (key == "findings" && value.isArray()) {
            for (const auto& f : value.asArray())
                if (f.isObject() && f["rule_id"].isString()) findings.push_back(f);
        } else if (key == "not_applicable" && value.isArray()) {
            for (const auto& n : value.asArray())
                if (n.isObject() && n["rule_id"].isString()) notApplicable.push_back(n);
        } else if (value.isObject()) {
            collect(value, cadence, findings, notApplicable);
        }
    }
    if (!cadence || !j["mode"].isString()) return;
    for (std::size_t i = firstFinding; i < findings.size(); ++i) findings[i]["reading"] = j["mode"];
    for (std::size_t i = firstEntry; i < notApplicable.size(); ++i) notApplicable[i]["reading"] = j["mode"];
}

Json entryOf(const Json& f, const std::string& family, const Composition* song) {
    const std::string rule = f["rule_id"].asString();
    Json e = Json::object();
    e["rule_id"] = rule;
    e["family"] = family == "metric" ? "metric" : family == "cadence" ? "cadence" : "definitions";
    Json conv = Json::object();
    if (family == "metric") {
        conv["document"] = "voice.* formulas";
        conv["version"] = 1;
        conv["section"] = Json();
        conv["title"] = f["metric"].asString(rule) + ": a descriptive rate, not a verdict";
        e["scope"] = "metric";
        e["definitions_version"] = 1;
        e["formula_version"] = "voice.* formulas version 1";
        e["definitions_sha256"] = Json();
    } else {
        const std::string sha = f["definitions_sha256"].asString();
        const int version = sha == kTheoryDefinitionsV2Sha256 ? 2 : 1;
        const Convention* c = conventionOf(rule);
        conv["document"] = c ? c->document : (version == 2 ? "theory-definitions-v2.md" : "theory-definitions.md");
        conv["version"] = version;
        if (c && c->section[0] >= '0' && c->section[0] <= '9') conv["section"] = std::stoi(c->section);
        else conv["section"] = c ? Json(c->section) : Json();
        conv["title"] = c ? c->title : rule;
        if (family == "cadence") e["scope"] = "classification";
        else e["scope"] = f["evidence"]["scope"].asString() == "convention" ? "convention" : "sourced";
        e["definitions_version"] = version;
        e["definitions_sha256"] = sha.empty() ? Json() : Json(sha);
    }
    e["convention"] = conv;
    if (family == "cadence") {
        e["kind"] = f["subtype"];
        e["reading"] = f["reading"];
    }
    e["severity"] = f["severity"].isString() ? f["severity"] : Json();
    e["tick"] = f["tick"];
    e["located_notes"] = Locator(f, song).notes();
    return e;
}

}  // namespace

Json checkReport(const Json& checkResult, const Composition* song) {
    const Json& families = checkResult["families"];
    Json entries = Json::array();
    std::vector<Json> notApplicable;
    Json refusals = Json::array();
    std::vector<std::string> familyNa;  // families not applicable as a whole (reason)
    for (const char* family : {"voice", "metric", "cadence"}) {
        const Json& fam = families[family];
        if (!fam.isObject()) continue;
        if (fam["error"].isObject()) {
            Json r = Json::object();
            r["family"] = family;
            r["code"] = fam["error"]["code"];
            r["message"] = fam["error"]["message"];
            refusals.push(std::move(r));
            continue;
        }
        if (fam["not_applicable"].isObject()) {  // the whole family did not run (a note list for metric or cadence)
            Json n = Json::object();
            n["family"] = family;
            n["reason"] = fam["not_applicable"]["reason"];
            notApplicable.push_back(n);
            continue;
        }
        std::vector<Json> found;
        collect(fam, std::string(family) == "cadence", found, notApplicable);
        for (const auto& f : found) entries.push(entryOf(f, family, song));
    }

    Json rules = Json::array();
    for (const auto& idJson : arrayOf(checkResult["rules"])) {
        const std::string id = idJson.asString();
        Json line = Json::object();
        line["rule_id"] = id;
        line["outcome"] = checkResult["rule_outcomes"][id];
        Json na = Json::array();
        for (const auto& n : notApplicable) {
            const bool forRule = n["rule_id"].isString() ? n["rule_id"].asString() == id
                                                          : n["family"].asString() == familyOfRule(id);
            if (!forRule) continue;
            Json e = Json::object();
            e["reason"] = n["reason"];
            e["cause"] = n["cause"].asString("");
            if (n["reading"].isString()) e["reading"] = n["reading"];
            if (n["tick"].isInt()) {
                e["tick"] = n["tick"];
                const Place p = placeOf(song, n["tick"].asInt());
                e["bar"] = p.bar;
                e["beat"] = p.beat;
            }
            na.push(std::move(e));
        }
        line["not_applicable"] = na;
        rules.push(std::move(line));
    }

    Json j = Json::object();
    j["schema"] = kCheckReportSchema;
    j["entries"] = entries;
    j["rules"] = rules;
    j["refusals"] = refusals;
    j["note"] = "conventions, versions and places are read from the check's own findings; nothing is re-measured";
    if (!song) j["note"] = j["note"].asString() + "; a note list is in 4/4 at 480 ticks per quarter (the check refuses any other), so every place is counted that way";
    return j;
}

}  // namespace mg::theory
