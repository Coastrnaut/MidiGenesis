// MG-1527, MG-1532: chords and part roles in a MIDI file (see include/midigenesis/midi/song_marks.h).
#include "midigenesis/midi/song_marks.h"

#include <algorithm>
#include <iterator>
#include <set>

#include "midigenesis/core/json.h"

namespace mg::midi {
namespace {

const std::string kChord = "mg:chord ";
const std::string kRole = "mg:role ";
const std::string kDeclare = "mg:declare ";  // MG-2421
// Declaration names and the song metadata they carry, in the order they are written.
const std::pair<const char*, const char*> kDeclarations[] = {
    {"tensions", "analysis.tensions"}, {"swing", "analysis.swing"}, {"style", "analysis.style"}};
constexpr std::size_t kMaxDeclaration = 64;  // characters of a declaration value

bool plainValue(const std::string& v) {
    if (v.empty() || v.size() > kMaxDeclaration) return false;
    for (unsigned char ch : v)
        if (ch < 0x20 || ch == 0x7F) return false;
    return true;
}
constexpr std::size_t kMaxName = 64;  // characters of a chord symbol or roman numeral
constexpr Tick kMaxLength = Tick(1) << 40;

RawEvent textEvent(Tick tick, const std::string& text) {
    RawEvent e;
    e.tick = tick;
    e.status = 0xFF;
    e.metaType = 0x01;
    e.data.assign(text.begin(), text.end());
    return e;
}

// The text behind `prefix`, or nothing when the event is another one.
std::optional<std::string> textAfter(const RawEvent& e, const std::string& prefix) {
    if (!e.isMeta() || e.metaType != 0x01) return std::nullopt;
    const std::string text(e.data.begin(), e.data.end());
    if (text.rfind(prefix, 0) != 0) return std::nullopt;
    return text.substr(prefix.size());
}

// Before the end-of-track event, which is the last one.
void addBeforeEnd(RawTrack& track, RawEvent e) {
    auto end = track.events.end();
    if (end != track.events.begin() && std::prev(end)->isMeta() && std::prev(end)->metaType == 0x2F) --end;
    track.events.insert(end, std::move(e));
}

bool pitchClass(const Json& v, int lowest) { return v.isInt() && v.asInt() >= lowest && v.asInt() <= 11; }

std::optional<ChordEvent> chordOf(Tick start, const std::string& text) {
    const auto parsed = Json::parse(text);
    if (!parsed.ok() || !parsed.value().isObject()) return std::nullopt;
    const Json& j = parsed.value();
    const bool names = j["symbol"].isString() && j["symbol"].asString().size() <= kMaxName && j["roman"].isString() && j["roman"].asString().size() <= kMaxName;
    const bool numbers = pitchClass(j["root"], 0) && pitchClass(j["bass"], -1) && j["length"].isInt() && j["length"].asInt() > 0 && j["length"].asInt() <= kMaxLength;
    if (j.contains("estimated") && !j["estimated"].isBool()) return std::nullopt;
    if (!names || !numbers || !j["notes"].isArray() || j["notes"].size() > 12) return std::nullopt;
    ChordEvent c;
    c.start = start;
    c.duration = j["length"].asInt();
    c.symbol = j["symbol"].asString();
    c.roman = j["roman"].asString();
    c.estimated = j["estimated"].asBool();
    c.root = static_cast<int>(j["root"].asInt());
    c.bass = static_cast<int>(j["bass"].asInt());
    for (const auto& n : j["notes"].asArray()) {
        if (!pitchClass(n, 0)) return std::nullopt;
        c.pitchClasses.push_back(static_cast<int>(n.asInt()));
    }
    return c;
}

}  // namespace

void addSongMarks(const Composition& c, SmfFile& f) {
    if (f.tracks.empty()) return;
    for (const auto& chord : c.chords) {
        if (chord.duration <= 0) continue;
        Json j = Json::object();
        j["symbol"] = chord.symbol;
        j["roman"] = chord.roman;
        j["root"] = chord.root;
        j["bass"] = chord.bass;
        j["length"] = static_cast<std::int64_t>(chord.duration);
        Json notes = Json::array();
        for (int n : chord.pitchClasses) notes.push(Json(n));
        j["notes"] = notes;
        if (chord.estimated) j["estimated"] = true;  // a guess does not come back as the person's own chord
        addBeforeEnd(f.tracks.front(), textEvent(chord.start, kChord + j.dump()));
    }
    for (const auto& [name, key] : kDeclarations) {  // MG-2421: only when the song declares it
        const auto it = c.metadata.find(key);
        if (it != c.metadata.end() && plainValue(it->second)) addBeforeEnd(f.tracks.front(), textEvent(0, kDeclare + name + " " + it->second));
    }
    for (std::size_t i = 0; i < c.tracks.size() && i + 1 < f.tracks.size(); ++i)
        addBeforeEnd(f.tracks[i + 1], textEvent(0, kRole + std::to_string((c.tracks[i].channel & 0x0F) + 1) + " " + roleName(c.tracks[i].role)));
}

bool isSongMark(const RawEvent& e) {
    return textAfter(e, kChord).has_value() || textAfter(e, kRole).has_value() || textAfter(e, kDeclare).has_value();
}

std::optional<TrackRole> markedRole(const RawTrack& track, int channel) {
    const std::string mine = std::to_string(channel + 1) + " ";
    std::optional<TrackRole> found;
    for (const auto& e : track.events) {
        const auto text = textAfter(e, kRole);
        if (!text || text->rfind(mine, 0) != 0) continue;
        const auto role = roleFromName(text->substr(mine.size()));
        if (!role.ok() || (found && *found != role.value())) return std::nullopt;
        found = role.value();
    }
    return found;
}

void readChordMarks(const SmfFile& f, Composition& c, ImportReport& report) {
    for (std::size_t i = 0; i < f.tracks.size(); ++i)
        for (const auto& e : f.tracks[i].events) {
            const auto text = textAfter(e, kChord);
            if (!text) continue;
            if (auto chord = chordOf(e.tick, *text)) c.chords.push_back(std::move(*chord));
            else report.warnings.push_back({"import.chord_text_ignored", "mg:chord text event does not name a chord; it was left out", static_cast<int>(i), e.tick});
        }
    std::stable_sort(c.chords.begin(), c.chords.end(), [](const ChordEvent& a, const ChordEvent& b) { return a.start < b.start; });
}

void readDeclarationMarks(const SmfFile& f, Composition& c, ImportReport& report) {
    std::set<std::string> seen;
    for (std::size_t i = 0; i < f.tracks.size(); ++i)
        for (const auto& e : f.tracks[i].events) {
            const auto text = textAfter(e, kDeclare);
            if (!text) continue;
            const auto space = text->find(' ');
            const std::string name = text->substr(0, space);
            const std::string value = space == std::string::npos ? std::string() : text->substr(space + 1);
            const char* key = nullptr;
            for (const auto& [n, k] : kDeclarations)
                if (name == n) key = k;
            if (!key || !plainValue(value) || !seen.insert(name).second) {
                report.warnings.push_back({"import.declaration_text_ignored", "mg:declare text event is no valid declaration; it was left out", static_cast<int>(i), e.tick});
                continue;
            }
            c.metadata[key] = value;
        }
}

}  // namespace mg::midi
