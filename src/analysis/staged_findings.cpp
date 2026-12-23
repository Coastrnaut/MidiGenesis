// MG-3316: parse-stage and realisation-stage findings for key, tempo and metre (see the header).
#include "midigenesis/analysis/staged_findings.h"

#include <cmath>
#include <cstdio>
#include <optional>

namespace mg::analysis {
namespace {

std::string tempoText(double bpm) {
    char b[32];
    const double r = std::round(bpm * 1000.0) / 1000.0;
    if (r == std::floor(r)) std::snprintf(b, sizeof b, "%.0f BPM", r);
    else std::snprintf(b, sizeof b, "%g BPM", r);
    return b;
}
std::string metreText(const std::pair<int, int>& m) { return std::to_string(m.first) + "/" + std::to_string(m.second); }

struct Values {
    std::optional<std::string> asked, planned;
    bool agree = true;  // brief and plan agree (when both are stated)
};

Values valuesFor(const std::string& property, const FindingRequest& b, const FindingRequest& p) {
    Values v;
    if (property == "key") {
        if (b.key) v.asked = adherenceKeyText(*b.key);
        if (p.key) v.planned = adherenceKeyText(*p.key);
        if (b.key && p.key) v.agree = b.key->tonic % 12 == p.key->tonic % 12 && b.key->scale == p.key->scale;
    } else if (property == "tempo") {
        if (b.tempo) v.asked = tempoText(*b.tempo);
        if (p.tempo) v.planned = tempoText(*p.tempo);
        if (b.tempo && p.tempo) v.agree = std::fabs(*b.tempo - *p.tempo) <= 0.5;  // MG-1054's tempo rule
    } else {
        if (b.metre) v.asked = metreText(*b.metre);
        if (p.metre) v.planned = metreText(*p.metre);
        if (b.metre && p.metre) v.agree = *b.metre == *p.metre;
    }
    return v;
}

FindingRequest onlyProperty(const std::string& property, const FindingRequest& p) {
    FindingRequest q;
    if (property == "key") q.key = p.key;
    else if (property == "tempo") q.tempo = p.tempo;
    else q.metre = p.metre;
    return q;
}

}  // namespace

std::string PropertyVerdict::text() const {
    std::string out = property + ": " + label;
    if (label == "mismatched") {
        for (const auto& f : findings)
            out += std::string("; ") + (f.stage == FindingStage::Parse ? "parse: asked " : "realisation: planned ") + f.expected +
                   (f.stage == FindingStage::Parse ? ", planned " : ", realised ") + f.actual + " (" + f.location +
                   (f.stage == FindingStage::Parse ? "" : ", " + f.evidence) + ")";
        if (asked.empty()) out += "; unknown from the brief";
    } else if (label == "coincidental default") {
        out += " (unknown from the brief; planned " + planned + ", realised " + realised + ")";
    } else if (label == "honoured") {
        out += " (asked " + asked + ", planned " + planned + ", realised " + realised + ")";
    } else if (label == "not estimable") {
        out += " (realised " + property + " not estimable)";
    } else {
        out += " (no planned " + property + ")";
    }
    return out;
}

std::vector<PropertyVerdict> stagedFindings(const FindingRequest& brief, const FindingRequest& planHeader, const Composition& c) {
    std::vector<PropertyVerdict> out;
    for (const std::string property : {"key", "tempo", "metre"}) {
        PropertyVerdict v;
        v.property = property;
        const Values vals = valuesFor(property, brief, planHeader);
        v.asked = vals.asked.value_or("");
        v.planned = vals.planned.value_or("");
        // Parse stage: the brief against the plan header.
        if (vals.asked && vals.planned && !vals.agree)
            v.findings.push_back({property, FindingStage::Parse, *vals.asked, *vals.planned, "plan header", "brief"});
        // Realisation stage: MG-1054's checks with the plan header as the request.
        bool estimable = true;
        if (vals.planned) {
            const std::string code = property + ".mismatch";
            for (const auto& f : actualEventFindings(onlyProperty(property, planHeader), c)) {
                if (f.code != code) continue;
                if (f.status == FindingStatus::Violated)
                    v.findings.push_back({property, FindingStage::Realisation, *vals.planned, f.actual, locationText(f.location), f.evidence});
                else if (f.status == FindingStatus::Met)
                    v.realised = property == "tempo" ? tempoText(*planHeader.tempo) : f.actual;
                else
                    estimable = false;  // ambiguous or not estimable
            }
        }
        if (!v.findings.empty()) v.label = "mismatched";
        else if (!vals.planned) v.label = "unknown";
        else if (!estimable) v.label = "not estimable";
        else if (vals.asked) v.label = "honoured";
        else v.label = "coincidental default";
        out.push_back(std::move(v));
    }
    return out;
}

}  // namespace mg::analysis
