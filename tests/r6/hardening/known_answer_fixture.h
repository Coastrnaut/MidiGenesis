#pragma once
// MG-658 (R6-251): loader of the known-answer fixtures (schema mg.r6.known_answers/1, see
// specs/658-mg-658-test-hardening-round-5-requirements-without-a-di/contracts/known-answer-fixtures.md). Qt-free.
#include <cmath>
#include <cstdio>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"

namespace mg::r6ka {

struct Expect {
    std::string metric;
    std::optional<double> raw;           // known value
    std::string unknownReason;           // substring of the unknown explanation (when !raw)
    std::string explanation;             // optional substring of a known value's explanation
};

struct Case {
    std::string name;
    Composition composition;
    std::vector<Expect> expect;
};

inline std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

inline std::optional<TrackRole> roleFrom(const std::string& s) {
    if (s == "drums") return TrackRole::Drums;
    if (s == "bass") return TrackRole::Bass;
    if (s == "piano") return TrackRole::Piano;
    if (s == "lead") return TrackRole::Lead;
    if (s == "pad") return TrackRole::Pad;
    if (s == "strings") return TrackRole::Strings;
    if (s == "percussion") return TrackRole::Percussion;
    if (s == "other") return TrackRole::Other;
    return std::nullopt;
}

// Loads every case of `path` whose family equals `family`; on error returns false with `err` naming the case.
inline bool loadCases(const std::string& path, const std::string& family, std::vector<Case>& out, std::string& err) {
    auto parsed = Json::parse(readFile(path));
    if (!parsed.ok()) { err = "fixture is not JSON: " + path; return false; }
    const Json& doc = parsed.value();
    if (doc["schema"].asString() != "mg.r6.known_answers/1") { err = "schema is not mg.r6.known_answers/1"; return false; }
    if (doc["family"].asString() != family) { err = "family is not " + family; return false; }
    if (!doc["cases"].isArray() || doc["cases"].size() == 0) { err = "no cases"; return false; }
    for (const Json& c : doc["cases"].asArray()) {
        Case k;
        k.name = c["name"].asString();
        if (k.name.empty()) { err = "case without name"; return false; }
        if (c["derivation"].asString().empty()) { err = k.name + ": no derivation"; return false; }
        Composition& comp = k.composition;
        comp.timeMap = TimeMap(static_cast<int>(c["ppq"].asInt(480)));
        if (c["tempos"].isArray())
            for (const Json& t : c["tempos"].asArray()) comp.timeMap.setTempo(t.asArray().at(0).asInt(), t.asArray().at(1).asDouble());
        if (c["meters"].isArray())
            for (const Json& m : c["meters"].asArray())
                comp.timeMap.setMeter(static_cast<int>(m.asArray().at(0).asInt()), static_cast<int>(m.asArray().at(1).asInt()),
                                      static_cast<int>(m.asArray().at(2).asInt()));
        if (c["sections"].isArray())
            for (const Json& s : c["sections"].asArray()) {
                Section sec;
                sec.label = s["label"].asString();
                sec.type = "custom";
                sec.startBar = static_cast<int>(s["startBar"].asInt());
                sec.bars = static_cast<int>(s["bars"].asInt());
                comp.sections.push_back(sec);
            }
        if (c["motifs"].isArray())
            for (const Json& m : c["motifs"].asArray()) {
                MotifDef d;
                d.id = m.asString();
                d.degrees = {0, 1, 2};
                d.durations = {480, 480, 480};
                d.provenance = "mg658 fixture";
                comp.motifs.push_back(d);
            }
        if (!c["tracks"].isArray()) { err = k.name + ": no tracks array"; return false; }
        for (const Json& t : c["tracks"].asArray()) {
            Track tr;
            tr.id = comp.allocateId();
            tr.name = t["name"].asString();
            auto role = roleFrom(t["role"].asString());
            if (!role) { err = k.name + ": unknown role " + t["role"].asString(); return false; }
            tr.role = *role;
            tr.channel = static_cast<int>(t["channel"].asInt(0));
            for (const Json& n : t["notes"].asArray()) {
                const auto& a = n.asArray();
                if (a.size() < 4 || a.size() > 5) { err = k.name + ": malformed note in track " + tr.name; return false; }
                Note x;
                x.id = comp.allocateId();
                x.start = a[0].asInt();
                x.duration = a[1].asInt();
                x.pitch = static_cast<int>(a[2].asInt());
                x.velocity = static_cast<int>(a[3].asInt());
                if (a.size() == 5) x.motifId = a[4].asString();
                tr.notes.push_back(x);
            }
            comp.tracks.push_back(std::move(tr));
        }
        if (!c["expect"].isObject() || c["expect"].size() == 0) { err = k.name + ": no expect"; return false; }
        for (const auto& [id, e] : c["expect"].asObject()) {
            Expect x;
            x.metric = id;
            if (e.contains("raw")) x.raw = e["raw"].asDouble();
            else if (e.contains("unknown")) x.unknownReason = e["unknown"].asString();
            else { err = k.name + ": " + id + " needs raw or unknown"; return false; }
            x.explanation = e["explanation"].asString();
            k.expect.push_back(x);
        }
        out.push_back(std::move(k));
    }
    return true;
}

// Compares one expectation with a computed (unknown, value, explanation); returns "" or the failure text.
inline std::string compare(const Case& k, const Expect& e, bool unknown, double value, const std::string& explanation, double tol = 1e-9) {
    const std::string where = k.name + " " + e.metric + ": ";
    if (e.raw) {
        if (unknown) return where + "expected " + std::to_string(*e.raw) + ", got unknown (" + explanation + ")";
        if (!(std::fabs(value - *e.raw) <= tol)) {
            char buf[160];
            std::snprintf(buf, sizeof buf, "expected %.12f, got %.12f", *e.raw, value);
            return where + buf;
        }
        if (!e.explanation.empty() && explanation.find(e.explanation) == std::string::npos)
            return where + "explanation '" + explanation + "' lacks '" + e.explanation + "'";
        return {};
    }
    if (!unknown) return where + "expected unknown (" + e.unknownReason + "), got " + std::to_string(value);
    if (explanation.find(e.unknownReason) == std::string::npos) return where + "unknown reason '" + explanation + "' lacks '" + e.unknownReason + "'";
    return {};
}

}  // namespace mg::r6ka
