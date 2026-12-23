// MG-4123: see the header.
#include "midigenesis/midi/lyric_marks.h"

#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/core/text.h"

namespace mg::midi {
namespace {
bool validText(const std::string& s, std::size_t maxBytes) {
    if (s.empty() || s.size() > maxBytes || !isValidUtf8(s)) return false;
    for (unsigned char ch : s)
        if (ch < 0x20 && ch != '\n' && ch != '\t') return false;
    return true;
}
bool validEntry(const LyricEntry& e) {
    if (!validText(e.words, kMaxLyricWordsBytes)) return false;
    Tick last = -1;
    for (const auto& [tick, text] : e.events) {
        if (tick < 0 || tick <= last || !validText(text, kMaxLyricEventBytes)) return false;
        last = tick;
    }
    return true;
}
}  // namespace

std::string lyricEntryKey(StableId trackId) { return kLyricEntryPrefix + std::to_string(trackId); }

std::optional<std::string> encodeLyricEntry(const LyricEntry& e) {
    if (!validEntry(e)) return std::nullopt;
    Json j = Json::object();
    j["words"] = e.words;
    Json events = Json::array();
    for (const auto& [tick, text] : e.events) {
        Json pair = Json::array();
        pair.push(Json(static_cast<std::int64_t>(tick)));
        pair.push(Json(text));
        events.push(std::move(pair));
    }
    j["events"] = std::move(events);
    std::string out = j.dump();
    if (out.size() > kMaxLyricEntryBytes) return std::nullopt;
    return out;
}

std::optional<LyricEntry> decodeLyricEntry(const std::string& text) {
    if (text.empty() || text.size() > kMaxLyricEntryBytes) return std::nullopt;
    auto parsed = Json::parse(text);
    if (!parsed.ok()) return std::nullopt;
    const Json& j = parsed.value();
    if (!j.isObject() || !j["words"].isString() || !j["events"].isArray()) return std::nullopt;
    LyricEntry e;
    e.words = j["words"].asString();
    for (const auto& ev : j["events"].asArray()) {
        if (!ev.isArray() || ev.asArray().size() != 2 || !ev.asArray()[0].isInt() || !ev.asArray()[1].isString()) return std::nullopt;
        e.events.emplace_back(static_cast<Tick>(ev.asArray()[0].asInt()), ev.asArray()[1].asString());
    }
    if (!validEntry(e)) return std::nullopt;
    return e;
}

std::optional<LyricEntry> lyricEntryOf(const Composition& c, StableId trackId) {
    auto it = c.metadata.find(lyricEntryKey(trackId));
    if (it == c.metadata.end()) return std::nullopt;
    return decodeLyricEntry(it->second);
}

std::size_t appendLyricEvents(const Track& track, const LyricEntry& entry, RawTrack& out) {
    std::set<Tick> starts;
    for (const Note& n : track.notes)
        if (n.duration > 0) starts.insert(n.start);
    std::size_t written = 0;
    for (const auto& [tick, text] : entry.events) {
        if (!starts.count(tick)) continue;
        RawEvent e;
        e.tick = tick;
        e.status = 0xFF;
        e.metaType = 0x05;
        e.data.assign(text.begin(), text.end());
        out.events.push_back(std::move(e));
        ++written;
    }
    return written;
}

}  // namespace mg::midi
