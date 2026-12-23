// MG-2710: the two-mode cadence audition (header cadence_audition.h).
#include "midigenesis/theory/cadence_audition.h"

#include <cmath>
#include <map>
#include <set>

namespace mg::theory {
namespace {

const CadenceFinding* findingAt(const CadenceModeReport& r, Tick t) {
    for (const auto& f : r.findings)
        if (f.tick == t) return &f;
    return nullptr;
}

const CadenceNotApplicable* naAt(const CadenceModeReport& r, Tick t) {
    for (const auto& n : r.notApplicable)
        if (n.tick && *n.tick == t) return &n;
    return nullptr;
}

bool ruleLevel(const CadenceModeReport& r, const char* reason) {
    for (const auto& n : r.notApplicable)
        if (!n.tick && n.reason == reason) return true;
    return false;
}

// The labeller's verdict on one realised span (evidence.labels.<span>): Unknown, Unlabelled low_coverage, other Unlabelled.
std::string spanSource(const Json& label) {
    const std::string status = label["status"].asString();
    if (status == "unknown") return "realised_unknown";
    if (status == "unlabelled") return label["reason"].asString() == "low_coverage" ? "realised_low_coverage" : "realised_unlabelled";
    return {};
}

std::string realisedSource(const CadenceFinding* f, const CadenceNotApplicable* na) {
    if (f) {
        for (const char* span : {"penultimate", "final"})
            if (auto s = spanSource(f->evidence["labels"][span]); !s.empty()) return s;
        return {};
    }
    if (na && na->reason == "unlabelled_span") return na->detail == "low_coverage" ? "realised_low_coverage" : "realised_unlabelled";
    if (na && na->reason == "unknown_chord") return "realised_unknown";
    return {};
}

std::optional<double> coverageOf(const CadenceFinding* f, const char* span) {
    if (!f) return std::nullopt;
    const Json& v = f->evidence["labels"][span]["coverage"];
    if (!v.isNumber()) return std::nullopt;
    return v.asDouble();
}

Json opt(const std::optional<std::string>& s) { return s ? Json(*s) : Json(); }
Json round6(const std::optional<double>& v) { return v ? Json(std::round(*v * 1e6) / 1e6) : Json(); }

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
    for (const auto* m : {&r.realised, &r.chordMap}) {
        for (const auto& f : m->findings) ticks.insert(f.tick);
        for (const auto& n : m->notApplicable)
            if (n.tick) ticks.insert(*n.tick);
    }
    const bool noChordMap = ruleLevel(r.chordMap, "no_chord_map");
    for (Tick t : ticks) {
        CadenceAuditionRow row;
        row.tick = t;
        const CadenceFinding* fr = findingAt(r.realised, t);
        const CadenceFinding* fc = findingAt(r.chordMap, t);
        const CadenceNotApplicable* nr = naAt(r.realised, t);
        const CadenceNotApplicable* nc = naAt(r.chordMap, t);
        if (const CadenceFinding* f = fr ? fr : fc) {
            row.bar = f->bar;
            row.beat = f->beat;
        } else {
            const auto bp = c.timeMap.tickToBar(t);
            const Tick perBeat = c.timeMap.ticksPerBeat(bp.bar);
            row.bar = bp.bar + 1;
            row.beat = 1.0 + double(bp.tickInBar) / double(perBeat > 0 ? perBeat : 480);
        }
        if (fr) row.realised = fr->subtype;
        if (fc) row.chordMap = fc->subtype;
        row.agree = fr && fc && fr->subtype == fc->subtype;
        if (!row.agree) {
            if (auto s = realisedSource(fr, nr); !s.empty()) row.ambiguitySource = s;
            else if (fr && fc && fr->evidence["key"].dump() != fc->evidence["key"].dump()) row.ambiguitySource = "key_differs";
            else if (noChordMap) row.ambiguitySource = "no_chord_map";
            else if (!fr || !fc) row.ambiguitySource = "not_applicable";
            else row.ambiguitySource = "classification";
        }
        if (!fr && nr) row.notApplicableReason = nr->reason;
        else if (!fc && nc) row.notApplicableReason = nc->reason;
        row.coveragePenultimate = coverageOf(fr, "penultimate");
        row.coverageFinal = coverageOf(fr, "final");
        if (fr) row.closureRealised = cadenceClosure(fr->subtype);
        if (fc) row.closureChordMap = cadenceClosure(fc->subtype);
        a.rows.push_back(std::move(row));
    }
    return a;
}

Json toJson(const CadenceAudition& a) {
    Json out = Json::object();
    out["schema"] = kCadenceAuditionSchema;
    out["coverage_floor"] = a.coverageFloor;
    Json rows = Json::array();
    for (const auto& r : a.rows) {
        Json e = Json::object();
        e["tick"] = Json(static_cast<std::int64_t>(r.tick));
        e["bar"] = Json(static_cast<std::int64_t>(r.bar));
        e["beat"] = r.beat;
        e["realised"] = opt(r.realised);
        e["chord_map"] = opt(r.chordMap);
        e["agree"] = r.agree;
        e["ambiguity_source"] = r.ambiguitySource;
        Json cov = Json::object();
        cov["penultimate"] = round6(r.coveragePenultimate);
        cov["final"] = round6(r.coverageFinal);
        e["coverage"] = std::move(cov);
        Json closure = Json::object();
        closure["realised"] = opt(r.closureRealised);
        closure["chord_map"] = opt(r.closureChordMap);
        e["closure"] = std::move(closure);
        e["not_applicable_reason"] = opt(r.notApplicableReason);
        rows.push(std::move(e));
    }
    out["rows"] = std::move(rows);
    return out;
}

}  // namespace mg::theory
