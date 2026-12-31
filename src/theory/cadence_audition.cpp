// MG-2710: the two cadence readings of a song lined up (header cadence_audition.h).
#include "midigenesis/theory/cadence_audition.h"

#include <cmath>
#include <set>

namespace mg::theory {
namespace {

const CadenceFinding* findingAt(const CadenceModeReport& r, Tick t) {
    for (const auto& f : r.findings)
        if (f.tick == t) return &f;
    return nullptr;
}

// The entry of this phrase end, else the entry that holds for the whole mode (no key, no chord map, no phrase end).
const CadenceNotApplicable* reasonAt(const CadenceModeReport& r, Tick t) {
    const CadenceNotApplicable* whole = nullptr;
    for (const auto& n : r.notApplicable) {
        if (n.tick && *n.tick == t) return &n;
        if (!n.tick && !whole) whole = &n;
    }
    return whole;
}

// The key as the reports write it: tonic and major or minor.
Json keyOf(const KeySignature& k) {
    CadenceModeReport r;
    r.key = k;
    return toJson(r)["key"];
}

KeySignature declaredKeyAt(const Composition& c, Tick t) {
    KeySignature key = c.key;
    Tick best = -1;
    for (const auto& change : c.keyChanges)
        if (const Tick at = c.timeMap.barToTick(change.bar); at <= t && at >= best) {
            best = at;
            key = change.key;
        }
    return key;
}

std::string whyNot(const CadenceResult& r, const Composition& c, Tick t, const CadenceFinding* realised, const CadenceFinding* chordMap) {
    const CadenceNotApplicable* no = realised ? nullptr : reasonAt(r.realised, t);
    const bool unlabelled = no && no->reason == "unlabelled_span";
    if (unlabelled && no->detail != "low_coverage") return "realised_unlabelled";
    if (unlabelled) return "realised_low_coverage";
    if (no && no->reason == "unknown_chord") return "realised_unknown";
    if (!c.chords.empty() && c.keyDeclared && r.realised.key && !(keyOf(*r.realised.key) == keyOf(declaredKeyAt(c, t)))) return "key_differs";
    if (c.chords.empty()) return "no_chord_map";
    return realised && chordMap ? "classification" : "not_applicable";
}

std::optional<double> coverageOf(const CadenceFinding& f, const char* span) {
    const Json& v = f.evidence["labels"][span]["coverage"];
    return v.isNumber() ? std::optional<double>(v.asDouble()) : std::nullopt;
}

Json orNull(const std::optional<std::string>& s) { return s ? Json(*s) : Json(); }
Json orNull(const std::optional<double>& v) { return v ? Json(std::round(*v * 1e6) / 1e6) : Json(); }

}  // namespace

std::string cadenceClosure(const std::string& subtype) {
    if (subtype == "PAC" || subtype == "IAC" || subtype == "PC") return "closed";
    if (subtype == "HC" || subtype == "DC") return "open";
    return "none";
}

CadenceAudition auditionCadences(const CadenceResult& r, const Composition& c) {
    CadenceAudition a;
    a.coverageFloor = r.realised.coverageFloor;
    std::set<Tick> ticks;
    for (const auto* mode : {&r.realised, &r.chordMap}) {
        for (const auto& f : mode->findings) ticks.insert(f.tick);
        for (const auto& n : mode->notApplicable)
            if (n.tick) ticks.insert(*n.tick);
    }
    for (const Tick t : ticks) {
        CadenceAuditionRow row;
        row.tick = t;
        const auto place = c.timeMap.tickToBar(t);
        const Tick beat = c.timeMap.ticksPerBeat(place.bar);
        row.bar = place.bar + 1;
        if (beat > 0) row.beat = 1.0 + static_cast<double>(place.tickInBar) / static_cast<double>(beat);
        const CadenceFinding* realised = findingAt(r.realised, t);
        const CadenceFinding* chordMap = findingAt(r.chordMap, t);
        if (realised) {
            row.realised = realised->subtype;
            row.closureRealised = cadenceClosure(realised->subtype);
            row.coveragePenultimate = coverageOf(*realised, "penultimate");
            row.coverageFinal = coverageOf(*realised, "final");
        }
        if (chordMap) {
            row.chordMap = chordMap->subtype;
            row.closureChordMap = cadenceClosure(chordMap->subtype);
        }
        if (realised && chordMap) row.agree = realised->subtype == chordMap->subtype;
        if (row.agree != true) row.ambiguitySource = whyNot(r, c, t, realised, chordMap);
        const CadenceNotApplicable* no = !realised ? reasonAt(r.realised, t) : nullptr;
        if (!no && !chordMap) no = reasonAt(r.chordMap, t);
        if (no) row.notApplicableReason = no->reason;
        a.rows.push_back(std::move(row));
    }
    return a;
}

Json toJson(const CadenceAudition& a) {
    Json rows = Json::array();
    for (const auto& r : a.rows) {
        Json row = Json::object(), coverage = Json::object(), closure = Json::object();
        coverage["penultimate"] = orNull(r.coveragePenultimate);
        coverage["final"] = orNull(r.coverageFinal);
        closure["realised"] = orNull(r.closureRealised);
        closure["chord_map"] = orNull(r.closureChordMap);
        row["tick"] = Json(static_cast<std::int64_t>(r.tick));
        row["bar"] = r.bar;
        row["beat"] = r.beat;
        row["realised"] = orNull(r.realised);
        row["chord_map"] = orNull(r.chordMap);
        row["agree"] = r.agree ? Json(*r.agree) : Json();
        row["ambiguity_source"] = r.ambiguitySource;
        row["coverage"] = std::move(coverage);
        row["closure"] = std::move(closure);
        row["closure_rule"] = kCadenceClosureRule;
        row["not_applicable_reason"] = orNull(r.notApplicableReason);
        rows.push(std::move(row));
    }
    Json out = Json::object();
    out["schema"] = kCadenceAuditionSchema;
    out["coverage_floor"] = a.coverageFloor;
    out["rows"] = std::move(rows);
    return out;
}

}  // namespace mg::theory
