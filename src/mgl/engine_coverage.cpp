// MG-2232: see include/midigenesis/mgl/engine_coverage.h.
#include "midigenesis/mgl/engine_coverage.h"

#include <algorithm>
#include <charconv>
#include <string_view>

#include "midigenesis/core/engine_record.h"

namespace mg::mgl {

namespace {

// Adds a span at the end; one that continues the last span of the same engine makes it longer.
void append(std::vector<EngineBars>& bars, const EngineBars& span) {
    if (!bars.empty() && bars.back().engine == span.engine && bars.back().to + 1 == span.from) bars.back().to = span.to;
    else bars.push_back(span);
}

bool readNumber(std::string_view text, int& value) {
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    return error == std::errc() && end == text.data() + text.size() && value >= 1;
}

std::optional<std::vector<EngineBars>> readRecord(std::string_view text) {
    std::vector<EngineBars> bars;
    while (!text.empty()) {
        const std::size_t semicolon = text.find(';');
        const std::string_view entry = text.substr(0, semicolon);
        text = semicolon == std::string_view::npos ? std::string_view() : text.substr(semicolon + 1);
        const std::size_t dash = entry.find('-'), equals = entry.find('=');
        if (dash == std::string_view::npos || equals == std::string_view::npos || dash > equals) return std::nullopt;
        EngineBars span;
        span.engine = std::string(entry.substr(equals + 1));
        if (span.engine.empty() || !readNumber(entry.substr(0, dash), span.from) || !readNumber(entry.substr(dash + 1, equals - dash - 1), span.to)) return std::nullopt;
        if (span.to < span.from || (!bars.empty() && span.from <= bars.back().to)) return std::nullopt;
        bars.push_back(std::move(span));
    }
    return bars;
}

// The engine of the track in a section; empty when a theme or nothing plays there.
std::string engineInSection(const TrackStmt& t, const std::string& section) {
    if (!t.sections.empty() && std::find(t.sections.begin(), t.sections.end(), section) == t.sections.end()) return {};
    for (const auto& o : t.overrides) {
        if (o.section != section) continue;
        if (o.mute) return {};
        if (o.engine) return *o.engine;
        if (o.theme) return {};
    }
    return t.engine.value_or("");
}

}  // namespace

std::vector<EngineBars> plannedEngineBars(const Document& plan, const std::string& track) {
    std::vector<EngineBars> bars;
    const auto stmt = std::find_if(plan.tracks.begin(), plan.tracks.end(), [&](const TrackStmt& t) { return t.name == track; });
    if (stmt == plan.tracks.end()) return bars;
    int bar = 1;
    for (const auto& section : plan.sections) {
        const std::string engine = engineInSection(*stmt, section.name);
        if (!engine.empty() && section.bars > 0) append(bars, {engine, bar, bar + section.bars - 1});
        bar += section.bars;
    }
    return bars;
}

std::optional<std::vector<EngineBars>> engineBars(const Document& plan, const Composition& song, const Track& track) {
    const auto record = song.metadata.find(engineRecordKey(track.id));
    if (record == song.metadata.end()) return plannedEngineBars(plan, track.name);
    return readRecord(record->second);
}

void setEngineBars(const Document& plan, Composition& song, const Track& track, const std::vector<EngineBars>& bars) {
    if (bars == plannedEngineBars(plan, track.name)) {
        song.metadata.erase(engineRecordKey(track.id));
        return;
    }
    std::string text;
    for (const EngineBars& b : bars) text += (text.empty() ? "" : ";") + std::to_string(b.from) + "-" + std::to_string(b.to) + "=" + b.engine;
    song.metadata[engineRecordKey(track.id)] = text;
}

std::vector<EngineBars> overlayEngineBars(const std::vector<EngineBars>& bars, int from, int to, const std::vector<EngineBars>& written) {
    std::vector<EngineBars> out;
    for (const EngineBars& b : bars)
        if (b.from < from) append(out, {b.engine, b.from, std::min(b.to, from - 1)});
    for (const EngineBars& b : written) append(out, b);
    for (const EngineBars& b : bars)
        if (b.to > to) append(out, {b.engine, std::max(b.from, to + 1), b.to});
    return out;
}

std::optional<Json> engineListJson(const Document& plan, const Composition& song, const Track& track) {
    const auto bars = engineBars(plan, song, track);
    if (!bars) return std::nullopt;
    std::vector<std::string> engines;  // each once, in the order of the first bar
    for (const EngineBars& b : *bars)
        if (std::find(engines.begin(), engines.end(), b.engine) == engines.end()) engines.push_back(b.engine);
    if (engines.size() < 2) return std::nullopt;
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
    return R"({"type":"array","minItems":2,"items":{"type":"object","required":["engine","bars"],"properties":{
        "engine":{"type":"string"},
        "bars":{"type":"array","items":{"type":"object","required":["from","to"],"properties":{"from":{"type":"integer","minimum":1},"to":{"type":"integer","minimum":1}}}}}}})";
}

}  // namespace mg::mgl
