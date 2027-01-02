// MG-4123: see the header.
#include "midigenesis/midi/lyric_marks.h"

#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/core/text.h"

namespace mg::midi {
namespace {
bool validText(const std::string& s, std::size_t maxBytes) {
    if (s.empty() || s.size() > maxBytes || !text::isValidUtf8(s)) return false;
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
// `s` on one line, cut to 60 bytes at the start of a character ("..." after a cut).
std::string shortText(std::string s) {
    constexpr std::size_t kMaxBytes = 60;
    for (char& ch : s)
        if (static_cast<unsigned char>(ch) < 0x20) ch = ' ';
    if (s.size() <= kMaxBytes) return s;
    std::size_t end = kMaxBytes;
    while (end > 0 && (static_cast<unsigned char>(s[end]) & 0xC0) == 0x80) --end;
    return s.substr(0, end) + "...";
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

std::size_t appendLyricEvents(const Track& track, const LyricEntry& entry, RawTrack& out,
                              std::vector<std::pair<Tick, std::string>>* leftOut) {
    std::set<Tick> starts;
    for (const Note& n : track.notes)
        if (n.duration > 0) starts.insert(n.start);
    std::size_t written = 0;
    for (const auto& [tick, text] : entry.events) {
        if (!starts.count(tick)) {
            if (leftOut) leftOut->emplace_back(tick, text);
            continue;
        }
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

std::string fittedWordsText(const Composition& c) {
    constexpr std::size_t kMaxQuotedParts = 4;
    std::vector<std::pair<std::string, std::string>> found;  // part, words
    std::set<std::string> known;
    for (const Track& t : c.tracks) {
        known.insert(lyricEntryKey(t.id));
        if (auto e = lyricEntryOf(c, t.id)) found.emplace_back(t.name.empty() ? roleName(t.role) : t.name, e->words);
    }
    for (const auto& [key, value] : c.metadata) {
        if (key.rfind(kLyricEntryPrefix, 0) != 0 || known.count(key)) continue;
        if (auto e = decodeLyricEntry(value)) found.emplace_back("a removed part", e->words);
    }
    std::string out;
    for (std::size_t i = 0; i < found.size() && i < kMaxQuotedParts; ++i)
        out += (i ? "; " : "") + found[i].first + ": \"" + shortText(found[i].second) + "\"";
    if (const std::size_t more = found.size() > kMaxQuotedParts ? found.size() - kMaxQuotedParts : 0)
        out += "; " + std::to_string(more) + (more == 1 ? " more part" : " more parts");
    return out;
}

std::string droppedWordsText(const std::string& words, const std::string& keeper) {
    if (words.empty()) return {};
    return "The words fitted to the melody were dropped (" + words + ")" + (keeper.empty() ? "." : "; " + keeper + " keeps them.");
}

}  // namespace mg::midi
