// MG-2232: see include/midigenesis/core/engine_record.h.
#include "midigenesis/core/engine_record.h"

#include <algorithm>
#include <charconv>

namespace mg {

namespace {

constexpr std::string_view kExceptPlan = "plan;";

bool readNumber(std::string_view text, int& value) {
    const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
    return error == std::errc() && end == text.data() + text.size() && value >= 1;
}

}  // namespace

void appendEngineBars(std::vector<EngineBars>& bars, const EngineBars& span) {
    if (!bars.empty() && bars.back().engine == span.engine && bars.back().to + 1 == span.from) bars.back().to = span.to;
    else bars.push_back(span);
}

std::vector<EngineBars> overlayEngineBars(const std::vector<EngineBars>& bars, int from, int to, const std::vector<EngineBars>& written) {
    std::vector<EngineBars> out;
    for (const EngineBars& b : bars)
        if (b.from < from) appendEngineBars(out, {b.engine, b.from, std::min(b.to, from - 1)});
    for (const EngineBars& b : written) appendEngineBars(out, b);
    for (const EngineBars& b : bars)
        if (b.to > to) appendEngineBars(out, {b.engine, std::max(b.from, to + 1), b.to});
    return out;
}

std::optional<EngineRecord> readEngineRecord(std::string_view text) {
    EngineRecord record;
    record.exceptPlan = text.substr(0, kExceptPlan.size()) == kExceptPlan;
    if (record.exceptPlan) text.remove_prefix(kExceptPlan.size());
    while (!text.empty()) {
        const std::size_t semicolon = text.find(';');
        const std::string_view entry = text.substr(0, semicolon);
        text = semicolon == std::string_view::npos ? std::string_view() : text.substr(semicolon + 1);
        const std::size_t dash = entry.find('-'), equals = entry.find('=');
        if (dash == std::string_view::npos || equals == std::string_view::npos || dash > equals) return std::nullopt;
        EngineBars span;
        span.engine = std::string(entry.substr(equals + 1));
        if (span.engine.empty() || !readNumber(entry.substr(0, dash), span.from) || !readNumber(entry.substr(dash + 1, equals - dash - 1), span.to)) return std::nullopt;
        if (span.to < span.from || (!record.bars.empty() && span.from <= record.bars.back().to)) return std::nullopt;
        record.bars.push_back(std::move(span));
    }
    return record;
}

std::string engineRecordText(const EngineRecord& record) {
    std::string text;
    for (const EngineBars& b : record.bars) text += (text.empty() ? "" : ";") + std::to_string(b.from) + "-" + std::to_string(b.to) + "=" + b.engine;
    return record.exceptPlan ? std::string(kExceptPlan) + text : text;
}

void noteEngineBars(Composition& song, StableId track, int from, int to, const std::string& engine) {
    const auto stored = song.metadata.find(engineRecordKey(track));
    const bool recorded = stored != song.metadata.end();
    if (!recorded && !song.metadata.count(kPlanCompilerMetadata)) return;
    EngineRecord record;
    record.exceptPlan = true;
    if (recorded) {
        const auto old = readEngineRecord(stored->second);
        if (!old) return;
        record = *old;
    }
    record.bars = overlayEngineBars(record.bars, from, to, {{engine, from, to}});
    song.metadata[engineRecordKey(track)] = engineRecordText(record);
}

}  // namespace mg
