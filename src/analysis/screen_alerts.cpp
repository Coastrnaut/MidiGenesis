// MG-3348: originality alerts from a near-literal screen report (see screen_alerts.h). Qt-free.
#include "midigenesis/analysis/screen_alerts.h"

#include <cstdio>
#include <string>

#include "midigenesis/analysis/originality_screen.h"

namespace mg::analysis {

namespace {

std::string num(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.3g", v);
    return b;
}

std::string barsText(const Json& bars) {
    if (!bars.isArray() || bars.size() != 2) return "bars ?";
    const auto a = bars.asArray()[0].asInt(), b = bars.asArray()[1].asInt();
    return a == b ? "bar " + std::to_string(a) : "bars " + std::to_string(a) + "-" + std::to_string(b);
}

std::string passageText(const Json& p, const std::string& reason) {
    std::string s = p["track"].asString();
    if (!p["located"].isNull() && !p["located"].asBool(true)) return s + ", passage not located (" + reason + ")";
    return s + " " + barsText(p["bars"]) + " (ticks " + std::to_string(p["start_tick"].asInt()) + "-" + std::to_string(p["end_tick"].asInt()) + ")";
}

Json span(const Json& from, const std::string& track, bool located) {
    Json p = Json::object();
    p["track"] = track;
    if (located) {
        p["bars"] = from["bars"];
        p["start_tick"] = from["start_tick"];
        p["end_tick"] = from["end_tick"];
    } else {
        p["located"] = false;
    }
    return p;
}

}  // namespace

Status checkScreenAlert(const Json& a) {
    for (const char* side : {"song_passage", "reference_passage"}) {
        const Json& p = a[side];
        if (!p.isObject() || p["track"].asString().empty()) return Status::fail("screen.alert.passage", std::string("the alert has no ") + side + " track");
        const bool located = p["located"].isNull() || p["located"].asBool(true);
        if (located && (!p["bars"].isArray() || p["bars"].size() != 2 || !p["start_tick"].isNumber() || !p["end_tick"].isNumber()))
            return Status::fail("screen.alert.passage", std::string("the ") + side + " has no bars and ticks");
        if (!located && a["passage_reason"].asString().empty()) return Status::fail("screen.alert.passage", "an unlocated passage needs its reason");
    }
    if (!a["features"].isArray() || a["features"].size() == 0) return Status::fail("screen.alert.feature", "the alert names no feature");
    for (const auto& f : a["features"].asArray())
        if (f["name"].asString().empty()) return Status::fail("screen.alert.feature", "a feature has no name");
    if (!a["reference_set"].isArray() || a["reference_set"].size() == 0) return Status::fail("screen.alert.reference_set", "the alert names no reference set");
    if (!a["threshold"]["value"].isNumber() || a["threshold"]["status"].asString().empty())
        return Status::fail("screen.alert.threshold", "the alert needs the threshold value and status");
    if (a["stage"].asString().empty()) return Status::fail("screen.alert.stage", "the alert names no stage");
    return okStatus();
}

Result<Json> screenAlertsJson(const Json& report, std::string_view stage) {
    if (!report.isObject() || report["schema"].asString() != kScreenSchema || !report["matches"].isArray() || !report["sources"].isArray())
        return Result<Json>::fail("screen.alert.report", std::string("the input is not a ") + kScreenSchema + " report");
    if (stage.empty() || stage.size() > kMaxScreenStageBytes)
        return Result<Json>::fail("screen.alert.stage", "the stage must be 1 to " + std::to_string(kMaxScreenStageBytes) + " bytes");
    for (unsigned char ch : stage)
        if (ch < 0x20 || ch == 0x7f) return Result<Json>::fail("screen.alert.stage", "the stage may not hold control characters");

    Json refSet = Json::object();
    Json refSources = Json::array();
    Json labels = Json::array();
    std::string refText;
    for (const auto& s : report["sources"].asArray()) {
        Json e = Json::object();
        e["label"] = s["label"];
        e["provenance"] = s["provenance"];
        refSources.push(e);
        labels.push(s["label"]);
        refText += (refText.empty() ? "" : ", ") + s["label"].asString() + " (" + s["provenance"].asString() + ")";
    }
    refSet["count"] = static_cast<std::int64_t>(refSources.size());
    refSet["sources"] = refSources;
    Json threshold = Json::object();
    threshold["value"] = report["threshold"]["value"];
    threshold["status"] = report["threshold"]["status"];
    const Json& runRule = report["run_rule"];

    Json alerts = Json::array();
    for (const auto& m : report["matches"].asArray()) {
        const bool overlapHit = m["hit"].asBool(), runHit = m["run_hit"].asBool();
        if (!overlapHit && !runHit) continue;
        Json a = Json::object();
        a["source"] = m["source"];
        const Json& passage = m["passage"];
        const bool located = passage["located"].asBool();
        const std::string reason = located ? std::string() : (passage["reason"].asString().empty() ? "the report gave no passage" : passage["reason"].asString());
        a["song_passage"] = span(passage["song"], m["track"].asString(), located);
        Json ref = span(passage["reference"], m["reference_track"].asString(), located);
        ref["source"] = m["source"];
        a["reference_passage"] = ref;
        if (!located) a["passage_reason"] = reason;
        Json features = Json::array();
        std::string featureText;
        if (overlapHit) {
            Json f = Json::object();
            f["name"] = kScreenAlertOverlapFeature;
            f["value"] = m["overlap"];
            features.push(f);
            featureText = std::string(kScreenAlertOverlapFeature) + " " + num(m["overlap"].asDouble()) + " (at least " + num(threshold["value"].asDouble()) + ")";
        }
        if (runHit) {
            Json f = Json::object();
            f["name"] = kScreenAlertRunFeature;
            f["notes"] = m["shared_run"]["notes"];
            f["beats"] = m["shared_run"]["beats"];
            f["min_notes"] = runRule["min_notes"];
            f["min_beats"] = runRule["min_beats"];
            features.push(f);
            featureText += (featureText.empty() ? "" : " and ") + std::string(kScreenAlertRunFeature) + " of " + std::to_string(m["shared_run"]["notes"].asInt()) +
                           " notes over " + num(m["shared_run"]["beats"].asDouble()) + " beats (at least " + std::to_string(runRule["min_notes"].asInt()) +
                           " notes and " + std::to_string(runRule["min_beats"].asInt()) + " beats)";
        }
        a["features"] = features;
        a["reference_set"] = labels;
        a["threshold"] = threshold;
        a["stage"] = std::string(stage);
        a["text"] = m["source"].asString() + ": song " + passageText(a["song_passage"], reason) + " matches reference " + m["source"].asString() + " " +
                    passageText(ref, reason) + "; feature: " + featureText + "; reference set: " + std::to_string(refSources.size()) + " source(s) (" +
                    refText + "); threshold " + num(threshold["value"].asDouble()) + " (" + threshold["status"].asString() + "); stage " + std::string(stage);
        alerts.push(a);
    }

    Json out = Json::object();
    out["schema"] = kScreenAlertsSchema;
    out["stage"] = std::string(stage);
    out["reference_set"] = refSet;
    out["threshold"] = threshold;
    out["statement"] = report["statement"];
    out["count"] = static_cast<std::int64_t>(alerts.size());
    out["alerts"] = alerts;
    return out;
}

}  // namespace mg::analysis
