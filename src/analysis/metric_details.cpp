// MG-2997: metric details (include/midigenesis/analysis/metric_details.h): dispatch to the detail function beside each
// metric, the common fields and the parity guard against the registry's value. Qt-free, no I/O.
#include "midigenesis/analysis/metric_details.h"

#include <algorithm>

#include "metric_families.h"
#include "metric_details_parts.h"

namespace mg::analysis {

namespace {

constexpr const char* kHarmony = "harmony.chord_tone_duration";
constexpr const char* kForm = "form.repeated_block_coverage";
constexpr const char* kAlignment = "texture.onset_alignment_excess";
constexpr const char* kGrid = "groove.complementary_coverage";

std::string joined(const std::vector<std::string>& items) {
    std::string s;
    for (const auto& x : items) s += (s.empty() ? "" : ", ") + x;
    return s;
}

std::string unknownReason(const MetricValue& v) {
    const std::string prefix = "unknown: ";
    return v.explanation.rfind(prefix, 0) == 0 ? v.explanation.substr(prefix.size()) : v.explanation;
}

// The registry family whose computation holds the id.
const char* familyOf(std::string_view id) {
    if (id == kHarmony) return "harmony.ext";
    if (id == kForm) return "form";
    if (id == kAlignment) return "coordination";
    return "groove";
}

}  // namespace

const std::vector<std::string>& detailedMetricIds() {
    static const std::vector<std::string> ids = {kHarmony, kForm, kAlignment, kGrid};
    return ids;
}

std::string detailsTrackName(const Composition& c, std::size_t index) {
    if (index < c.tracks.size() && !c.tracks[index].name.empty()) return c.tracks[index].name;
    return "Track " + std::to_string(index + 1);
}

Status checkMetricDetailsParity(const Json& details, const MetricValue& registry) {
    auto refuse = [&](const std::string& field) {
        return Status::fail("analysis.details.parity", "the details' " + field + " of " + registry.id + " differ from the metric's value (" +
                                                           (registry.unknown ? "unknown: " + unknownReason(registry) : "raw " + Json(registry.raw).dump()) +
                                                           "); nothing is shown");
    };
    if (details["metric"].asString() != registry.id) return refuse("metric id");
    const Json& raw = details["raw"];
    const Json& value = details["value"];
    const Json& reason = details["unknown_reason"];
    if (registry.unknown) {
        if (!raw.isNull()) return refuse("raw");
        if (!value.isNull()) return refuse("value");
        if (!reason.isString() || reason.asString() != unknownReason(registry)) return refuse("unknown reason");
        return okStatus();
    }
    if (!raw.isNumber() || raw.asDouble() != registry.raw) return refuse("raw");
    if (!value.isNumber() || value.asDouble() != registry.value) return refuse("value");
    if (!reason.isNull()) return refuse("unknown reason");
    return okStatus();
}

Result<Json> metricDetails(const Composition& c, std::string_view id, const std::optional<std::string>& track) {
    const auto& ids = detailedMetricIds();
    if (std::find(ids.begin(), ids.end(), id) == ids.end())
        return Result<Json>::fail("analysis.details.unknown_metric",
                                  "no details for the metric '" + std::string(id) + "'; details exist for " + joined(ids));
    std::optional<std::size_t> trackIndex;
    if (track) {
        if (id != kAlignment)
            return Result<Json>::fail("analysis.details.track",
                                      std::string("a track can be chosen only for ") + kAlignment + ", not for " + std::string(id));
        std::vector<std::string> names;
        for (std::size_t i = 0; i < c.tracks.size(); ++i) {
            names.push_back(detailsTrackName(c, i));
            if (!trackIndex && names.back() == *track) trackIndex = i;
        }
        if (!trackIndex)
            return Result<Json>::fail("analysis.details.track", "the song has no track named '" + *track + "'; its tracks are " +
                                                                    (names.empty() ? std::string("none") : joined(names)));
    }

    detail::MetricDetailsPart part;
    if (id == kHarmony) part = detail::harmonicDetails(c, harmonicSettingsFrom(c));
    else if (id == kForm) part = detail::formDetails(c);
    else if (id == kAlignment) part = detail::alignmentDetails(c, trackIndex);
    else part = detail::gridDetails(c, rhythmSettingsFrom(c));

    Json j = Json::object();
    for (const auto& [k, v] : part.section.asObject()) j[k] = v;
    j["schema"] = kMetricDetailsSchema;
    j["metric"] = std::string(id);
    j["raw"] = part.value.unknown ? Json() : Json(part.value.raw);
    j["value"] = part.value.unknown ? Json() : Json(part.value.value);
    j["unknown_reason"] = part.value.unknown ? Json(unknownReason(part.value)) : Json();

    // Parity guard: the details show the registry's own value for this song, or nothing.
    const auto family = detail::computeFamilyMetrics(c, familyOf(id));
    const auto it = std::find_if(family.begin(), family.end(), [&](const MetricValue& v) { return v.id == id; });
    if (it == family.end())
        return Result<Json>::fail("analysis.details.parity", "the metric " + std::string(id) + " was not computed for this song; nothing is shown");
    if (auto ok = checkMetricDetailsParity(j, *it); !ok.ok()) return Result<Json>(ok.error());
    return j;
}

}  // namespace mg::analysis
