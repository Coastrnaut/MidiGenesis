// MG-4303 private marks (see include/midigenesis/core/private_marks.h). Qt-free.
#include "midigenesis/core/private_marks.h"

#include <algorithm>
#include <set>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"

namespace mg {

namespace {

constexpr Tick kMaxTick = Tick{1} << 40;

// The number of "pm<n>", or 0 for any other text.
int markNumber(const std::string& id) {
    if (id.size() < 3 || id.size() > 8 || id.compare(0, 2, "pm") != 0 || id[2] == '0') return 0;
    int n = 0;
    for (std::size_t i = 2; i < id.size(); ++i) {
        if (id[i] < '0' || id[i] > '9') return 0;
        n = n * 10 + (id[i] - '0');
    }
    return n;
}

Status bad(const std::string& why) { return Status::fail("private.bad_mark", why); }

Status validMark(const PrivateMark& m) {
    if (markNumber(m.id) == 0) return bad("a mark is numbered pm1 to pm999999");
    if (m.by != "person" && m.by != "program") return bad("a mark is set by a person or by the program");
    if (m.at.size() > 32) return bad("the time of a mark is too long");
    for (unsigned char ch : m.at)
        if (ch < 0x20 || ch > 0x7e) return bad("the time of a mark has a wrong character");
    for (std::size_t i = 0; i < m.tracks.size(); ++i)
        if (m.tracks[i] == 0 || (i > 0 && m.tracks[i] <= m.tracks[i - 1])) return bad("track numbers must be ascending and unique");
    const bool range = m.kind == PrivateMarkKind::Section || m.kind == PrivateMarkKind::Bars;
    if (range ? (m.start < 0 || m.end <= m.start || m.end > kMaxTick) : (m.start != 0 || m.end != 0))
        return bad(range ? "the start of a marked range must lie before its end" : "this kind of mark has no range");
    if (m.kind == PrivateMarkKind::Track && m.tracks.empty()) return bad("a track mark names a track");
    if ((m.kind == PrivateMarkKind::Song || m.kind == PrivateMarkKind::Section) && !m.tracks.empty())
        return bad("this kind of mark names no track");
    if (!m.lost.empty() && (m.kind != PrivateMarkKind::Song || m.by != "program")) return bad("only the program's song mark names lost marks");
    if (m.lost.size() > kMaxPrivateMarks) return bad("too many lost marks");
    for (const auto& l : m.lost)
        if (markNumber(l) == 0) return bad("a lost mark has a wrong number");
    return okStatus();
}

Json markJson(const PrivateMark& m) {
    Json j = Json::object();
    j["at"] = m.at;
    j["by"] = m.by;
    j["id"] = m.id;
    j["kind"] = privateMarkKindName(m.kind);
    if (m.end > m.start) {
        j["start"] = static_cast<std::int64_t>(m.start);
        j["end"] = static_cast<std::int64_t>(m.end);
    }
    if (!m.tracks.empty()) {
        Json t = Json::array();
        for (auto id : m.tracks) t.push(Json(static_cast<std::int64_t>(id)));
        j["tracks"] = t;
    }
    if (!m.lost.empty()) {
        Json l = Json::array();
        for (const auto& id : m.lost) l.push(Json(id));
        j["lost"] = l;
    }
    return j;
}

bool markFromJson(const Json& j, PrivateMark& m) {
    if (!j.isObject()) return false;
    for (const auto& [key, value] : j.asObject()) {
        if (key == "at" && value.isString()) m.at = value.asString();
        else if (key == "by" && value.isString()) m.by = value.asString();
        else if (key == "id" && value.isString()) m.id = value.asString();
        else if (key == "kind" && value.isString()) {
            const std::string k = value.asString();
            if (k == "song") m.kind = PrivateMarkKind::Song;
            else if (k == "track") m.kind = PrivateMarkKind::Track;
            else if (k == "section") m.kind = PrivateMarkKind::Section;
            else if (k == "bars") m.kind = PrivateMarkKind::Bars;
            else return false;
        } else if (key == "start" && value.isInt()) m.start = value.asInt();
        else if (key == "end" && value.isInt()) m.end = value.asInt();
        else if (key == "tracks" && value.isArray()) {
            for (const auto& t : value.asArray()) {
                if (!t.isInt() || t.asInt() <= 0) return false;
                m.tracks.push_back(static_cast<StableId>(t.asInt()));
            }
        } else if (key == "lost" && value.isArray()) {
            for (const auto& l : value.asArray()) {
                if (!l.isString()) return false;
                m.lost.push_back(l.asString());
            }
        } else return false;  // an unknown field may mean "more private": not ours to judge
    }
    for (const char* need : {"at", "by", "id", "kind"})
        if (!j.contains(need)) return false;
    return validMark(m).ok();
}

// Every note of the song lies under a mark of a track or of all tracks.
bool coversEverything(const std::vector<PrivateMark>& marks, const Composition& c) {
    bool anyNote = false;
    for (const auto& t : c.tracks) {
        const bool whole = std::any_of(marks.begin(), marks.end(), [&](const PrivateMark& m) {
            return m.kind == PrivateMarkKind::Track && privateMarkCovers(m, t.id);
        });
        for (const auto& n : t.notes) {
            anyNote = true;
            if (whole) break;
            const bool in = std::any_of(marks.begin(), marks.end(), [&](const PrivateMark& m) {
                return m.end > m.start && privateMarkCovers(m, t.id) && n.start >= m.start && n.start < m.end;
            });
            if (!in) return false;
        }
    }
    return anyNote;
}

}  // namespace

std::string privateMarkKindName(PrivateMarkKind k) {
    switch (k) {
        case PrivateMarkKind::Song: return "song";
        case PrivateMarkKind::Track: return "track";
        case PrivateMarkKind::Section: return "section";
        case PrivateMarkKind::Bars: return "bars";
    }
    return "song";
}

PrivateMarks privateMarksOf(const Composition& c) {
    PrivateMarks out;
    const auto it = c.metadata.find(kPrivateMarksKey);
    if (it == c.metadata.end()) return out;
    out.state = PrivateState::Unreadable;
    const auto j = Json::parse(it->second);
    if (!j.ok() || !j->isArray() || j->asArray().empty() || j->asArray().size() > kMaxPrivateMarks) return out;
    std::vector<PrivateMark> marks;
    std::set<std::string> ids;
    for (const auto& e : j->asArray()) {
        PrivateMark m;
        if (!markFromJson(e, m) || !ids.insert(m.id).second) return out;
        marks.push_back(std::move(m));
    }
    out.marks = std::move(marks);
    out.state = PrivateState::Some;
    bool whole = false, unsettled = false;
    for (const auto& m : out.marks) {
        if (m.kind == PrivateMarkKind::Song) whole = true;
        if (!m.lost.empty()) unsettled = true;
    }
    if (unsettled) out.state = PrivateState::Unsettled;
    else if (whole || coversEverything(out.marks, c)) out.state = PrivateState::Whole;
    return out;
}

Status setPrivateMarks(Composition& c, std::vector<PrivateMark> marks) {
    if (marks.empty()) {
        c.metadata.erase(kPrivateMarksKey);
        return okStatus();
    }
    std::set<std::string> ids;
    for (auto& m : marks) {
        std::sort(m.tracks.begin(), m.tracks.end());
        m.tracks.erase(std::unique(m.tracks.begin(), m.tracks.end()), m.tracks.end());
        if (auto s = validMark(m); !s.ok()) return s;
        if (!ids.insert(m.id).second) return bad("two marks have the number " + m.id);
    }
    if (marks.size() > kMaxPrivateMarks) {
        PrivateMark all;
        all.id = nextPrivateMarkId(marks);
        all.by = "program";
        all.at = marks.back().at;
        marks = {all};
    }
    std::sort(marks.begin(), marks.end(), [](const PrivateMark& a, const PrivateMark& b) { return markNumber(a.id) < markNumber(b.id); });
    c.metadata[kPrivateMarksKey] = privateMarksJson(marks);
    return okStatus();
}

Composition withoutPrivateMarks(Composition c) {
    c.metadata.erase(kPrivateMarksKey);
    return c;
}

int highestPrivateMarkNumber(const std::vector<PrivateMark>& marks) {
    int top = 0;
    for (const auto& m : marks) {
        top = std::max(top, markNumber(m.id));
        for (const auto& l : m.lost) top = std::max(top, markNumber(l));
    }
    return top;
}

std::string nextPrivateMarkId(const std::vector<PrivateMark>& a, const std::vector<PrivateMark>& b, int usedNumbers) {
    return "pm" + std::to_string(std::max({usedNumbers, highestPrivateMarkNumber(a), highestPrivateMarkNumber(b)}) + 1);
}

std::string privateMarksJson(const std::vector<PrivateMark>& marks) {
    Json a = Json::array();
    for (const auto& m : marks) a.push(markJson(m));
    return a.dump();
}

std::string privateMarksFingerprint(const PrivateMarks& m) {
    if (m.state == PrivateState::None) return "none";
    if (m.state == PrivateState::Unreadable) return "unreadable";
    return sha256Hex(privateMarksJson(m.marks));
}

PrivateMarks joinPrivateMarks(const PrivateMarks& a, const PrivateMarks& b) {
    if (!b.any() || a.state == PrivateState::Unreadable) return a;
    if (!a.any() || b.state == PrivateState::Unreadable) return b;
    PrivateMarks out = a;
    for (const auto& m : b.marks)
        if (std::none_of(a.marks.begin(), a.marks.end(), [&](const PrivateMark& x) { return x.id == m.id; })) out.marks.push_back(m);
    std::sort(out.marks.begin(), out.marks.end(), [](const PrivateMark& x, const PrivateMark& y) { return markNumber(x.id) < markNumber(y.id); });
    const auto has = [&](PrivateState s) { return a.state == s || b.state == s; };
    out.state = has(PrivateState::Unsettled) ? PrivateState::Unsettled : has(PrivateState::Whole) ? PrivateState::Whole : PrivateState::Some;
    return out;
}

bool privateMarkCovers(const PrivateMark& m, StableId track) {
    if (m.kind == PrivateMarkKind::Song || m.kind == PrivateMarkKind::Section) return true;
    if (m.kind == PrivateMarkKind::Bars && m.tracks.empty()) return true;
    return std::binary_search(m.tracks.begin(), m.tracks.end(), track);
}

bool trackHasPrivatePart(const PrivateMarks& m, StableId track) {
    return m.state == PrivateState::Unreadable ||
           std::any_of(m.marks.begin(), m.marks.end(), [&](const PrivateMark& x) { return privateMarkCovers(x, track); });
}

bool isPrivatePlace(const PrivateMarks& m, StableId track, Tick start, Tick end) {
    return m.state == PrivateState::Unreadable || std::any_of(m.marks.begin(), m.marks.end(), [&](const PrivateMark& x) {
        return privateMarkCovers(x, track) && (x.end <= x.start || (x.start < end && x.end > start));
    });
}

void markPrivatePlace(Composition& c, StableId track, Tick start, Tick end) {
    auto own = privateMarksOf(c);
    if (own.state == PrivateState::Unreadable) return;
    for (const auto& m : own.marks)
        if (privateMarkCovers(m, track) && (m.end <= m.start || (m.start <= start && m.end >= end))) return;
    PrivateMark m;
    m.id = nextPrivateMarkId(own.marks);
    m.kind = PrivateMarkKind::Bars;
    m.tracks = {track};
    m.start = start;
    m.end = end;
    m.by = "program";
    own.marks.push_back(std::move(m));
    if (!setPrivateMarks(c, std::move(own.marks)).ok()) c.metadata[kPrivateMarksKey] = "unreadable";  // never open by mistake
}

Result<PrivateMark> privateMarkFor(const Composition& c, const PrivateMarkPlace& place) {
    using R = Result<PrivateMark>;
    PrivateMark m;
    m.kind = place.kind;
    const bool bars = place.kind == PrivateMarkKind::Bars;
    if (place.kind == PrivateMarkKind::Track || bars) {
        m.tracks = place.tracks;
        std::sort(m.tracks.begin(), m.tracks.end());
        m.tracks.erase(std::unique(m.tracks.begin(), m.tracks.end()), m.tracks.end());
        if (m.tracks.empty() && !bars) return R::fail("private.bad_mark", "choose a track");
        for (auto id : m.tracks)
            if (std::none_of(c.tracks.begin(), c.tracks.end(), [&](const Track& t) { return t.id == id; }))
                return R::fail("private.bad_mark", "this song has no track " + std::to_string(id));
    }
    int from = place.startBar, to = place.endBar;
    if (place.kind == PrivateMarkKind::Section) {
        if (place.section >= c.sections.size()) return R::fail("private.bad_mark", "this song has no such section");
        from = c.sections[place.section].startBar;
        to = from + c.sections[place.section].bars;
    }
    if (bars || place.kind == PrivateMarkKind::Section) {
        if (from < 0 || to <= from) return R::fail("private.bad_mark", "the first bar must lie before the end");
        if (bars && from >= c.totalBars()) return R::fail("private.bad_mark", "this song ends before bar " + std::to_string(from + 1));
        m.start = c.timeMap.barToTick(from);
        m.end = c.timeMap.barToTick(to);
    }
    return m;
}

std::string privateTrackWord(const PrivateMarks& m, StableId track) {
    if (m.state == PrivateState::Unreadable || m.state == PrivateState::Whole || m.state == PrivateState::Unsettled) return "private";
    for (const auto& x : m.marks)
        if (x.kind == PrivateMarkKind::Track && privateMarkCovers(x, track)) return "private";  // a section or bars: only a part of it
    return trackHasPrivatePart(m, track) ? "partly private" : "";
}

std::string privatePlaceWord(const PrivateMarks& m, const Composition& c, Tick start, Tick end) {
    if (m.state == PrivateState::None) return "";
    if (m.state == PrivateState::Unreadable) return "private";
    bool some = false;
    for (const auto& x : m.marks) {
        const bool timed = x.kind == PrivateMarkKind::Section || x.kind == PrivateMarkKind::Bars;
        if (x.kind == PrivateMarkKind::Song || (timed && x.tracks.empty() && x.start <= start && x.end >= end)) return "private";
        some = some || !timed || (x.start < end && x.end > start);
    }
    return some && !c.tracks.empty() ? "partly private" : "";
}

std::string privateRemovalText(const PrivateMark& m, const Composition& c) {
    return "AI features and connected assistants of MidiGenesis can then get " + describePrivateMark(m, c) + " again, unless another mark covers it.";
}

std::string describePrivateMark(const PrivateMark& m, const Composition& c) {
    std::string names;
    for (auto id : m.tracks) {
        std::string name = "number " + std::to_string(id) + " (not in this version)";  // owner wording, draft
        for (const auto& t : c.tracks)
            if (t.id == id) name = "'" + t.name + "'";
        names += (names.empty() ? "" : ", ") + name;
    }
    if (m.kind == PrivateMarkKind::Song) return m.lost.empty() ? "the whole song" : "the whole song, because a private part lost its place";
    if (m.kind == PrivateMarkKind::Track) return (m.tracks.size() == 1 ? "track " : "tracks ") + names;
    const int first = c.timeMap.tickToBar(m.start).bar + 1;
    const int last = c.timeMap.tickToBar(m.end - 1).bar + 1;
    const std::string bars = first == last ? "bar " + std::to_string(first) : "bars " + std::to_string(first) + "-" + std::to_string(last);
    if (m.kind == PrivateMarkKind::Section) {
        std::string label;
        for (const auto& s : c.sections)
            if (c.timeMap.barToTick(s.startBar) == m.start && c.timeMap.barToTick(s.startBar + s.bars) == m.end) label = s.label;
        return (label.empty() ? std::string("section, ") : "section '" + label + "', ") + bars;
    }
    return bars + (m.tracks.empty() ? " on all tracks" : " on " + names);
}

bool isPrivateText(std::string_view text) {
    // Anywhere in the text, so a line that was moved or indented still counts.
    return text.find("midigenesis-private:") != std::string_view::npos;
}

std::string withPrivateLine(std::string text) {
    if (isPrivateText(text)) return text;
    return std::string(kPrivateTextLine) + "\n" + text;
}

std::string withoutPrivateLine(std::string_view text) {
    if (!isPrivateText(text)) return std::string(text);
    std::string out;
    for (std::size_t at = 0; at < text.size();) {
        const std::size_t end = std::min(text.find('\n', at), text.size() - 1) + 1;
        const auto line = text.substr(at, end - at);
        const auto first = line.find_first_not_of(" \t");
        // Only a line that is nothing but this remark goes; in any other place the words stay.
        if (first == std::string_view::npos || line.substr(first, 2) != "//" || !isPrivateText(line)) out += line;
        at = end;
    }
    return out;
}

void markWholeSongPrivate(Composition& c) {
    if (hasPrivateMarks(c)) return;
    PrivateMark all;  // the whole song
    all.id = "pm1";
    all.by = "program";
    (void)setPrivateMarks(c, {all});
}

std::string privateFileNote(const PrivateMarks& marks) {
    switch (marks.state) {
        case PrivateState::None: return {};
        case PrivateState::Whole: return "This song is marked private. The file holds all of it: whoever gets the file can read it, and so can an AI that gets it.";
        case PrivateState::Unreadable:
            return "It can't be read which parts of this song are private. The file holds all of it: whoever gets the file can read it, and so can an AI that gets it.";
        default: break;
    }
    return "Parts of this song are marked private. The file holds them too: whoever gets the file can read them, and so can an AI that gets it.";
}

}  // namespace mg
