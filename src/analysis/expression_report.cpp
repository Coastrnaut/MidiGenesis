// MG-1393 expression counts and MPE zones.
#include "midigenesis/analysis/expression_report.h"

#include <algorithm>

namespace mg::analysis {
namespace {

constexpr int kTimbreController = 74;

// The number of voices the channel (0..15) last announced with registered parameter 6: controllers 101 = 0, 100 = 6,
// then 6 = voices. 0: no zone.
int announcedVoices(const Composition& c, int channel) {
    std::vector<ControlEvent> events;
    for (const Track& t : c.tracks)
        if (t.channel == channel) events.insert(events.end(), t.controls.begin(), t.controls.end());
    std::stable_sort(events.begin(), events.end(), [](const ControlEvent& a, const ControlEvent& b) { return a.tick < b.tick; });
    int high = -1, low = -1, voices = 0;
    for (const ControlEvent& e : events) {
        if (e.type != ControlType::ControlChange) continue;
        if (e.a == 101) high = e.b;
        else if (e.a == 100) low = e.b;
        else if (e.a == 6 && high == 0 && low == 6) voices = std::clamp(e.b, 0, 15);
    }
    return voices;
}

MpeZone zoneOf(const Composition& c, int zoneChannel, int voices) {
    MpeZone zone;
    zone.channel = zoneChannel + 1;
    zone.voices = voices;
    for (const Track& t : c.tracks) {
        const int distance = zoneChannel == 0 ? t.channel : zoneChannel - t.channel;
        if (distance < 1 || distance > voices) continue;
        zone.notes += static_cast<int>(t.notes.size());
        for (const ControlEvent& e : t.controls) {
            if (e.type == ControlType::PitchBend) ++zone.bends;
            if (e.type == ControlType::ControlChange && e.a == kTimbreController) ++zone.timbre;
            if (e.type == ControlType::ChannelPressure) ++zone.pressure;
        }
    }
    return zone;
}

}  // namespace

ExpressionReport expressionReport(const Composition& c) {
    ExpressionReport r;
    for (const Track& t : c.tracks)
        for (const ControlEvent& e : t.controls) {
            if (e.type == ControlType::ChannelPressure) ++r.channelPressure;
            if (e.type == ControlType::PolyPressure) ++r.polyPressure;
        }
    for (int channel : {0, 15})
        if (const int voices = announcedVoices(c, channel)) r.zones.push_back(zoneOf(c, channel, voices));
    return r;
}

Json expressionReportToJson(const ExpressionReport& r) {
    Json zones = Json::array();
    for (const MpeZone& z : r.zones)
        zones.push(Json(JsonObject{{"channel", Json(z.channel)}, {"voices", Json(z.voices)}, {"notes", Json(z.notes)},
                                   {"bends", Json(z.bends)}, {"timbre", Json(z.timbre)}, {"pressure", Json(z.pressure)}}));
    return Json(JsonObject{{"channelPressure", Json(r.channelPressure)}, {"polyPressure", Json(r.polyPressure)}, {"mpeZones", zones}});
}

}  // namespace mg::analysis
