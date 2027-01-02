// MG-2634 (AC-1): the detector comparison of the screen; see the header for the subsystems and their rules.
#include "midigenesis/analysis/detector_comparison.h"

#include "midigenesis/analysis/diversity.h"
#include "midigenesis/analysis/reference_guard.h"

namespace mg::analysis {
namespace {

DetectorVerdict screenVerdict(const Json& report, const char* mode) {
    DetectorVerdict v;
    v.subsystem = std::string("near_literal_screen.") + mode;
    v.detector = report["detector"]["name"].isString() ? report["detector"]["name"].asString() : kScreenDetectorName;
    v.version = report["detector"]["version"].isString() ? report["detector"]["version"].asString() : kScreenDetectorVersion;
    v.rule = std::string("the ") + mode + " screen's own outcome rule: match when its outcome is hit";
    const std::string outcome = report["outcome"].asString();
    if ((outcome == "hit" || outcome == "clear") && report["max_overlap"].isNumber()) v.score = report["max_overlap"].asDouble();  // MG-5009
    if (outcome == "hit") v.verdict = "match";
    else if (outcome == "clear") v.verdict = "no_match";
    else {
        v.verdict = "unknown";
        v.reason = "the screen gave outcome " + outcome;
    }
    return v;
}

// The reference as a song: its whole score when known, else one track per screened line.
Composition referenceSong(const ScreenSource& s) {
    if (s.score) return *s.score;
    Composition c;
    c.timeMap = TimeMap(screenReferencePpq(s));
    StableId id = 1;
    for (const auto& line : s.lines) {
        Track t;
        t.id = id++;
        t.name = line.track;
        t.notes = line.melody;
        for (auto& n : t.notes) n.id = id++;
        c.tracks.push_back(std::move(t));
    }
    return c;
}

}  // namespace

DetectorConflict detectorConflict(const std::vector<DetectorVerdict>& verdicts) {
    DetectorConflict c;
    for (const auto& v : verdicts) {
        if (v.verdict == "match") c.matchSide.push_back(v.subsystem);
        else if (v.verdict == "no_match") c.noMatchSide.push_back(v.subsystem);
    }
    c.conflict = !c.matchSide.empty() && !c.noMatchSide.empty();
    return c;
}

Result<std::vector<DetectorVerdict>> detectorVerdicts(const Composition& candidate, const ScreenSource& source, double threshold) {
    using R = Result<std::vector<DetectorVerdict>>;
    std::vector<DetectorVerdict> out;
    const std::vector<ScreenSource> one{source};
    Json allVoice;
    for (ScreenMode m : {ScreenMode::Top, ScreenMode::AllVoice, ScreenMode::Combined}) {
        ScreenOptions o;
        o.mode = m;
        auto r = originalityScreenJson(candidate, one, threshold, threshold != kScreenDefaultThreshold, o);
        if (!r.ok()) return R::fail(r.error().code, r.error().message);
        out.push_back(screenVerdict(r.value(), screenModeName(m)));
        if (m == ScreenMode::AllVoice) allVoice = r.value();
    }
    // The representations of the all_voice mode, each by its containment rule.
    for (const auto& e : allVoice["representations"].isArray() ? allVoice["representations"].asArray() : JsonArray{}) {
        DetectorVerdict v;
        v.subsystem = "representation." + e["representation"].asString();
        v.detector = "similarity_representation";
        v.version = e["version"].isString() ? e["version"].asString() : "";
        v.rule = "match when the reference's set is known and its containment is at or above the screen threshold";
        if (!e["known"].asBool()) {
            v.verdict = "unknown";
            v.reason = "the representation is unknown for this song or reference";
        } else {
            v.score = e["containment"].asDouble();
            v.verdict = *v.score >= threshold ? "match" : "no_match";
        }
        out.push_back(std::move(v));
    }
    const Composition ref = referenceSong(source);
    {
        DetectorVerdict v;
        v.subsystem = "invariant_fingerprint";
        v.detector = "invariant_fingerprint";
        v.version = "mg-270/1";
        v.rule = "match when the Jaccard similarity of the two fingerprints is at or above 0.8";
        const auto cmp = compareFingerprints(invariantFingerprint(candidate), invariantFingerprint(ref));
        if (!cmp.known) {
            v.verdict = "unknown";
            v.reason = "the song or the reference has no fingerprint";
        } else {
            v.score = cmp.similarity;
            v.verdict = cmp.similarity >= kComparisonFingerprintMatch ? "match" : "no_match";
        }
        out.push_back(std::move(v));
    }
    {
        DetectorVerdict v;
        v.subsystem = "reference_guard.note_run";
        v.detector = "reference_guard";
        v.version = kReferenceGuardSchema;
        v.rule = "match when the song shares " + std::to_string(kGuardRunNotes) + " consecutive notes with the reference";
        bool longEnough = false;
        for (const auto& t : ref.tracks)
            if (t.notes.size() >= static_cast<std::size_t>(kGuardRunNotes)) longEnough = true;
        if (!longEnough) {
            v.verdict = "unknown";
            v.reason = "no reference track has " + std::to_string(kGuardRunNotes) + " notes";
        } else {
            GuardContent snapshot;
            snapshot.kind = "snapshot";
            snapshot.place = "song";
            snapshot.snapshot = candidate;
            GuardReference g;
            g.label = source.label;
            g.score = ref;
            auto scan = injectionScan({snapshot}, {g});
            if (!scan.ok()) return R::fail(scan.error().code, scan.error().message);
            bool ran = false;
            for (const auto& f : scan.value()["findings"].asArray())
                if (f["reason"].asString() == "reference_run") ran = true;
            v.verdict = ran ? "match" : "no_match";
        }
        out.push_back(std::move(v));
    }
    DetectorVerdict factory;
    factory.subsystem = "factory_likeness";
    factory.detector = "factory_catalogue_likeness";
    factory.verdict = "not_applicable";
    factory.rule = "not run";
    factory.reason = "it compares songs with the factory's own catalogue through a judge profile, not with a given reference";
    out.push_back(std::move(factory));
    return out;
}

Result<Json> detectorComparisonJson(const Composition& candidate, const std::vector<ScreenSource>& sources, double threshold) {
    Json block = Json::object();
    block["statement"] = "Each subsystem gives its own verdict by its own rule; a conflict means at least one says match and "
                         "at least one says no match. None of them is a judgement of overlap risk or merit.";
    Json entries = Json::array();
    for (const auto& s : sources) {
        auto vs = detectorVerdicts(candidate, s, threshold);
        if (!vs.ok()) return Result<Json>::fail(vs.error().code, vs.error().message);
        Json e = Json::object();
        e["source"] = s.label;
        Json verdicts = Json::array();
        for (const auto& v : vs.value()) {
            Json j = Json::object();
            j["subsystem"] = v.subsystem;
            j["detector"] = v.detector;
            j["version"] = v.version;
            j["score"] = v.score ? Json(*v.score) : Json();
            j["verdict"] = v.verdict;
            j["rule"] = v.rule;
            if (!v.reason.empty()) j["reason"] = v.reason;
            verdicts.push(std::move(j));
        }
        const DetectorConflict c = detectorConflict(vs.value());
        Json ms = Json::array(), ns = Json::array();
        for (const auto& x : c.matchSide) ms.push(x);
        for (const auto& x : c.noMatchSide) ns.push(x);
        e["verdicts"] = std::move(verdicts);
        e["conflict"] = c.conflict;
        e["match_side"] = std::move(ms);
        e["no_match_side"] = std::move(ns);
        entries.push(std::move(e));
    }
    block["entries"] = std::move(entries);
    return block;
}

}  // namespace mg::analysis
