// MG-2232: see include/midigenesis/mgl/engine_coverage.h.
#include "midigenesis/mgl/engine_coverage.h"

#include <algorithm>

#include "midigenesis/core/engine_record.h"

namespace mg::mgl {

namespace {

// The engine of the track in a section; empty when a theme, an anchored melody (MG-3812) or nothing plays there.
std::string engineInSection(const TrackStmt& t, const std::string& section) {
    if (!t.sections.empty() && std::find(t.sections.begin(), t.sections.end(), section) == t.sections.end()) return {};
    for (const auto& o : t.overrides) {
        if (o.section != section) continue;
        if (o.mute) return {};
        if (o.engine) return *o.engine;
        if (o.theme || !o.anchors.empty()) return {};
    }
    return t.engine.value_or("");
}

// False when sections of the song were moved, added or made longer without the plan: then the bars of the plan are not those of the song.
bool sameSections(const Document& plan, const Composition& song) {
    if (plan.sections.size() != song.sections.size()) return false;
    int bar = 0;
    for (std::size_t i = 0; i < plan.sections.size(); ++i) {
        const Section& s = song.sections[i];
        if (s.label != plan.sections[i].name || s.startBar != bar || s.bars != plan.sections[i].bars) return false;
        bar += s.bars;
    }
    return true;
}

}  // namespace

bool planLost(const Document& plan, const Composition& song, const Track& track) {
    if (std::any_of(plan.tracks.begin(), plan.tracks.end(), [&](const TrackStmt& t) { return t.name == track.name; })) return false;
    const auto record = song.metadata.find(engineRecordKey(track.id));
    if (record == song.metadata.end()) return true;
    const auto read = readEngineRecord(record->second);
    return !read || read->exceptPlan;
}

std::vector<EngineBars> plannedEngineBars(const Document& plan, const std::string& track) {
    std::vector<EngineBars> bars;
    const auto stmt = std::find_if(plan.tracks.begin(), plan.tracks.end(), [&](const TrackStmt& t) { return t.name == track; });
    if (stmt == plan.tracks.end()) return bars;
    int bar = 1;
    for (const auto& section : plan.sections) {
        const std::string engine = engineInSection(*stmt, section.name);
        if (!engine.empty() && section.bars > 0) appendEngineBars(bars, {engine, bar, bar + section.bars - 1});
        bar += section.bars;
    }
    return bars;
}

std::optional<std::vector<EngineBars>> engineBars(const Document& plan, const Composition& song, const Track& track) {
    const auto record = song.metadata.find(engineRecordKey(track.id));
    if (record == song.metadata.end()) return plannedEngineBars(plan, track.name);
    const auto read = readEngineRecord(record->second);
    if (!read) return std::nullopt;
    if (!read->exceptPlan) return read->bars;
    std::vector<EngineBars> bars = plannedEngineBars(plan, track.name);
    for (const EngineBars& b : read->bars) bars = overlayEngineBars(bars, b.from, b.to, {b});
    return bars;
}

void setEngineBars(const Document& plan, Composition& song, const Track& track, const std::vector<EngineBars>& bars) {
    if (bars == plannedEngineBars(plan, track.name)) {
        song.metadata.erase(engineRecordKey(track.id));
        return;
    }
    song.metadata[engineRecordKey(track.id)] = engineRecordText({false, bars});
}

std::optional<Json> engineListJson(const Document& plan, const Composition& song, const Track& track) {
    if (!sameSections(plan, song) || planLost(plan, song, track)) return std::nullopt;
    const auto bars = engineBars(plan, song, track);
    if (!bars) return std::nullopt;
    std::vector<std::string> engines;  // each once, in the order of the first bar
    for (const EngineBars& b : *bars)
        if (std::find(engines.begin(), engines.end(), b.engine) == engines.end()) engines.push_back(b.engine);
    // One engine is the one that the track names, so there is nothing to add; unless the engine of the track was changed and no bar
    // was written again.
    const bool changed = song.metadata.count(engineRecordKey(track.id)) != 0 && engines.size() == 1 && engines.front() != track.engine;
    if (engines.size() < 2 && !changed) return std::nullopt;
    Json list = Json::array();
    for (const std::string& engine : engines) {
        Json spans = Json::array();
        for (const EngineBars& b : *bars) {
            if (b.engine != engine) continue;
            Json span = Json::object();
            span["from"] = Json(b.from);
            span["to"] = Json(b.to);
            spans.push(span);
        }
        Json row = Json::object();
        row["engine"] = Json(engine);
        row["bars"] = spans;
        list.push(row);
    }
    return list;
}

const char* engineListSchema() {
    return R"({"type":"array","minItems":1,"items":{"type":"object","required":["engine","bars"],"properties":{
        "engine":{"type":"string","description":"the asked engine; when another one played, engine_swaps in the answer that made the notes names it"},
        "bars":{"type":"array","items":{"type":"object","required":["from","to"],"properties":{"from":{"type":"integer","minimum":1},"to":{"type":"integer","minimum":1}}}}}}})";
}

}  // namespace mg::mgl
