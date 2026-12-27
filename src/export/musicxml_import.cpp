// MG-1603, MG-1529, MG-2117: reading MusicXML (see include/midigenesis/export/musicxml_import.h).
#include "midigenesis/export/musicxml_import.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <map>
#include <numeric>
#include <optional>
#include <ostream>
#include <set>
#include <stdexcept>

#include "midigenesis/core/fs.h"
#include "midigenesis/core/text.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/theory/theory.h"

namespace mg::exporter {
namespace {

// ---------------- a small XML reader ----------------
struct Element {
    std::string name;
    std::map<std::string, std::string> attributes;
    std::string text;
    std::vector<Element> children;

    const Element* child(const std::string& wanted) const {
        for (const auto& c : children)
            if (c.name == wanted) return &c;
        return nullptr;
    }
    std::string childText(const std::string& wanted) const {
        const Element* c = child(wanted);
        return c ? c->text : std::string();
    }
    std::string attribute(const std::string& wanted) const {
        const auto it = attributes.find(wanted);
        return it == attributes.end() ? std::string() : it->second;
    }
};

constexpr std::size_t kMaxBytes = 64u * 1024u * 1024u;
constexpr std::size_t kMaxElements = 2'000'000;
constexpr int kMaxDepth = 64;
constexpr int kMaxMeasures = 10'000;
constexpr int kMaxSongQuarters = 100'000;   // almost 14 hours at 120 BPM
constexpr int kMaxMeasureQuarters = 256;    // a bar of 64/1, the longest one a song holds
constexpr int kMaxDivisions = 32767;        // ticks per quarter note of a song

std::string trimmed(const std::string& s) {
    const auto a = s.find_first_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : s.substr(a, s.find_last_not_of(" \t\r\n") - a + 1);
}

class XmlReader {
public:
    explicit XmlReader(const std::string& text) : s_(text) {}

    Result<Element> document() {
        if (s_.size() > kMaxBytes) return Result<Element>::fail("musicxml.too_large", "the score is " + std::to_string(s_.size()) + " bytes, limit " + std::to_string(kMaxBytes) + " bytes");  // MG-1607
        if (s_.rfind("\xEF\xBB\xBF", 0) == 0) at_ = 3;
        Element root;
        if (!prolog() || !element(root, 0)) return *error_;
        return root;
    }

private:
    bool fail(const std::string& code, const std::string& message) {
        const auto end = s_.begin() + static_cast<std::ptrdiff_t>(std::min(at_, s_.size()));
        if (!error_) error_ = Error{code, message + " (line " + std::to_string(1 + std::count(s_.begin(), end, '\n')) + ")"};
        return false;
    }
    bool syntax(const std::string& what) { return fail("musicxml.syntax", "the file is not well-formed XML: " + what); }
    bool starts(const char* word) const { return s_.compare(at_, std::string(word).size(), word) == 0; }
    bool space() const { return at_ < s_.size() && (s_[at_] == ' ' || s_[at_] == '\t' || s_[at_] == '\r' || s_[at_] == '\n'); }
    void skipSpace() {
        while (space()) ++at_;
    }
    bool skipPast(const char* word) {  // to the place behind the next `word`
        const auto found = s_.find(word, at_);
        if (found == std::string::npos) return syntax(std::string("'") + word + "' is missing");
        at_ = found + std::string(word).size();
        return true;
    }

    // The XML declaration, comments and the document type before the first element.
    bool prolog() {
        if (starts("<?xml")) {
            const std::size_t from = at_;
            if (!skipPast("?>")) return false;
            std::string declaration = s_.substr(from, at_ - from);
            for (auto& c : declaration)
                if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            const auto names = [&declaration](const char* word) { return declaration.find(word) != std::string::npos; };
            if (names("encoding") && !names("utf-8") && !names("us-ascii")) return fail("musicxml.encoding", "only UTF-8 scores are read");
        }
        for (skipSpace(); at_ < s_.size(); skipSpace()) {
            if (starts("<!--")) {
                if (!skipPast("-->")) return false;
            } else if (starts("<?")) {
                if (!skipPast("?>")) return false;
            } else if (starts("<!DOCTYPE")) {
                const std::size_t from = at_;
                if (!skipPast(">")) return false;
                if (s_.substr(from, at_ - from).find('[') != std::string::npos)
                    return fail("musicxml.doctype", "a document type with its own declarations is refused");
            } else {
                return true;
            }
        }
        return syntax("there is no element");
    }

    bool name(std::string& out) {
        const std::size_t from = at_;
        while (at_ < s_.size() && !space() && s_[at_] != '/' && s_[at_] != '>' && s_[at_] != '=' && s_[at_] != '<') ++at_;
        out = s_.substr(from, at_ - from);
        return !out.empty() || syntax("a name is missing");
    }

    // The character or entity at at_, added to `out`.
    bool character(std::string& out) {
        if (s_[at_] != '&') {
            out += s_[at_++];
            return true;
        }
        const auto end = s_.find(';', at_);
        if (end == std::string::npos || end - at_ > 10) return syntax("'&' without an entity");
        const std::string entity = s_.substr(at_ + 1, end - at_ - 1);
        static const std::map<std::string, char> known = {{"amp", '&'}, {"lt", '<'}, {"gt", '>'}, {"quot", '"'}, {"apos", '\''}};
        if (const auto it = known.find(entity); it != known.end()) {
            out += it->second;
        } else if (entity.size() > 1 && entity[0] == '#') {
            const bool hex = entity[1] == 'x';
            const std::string digits = entity.substr(hex ? 2 : 1);
            const bool onlyDigits = !digits.empty() && digits.find_first_not_of(hex ? "0123456789abcdefABCDEF" : "0123456789") == std::string::npos;
            const unsigned long code = onlyDigits ? std::strtoul(digits.c_str(), nullptr, hex ? 16 : 10) : 0;
            if (code == 0 || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) return syntax("a wrong character number");
            addUtf8(out, code);
        } else {
            return fail("musicxml.entity", "the entity '" + entity + "' is refused");
        }
        at_ = end + 1;
        return true;
    }
    static void addUtf8(std::string& out, unsigned long code) {
        const auto byte = [&out](unsigned long v) { out += static_cast<char>(static_cast<unsigned char>(v)); };
        const auto tail = [&](int shift) { byte(0x80 | ((code >> shift) & 0x3F)); };
        if (code < 0x80) {
            byte(code);
        } else if (code < 0x800) {
            byte(0xC0 | (code >> 6));
            tail(0);
        } else if (code < 0x10000) {
            byte(0xE0 | (code >> 12));
            tail(6);
            tail(0);
        } else {
            byte(0xF0 | (code >> 18));
            tail(12);
            tail(6);
            tail(0);
        }
    }

    bool attributes(Element& e) {
        for (skipSpace(); at_ < s_.size() && s_[at_] != '>' && s_[at_] != '/'; skipSpace()) {
            std::string key, value;
            if (!name(key)) return false;
            skipSpace();
            if (at_ >= s_.size() || s_[at_] != '=') return syntax("'=' is missing after " + key);
            ++at_;
            skipSpace();
            if (at_ >= s_.size() || (s_[at_] != '"' && s_[at_] != '\'')) return syntax("the value of " + key + " has no quotes");
            const char quote = s_[at_++];
            while (at_ < s_.size() && s_[at_] != quote)
                if (!character(value)) return false;
            if (at_ >= s_.size()) return syntax("the value of " + key + " does not end");
            ++at_;
            e.attributes[key] = value;
        }
        return at_ < s_.size() || syntax("a tag does not end");
    }

    bool element(Element& e, int depth) {
        if (depth > kMaxDepth) return fail("musicxml.too_deep", "elements are nested too deeply");
        if (++elements_ > kMaxElements) return fail("musicxml.too_large", "the score has more than " + std::to_string(kMaxElements) + " elements, limit " + std::to_string(kMaxElements) + " elements");  // MG-1607
        if (s_[at_] != '<') return syntax("text outside an element");
        ++at_;
        if (!name(e.name) || !attributes(e)) return false;
        if (s_[at_++] == '/') {
            if (at_ >= s_.size() || s_[at_] != '>') return syntax("a tag does not end");
            ++at_;
            return true;
        }
        while (at_ < s_.size()) {
            if (s_[at_] != '<') {
                if (!character(e.text)) return false;
                continue;
            }
            if (starts("</")) {
                at_ += 2;
                std::string closing;
                if (!name(closing)) return false;
                skipSpace();
                if (closing != e.name || at_ >= s_.size() || s_[at_] != '>') return syntax("<" + e.name + "> is closed by </" + closing + ">");
                ++at_;
                e.text = trimmed(e.text);
                return true;
            }
            if (starts("<!--")) {
                if (!skipPast("-->")) return false;
            } else if (starts("<?")) {
                if (!skipPast("?>")) return false;
            } else if (starts("<![CDATA[")) {
                const std::size_t from = at_ + 9;
                at_ = from;
                if (!skipPast("]]>")) return false;
                e.text += s_.substr(from, at_ - 3 - from);
            } else {
                e.children.emplace_back();
                if (!element(e.children.back(), depth + 1)) return false;
            }
        }
        return syntax("<" + e.name + "> does not end");
    }

    const std::string& s_;
    std::size_t at_ = 0;
    std::size_t elements_ = 0;
    std::optional<Error> error_;
};

// ---------------- values ----------------
std::optional<double> number(const std::string& text) {
    if (text.empty()) return std::nullopt;
    char* end = nullptr;
    const double v = std::strtod(text.c_str(), &end);
    if (*end != '\0' || !std::isfinite(v)) return std::nullopt;
    return v;
}
int wholeOr(const std::string& text, int otherwise, int lowest, int highest) {
    const auto v = number(text);
    return v && *v == std::floor(*v) && *v >= lowest && *v <= highest ? static_cast<int>(*v) : otherwise;
}
// A text of the file in a message: at most 24 letters of plain ASCII.
std::string shown(const std::string& text) {
    std::string out = text.substr(0, 24);
    for (auto& c : out)
        if (static_cast<unsigned char>(c) < 0x20 || static_cast<unsigned char>(c) > 0x7E) c = '?';
    return text.size() > 24 ? out + "..." : out;
}
int letterPitchClass(char step) {
    static const int classes[7] = {9, 11, 0, 2, 4, 5, 7};  // A to G
    return step >= 'A' && step <= 'G' ? classes[step - 'A'] : -1;
}
std::string noteName(char step, int alter) { return std::string(1, step) + std::string(static_cast<std::size_t>(std::abs(alter)), alter > 0 ? '#' : 'b'); }
std::string pitchName(int pitch, bool flats = false) { return theory::spellPitchClass(pitch % 12, flats) + std::to_string(pitch / 12 - 1); }

// 1 or -1 when the key signature puts a sharp or a flat on this letter.
int signatureAlter(char step, int fifths) {
    static const std::string sharps = "FCGDAEB";  // flats come in the opposite order
    const int place = static_cast<int>(sharps.find(step));
    if (fifths > 0) return place < fifths ? 1 : 0;
    return 6 - place < -fifths ? -1 : 0;
}
KeySignature keyOf(int fifths, const std::string& mode) {
    static const std::map<std::string, int> tonicAbove = {{"major", 0}, {"ionian", 0}, {"minor", 9}, {"aeolian", 9}, {"dorian", 2},
                                                          {"phrygian", 4}, {"lydian", 5}, {"mixolydian", 7}, {"locrian", 11}};
    const int major = ((fifths * 7) % 12 + 12) % 12;
    const auto it = tonicAbove.find(mode);
    if (it == tonicAbove.end()) return {major, "major"};
    return {(major + it->second) % 12, mode == "ionian" ? "major" : mode == "aeolian" ? "minor" : mode};
}
// The ending of the chord symbol for a MusicXML kind that has no text of its own.
std::optional<std::string> kindEnding(const std::string& kind) {
    static const std::map<std::string, std::string> endings = {
        {"major", ""}, {"minor", "m"}, {"diminished", "dim"}, {"augmented", "aug"}, {"suspended-second", "sus2"}, {"suspended-fourth", "sus4"}, {"power", "5"},
        {"major-sixth", "6"}, {"minor-sixth", "m6"}, {"dominant", "7"}, {"major-seventh", "maj7"}, {"minor-seventh", "m7"}, {"half-diminished", "m7b5"},
        {"diminished-seventh", "dim7"}, {"major-minor", "m(maj7)"}, {"augmented-seventh", "aug7"}, {"dominant-ninth", "9"}, {"major-ninth", "maj9"},
        {"minor-ninth", "m9"}, {"dominant-11th", "11"}, {"minor-11th", "m11"}, {"dominant-13th", "13"}, {"major-13th", "maj13"}, {"minor-13th", "m13"}};
    const auto it = endings.find(kind);
    if (it == endings.end()) return std::nullopt;
    return it->second;
}

// ---------------- the score ----------------
struct Instrument {
    int channel = -1, program = 0, key = -1;  // counted from 0; -1 when the score does not say it
};
struct PartHead {
    std::string name;
    std::map<std::string, Instrument> instruments;
};
struct WrittenNote {
    Tick start = 0, length = 0;
    int bar = 0, pitch = 0;
    std::string voice;
    bool tieStart = false, tieStop = false;
    Articulation articulation = Articulation::Normal;
    Tick attack = 0;  // MG-2319: the performed onset, in divisions after the written one (the note's attack attribute)
};

class ScoreReader {
public:
    Result<ScoreImport> read(const Element& root) {
        if (root.name != "score-partwise")
            return Result<ScoreImport>::fail("musicxml.not_partwise", root.name == "score-timewise" ? "a score whose measures hold the parts (score-timewise) is not read"
                                                                                                     : "the file is no MusicXML score");
        Composition& c = out_.song;
        std::string title = root.child("work") ? root.child("work")->childText("work-title") : std::string();
        if (title.empty()) title = root.childText("movement-title");
        if (!title.empty()) c.title = title;
        const Element* identification = root.child("identification");
        if (const Element* misc = identification ? identification->child("miscellaneous") : nullptr)
            for (const auto& f : misc->children)
                if (f.attribute("name") == "midigenesis-ai-provenance") c.metadata["ai_provenance"] = f.text;
        // MG-1533 (CAP-0178 AC-2): the licence written as <rights> (MG-2120) comes back as the song's licence, as the SMF
        // copyright event does on MIDI import. The first non-empty <rights> is read.
        if (identification)
            for (const auto& r : identification->children)
                if (r.name == "rights" && !r.text.empty()) { c.metadata["licence"] = r.text; break; }
        if (const Element* list = root.child("part-list")) readHeads(*list);
        std::vector<const Element*> parts;
        for (const auto& e : root.children)
            if (e.name == "part") parts.push_back(&e);
        if (const Element* list = root.child("part-list")) findPartsWithoutMusic(*list, parts);
        c.keyDeclared = false;
        c.tempoDeclared = false;
        if (auto s = checkBars(parts); !s.ok()) return s.error();
        c.timeMap = TimeMap(ticksPerQuarter(parts));
        if (!parts.empty()) readMeters(*parts.front());
        if (auto s = placeBars(parts); !s.ok()) return s.error();
        for (std::size_t i = 0; i < parts.size(); ++i) readPart(*parts[i], static_cast<int>(i) + 1);
        if (c.tracks.empty()) return Result<ScoreImport>::fail("musicxml.no_notes", "the score has no notes");
        placeChords();
        std::vector<TempoChange> changes;
        std::uint32_t last = c.timeMap.microsAt(0);
        for (const auto& [tick, bpm] : tempi_) {  // in time order
            const std::uint32_t micros = TempoChange::microsFromBpm(bpm);
            if (tick > 0 && micros == last) continue;  // not a change
            changes.push_back({tick, micros});
            last = micros;
            if (tick == 0) c.tempoDeclared = true;
        }
        c.timeMap.setTempos(changes);
        c.metadata["source"] = "musicxml-import";
        return std::move(out_);
    }

private:
    void find(std::vector<ScoreFinding>& list, const std::string& kind, int bar, const std::string& detail) { list.push_back({kind, part_, partName_, bar, detail}); }

    void readHeads(const Element& list) {
        for (const auto& p : list.children) {
            if (p.name != "score-part") continue;
            PartHead head;
            head.name = p.childText("part-name");
            for (const auto& i : p.children) {
                if (i.name != "midi-instrument") continue;
                Instrument in;
                in.channel = wholeOr(i.childText("midi-channel"), 0, 1, 16) - 1;
                in.program = wholeOr(i.childText("midi-program"), 1, 1, 128) - 1;
                in.key = wholeOr(i.childText("midi-unpitched"), 0, 1, 128) - 1;
                head.instruments[i.attribute("id")] = in;
            }
            heads_[p.attribute("id")] = head;
        }
    }

    // MG-4264: the parts that the list names and the file has no music for: no such part, or a part without a bar.
    void findPartsWithoutMusic(const Element& list, const std::vector<const Element*>& parts) {
        std::set<std::string> seen;
        for (const Element* part : parts)
            if (part->child("measure")) seen.insert(part->attribute("id"));
        for (const auto& p : list.children) {
            if (p.name != "score-part" || !seen.insert(p.attribute("id")).second) continue;
            const std::string written = p.childText("part-name");
            const std::string name = text::cutBetweenLetters(text::oneLine(written.empty() ? p.attribute("id") : written), 128);
            out_.notRead.push_back({"part_missing", 0, name, 0, "the score lists the part \"" + name + "\", but the file has no music for it"});
        }
    }

    // Not too many bars, and every division of the beat is usable: a wrong one would make all lengths after it wrong.
    static Status checkBars(const std::vector<const Element*>& parts) {
        for (std::size_t p = 0; p < parts.size(); ++p) {
            int bar = 0;
            for (const auto& m : parts[p]->children) {
                if (m.name != "measure") continue;
                if (++bar > kMaxMeasures) return Status::fail("musicxml.too_large", "the score has more than " + std::to_string(kMaxMeasures) + " bars, limit " + std::to_string(kMaxMeasures) + " bars");  // MG-1607
                for (const auto& a : m.children) {
                    const Element* divisions = a.name == "attributes" ? a.child("divisions") : nullptr;
                    if (divisions && wholeOr(divisions->text, 0, 1, kMaxDivisions) == 0)
                        return Status::fail("musicxml.divisions", "bar " + std::to_string(bar) + ", part " + std::to_string(p + 1) + ": the division of the beat '" + shown(divisions->text) +
                                                                      "' is no whole number from 1 to " + std::to_string(kMaxDivisions));
                }
            }
        }
        return okStatus();
    }

    // Where each bar starts, and the end of the last one.
    Status placeBars(const std::vector<const Element*>& parts) {
        std::ptrdiff_t bars = 0;
        for (const Element* part : parts)
            bars = std::max(bars, std::count_if(part->children.begin(), part->children.end(), [](const Element& m) { return m.name == "measure"; }));
        const TimeMap& map = out_.song.timeMap;
        const auto& meters = map.meters();
        Tick at = 0;
        barStarts_.assign(1, 0);
        for (std::size_t bar = 0, m = 0; bar < static_cast<std::size_t>(bars); ++bar) {
            while (m + 1 < meters.size() && meters[m + 1].bar <= static_cast<int>(bar)) ++m;
            at += static_cast<Tick>(map.ppq()) * 4 / meters[m].denominator * meters[m].numerator;
            barStarts_.push_back(at);
        }
        if (at > static_cast<Tick>(kMaxSongQuarters) * map.ppq())
            return Status::fail("musicxml.too_large", "the score is longer than " + std::to_string(kMaxSongQuarters) + " quarter notes");
        return okStatus();
    }

    // A number of ticks that holds every division of the score exactly, when there is one.
    int ticksPerQuarter(const std::vector<const Element*>& parts) {
        long long common = 1;
        for (const Element* part : parts)
            for (const auto& m : part->children)
                for (const auto& a : m.children) {
                    const int divisions = a.name == "attributes" ? wholeOr(a.childText("divisions"), 0, 1, kMaxDivisions) : 0;
                    if (divisions == 0) continue;
                    common = std::lcm(common, static_cast<long long>(divisions));
                    if (common > kMaxDivisions) {
                        find(out_.notRead, "rounded", 0, "the parts divide the beat too differently; starts and lengths are rounded to 1/960 of a quarter note");
                        return 960;
                    }
                }
        return static_cast<int>(common < 96 ? common * ((480 + common - 1) / common) : common);
    }

    struct Meter {
        int beats = 0, type = 0;  // 0: not a time signature that a song holds
        std::string text;
    };
    static Meter meterOf(const Element& time) {
        const auto pairs = std::count_if(time.children.begin(), time.children.end(), [](const Element& e) { return e.name == "beats"; });
        Meter m;
        m.text = shown(time.childText("beats")) + "/" + shown(time.childText("beat-type")) + (pairs > 1 ? " + ..." : "");
        if (pairs != 1) return m;
        m.beats = wholeOr(time.childText("beats"), 0, 1, 64);
        m.type = wholeOr(time.childText("beat-type"), 0, 1, 64);
        return m;
    }
    void withoutMetre(int bar) {
        const MeterChange m = out_.song.timeMap.meterAtBar(bar);
        find(out_.notRead, "meter", bar + 1, "bars without a metre start here; they are read in " + std::to_string(m.numerator) + "/" + std::to_string(m.denominator));
    }

    // The time signatures of the first part hold for the whole song.
    void readMeters(const Element& part) {
        int bar = 0;
        bool any = false;
        for (const auto& m : part.children) {
            if (m.name != "measure") continue;
            for (const auto& a : m.children) {
                const Element* time = a.name == "attributes" ? a.child("time") : nullptr;
                if (!time) continue;
                any = true;
                if (time->child("senza-misura")) {
                    withoutMetre(bar);
                    continue;
                }
                const Meter meter = meterOf(*time);
                bool read = meter.beats > 0 && meter.type > 0;
                try {
                    if (read) out_.song.timeMap.setMeter(bar, meter.beats, meter.type);
                } catch (const std::exception&) {
                    read = false;
                }
                if (!read) find(out_.notRead, "meter", bar + 1, "the time signature " + meter.text + " is not read");
            }
            ++bar;
        }
        if (!any) withoutMetre(0);
    }
    // A song has one metre at a time, so another one in a later part is only named.
    void compareMeter(const Element& time, int bar) {
        if (time.child("senza-misura")) return withoutMetre(bar);
        const Meter meter = meterOf(time);
        const MeterChange used = out_.song.timeMap.meterAtBar(bar);
        if (meter.beats == used.numerator && meter.type == used.denominator) return;
        find(out_.notRead, "meter", bar + 1, "the time signature " + meter.text + " is not used; the first part has " + std::to_string(used.numerator) + "/" + std::to_string(used.denominator));
    }

    // The length in ticks; nothing when it is missing, no number, negative or longer than the longest bar.
    std::optional<Tick> ticks(const std::string& duration) const {
        const auto d = number(duration);
        if (!d || *d < 0 || *d > static_cast<double>(kMaxMeasureQuarters) * divisions_) return std::nullopt;
        return static_cast<Tick>(std::llround(*d * out_.song.timeMap.ppq() / divisions_));
    }
    // The same for an <offset>, which may point back; a place outside the song moves to its start or end.
    Tick placeWithOffset(Tick cursor, const Element& e, int bar) {
        const std::string text = e.childText("offset");
        if (text.empty()) return cursor;
        const bool back = text.front() == '-';
        const auto distance = ticks(back ? text.substr(1) : text);
        if (!distance) badLength("the offset", text, bar, "it is not used");
        return std::clamp<Tick>(cursor + (back ? -1 : 1) * distance.value_or(0), 0, barStarts_.back());
    }
    void badLength(const std::string& what, const std::string& text, int bar, const std::string& then) {
        find(out_.notRead, "length", bar + 1, what + " has the length '" + shown(text) + "'; " + then);
    }

    void readPart(const Element& part, int index) {
        const PartHead head = heads_[part.attribute("id")];
        part_ = index;
        partName_ = head.name;
        divisions_ = 1;
        fifths_ = 0;
        transpose_ = 0;
        percussion_ = false;
        written_.clear();
        dynamics_.clear();
        legato_.clear();
        unread_.clear();
        spelling_.clear();
        int bar = 0;
        for (const auto& m : part.children)
            if (m.name == "measure") readMeasure(m, head, bar++);
        for (const auto& [what, seen] : unread_) find(out_.notRead, "not_read", seen.second, std::to_string(seen.first) + " x " + what + " in this part, first in this bar");
        for (const auto& [where, count] : spelling_)
            find(out_.notation, "spelling", where.first, std::to_string(count) + (count == 1 ? " note" : " notes") + " written as " + where.second);
        Track t;
        t.name = head.name;
        const Instrument first = head.instruments.empty() ? Instrument{} : head.instruments.begin()->second;
        t.program = first.program;
        t.channel = percussion_ ? kPercussionChannel : first.channel >= 0 ? first.channel : freeChannel();
        t.role = percussion_ ? TrackRole::Drums : roleOf(head.name);
        t.engine = "import";
        joinTies(t);
        if (t.notes.empty()) return;
        if (t.name.empty()) t.name = roleName(t.role);
        t.id = out_.song.allocateId();
        std::stable_sort(t.notes.begin(), t.notes.end(), [](const Note& a, const Note& b) { return a.start != b.start ? a.start < b.start : a.pitch < b.pitch; });
        for (auto& n : t.notes) n.id = out_.song.allocateId();
        out_.song.tracks.push_back(std::move(t));
    }

    int freeChannel() {  // in order, without the drum channel
        const int ch = nextChannel_++ % 15;
        return ch >= kPercussionChannel ? ch + 1 : ch;
    }
    static TrackRole roleOf(std::string partName) {
        for (auto& c : partName)
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        const auto role = roleFromName(partName);
        return role.ok() ? role.value() : TrackRole::Other;
    }

    void readMeasure(const Element& m, const PartHead& head, int bar) {
        const Tick start = barStarts_[static_cast<std::size_t>(bar)], full = barStarts_[static_cast<std::size_t>(bar) + 1] - start;
        const Tick latest = start + static_cast<Tick>(kMaxMeasureQuarters) * out_.song.timeMap.ppq();
        Tick cursor = start, chordStart = start;
        if (bar == 0) {  // a first measure shorter than its bar is an upbeat and ends where the bar ends
            const Tick length = measureLength(m);
            if (length > 0 && length < full) cursor += full - length;
        }
        bool overfull = false;
        for (const auto& e : m.children) {
            if (e.name == "attributes") readAttributes(e, bar);
            else if (e.name == "backup" || e.name == "forward") {
                const std::string text = e.childText("duration");
                const auto length = ticks(text);
                const Tick to = cursor + (e.name == "backup" ? -1 : 1) * length.value_or(0);
                if (!length || to > latest) badLength("a step " + std::string(e.name == "backup" ? "back" : "forward"), text, bar, "it is left out");
                else if (to < start) badLength("a step back", text, bar, "it ends at the start of the bar");
                if (length && to <= latest) cursor = std::max(start, to);
            }
            else if (e.name == "direction" || e.name == "sound") readDirection(e, cursor, bar);
            else if (e.name == "harmony") readHarmony(e, cursor, bar);
            else if (e.name == "barline" && (e.child("repeat") || e.child("ending"))) find(out_.notRead, "repeat", bar + 1, "a repeat is written; the bars are read once");
            if (e.name != "note") continue;
            if (e.child("grace")) {
                find(out_.notRead, "grace_note", bar + 1, "a grace note is left out");
                continue;
            }
            const std::string text = e.childText("duration");
            const Tick length = ticks(text).value_or(0);
            if (length <= 0 || (e.child("chord") ? chordStart : cursor) + length > latest) {
                badLength(e.child("rest") ? "a rest" : "a note", text, bar, "it is left out");
                continue;
            }
            if (!e.child("chord")) {
                chordStart = cursor;
                cursor += length;
            }
            if (cursor > start + full && !overfull) {
                overfull = true;
                const std::string voice = e.childText("voice");
                find(out_.notation, "overfull_bar", bar + 1, "voice " + (voice.empty() ? std::string("1") : voice) + " is longer than the bar");
            }
            if (e.child("cue")) countUnread("cue note", bar);
            else if (!e.child("rest")) readNote(e, head, bar, chordStart, length);
        }
    }

    Tick measureLength(const Element& m) {
        const int before = divisions_;
        Tick at = 0, longest = 0;
        for (const auto& e : m.children) {
            if (e.name == "attributes") divisions_ = wholeOr(e.childText("divisions"), divisions_, 1, kMaxDivisions);
            else if (e.name == "backup") at = std::max<Tick>(0, at - ticks(e.childText("duration")).value_or(0));
            else if (e.name == "forward" || (e.name == "note" && !e.child("chord") && !e.child("grace"))) at += ticks(e.childText("duration")).value_or(0);
            longest = std::max(longest, at);
        }
        divisions_ = before;
        return longest;
    }

    void readAttributes(const Element& a, int bar) {
        divisions_ = wholeOr(a.childText("divisions"), divisions_, 1, kMaxDivisions);
        if (const Element* t = a.child("transpose"))
            transpose_ = wholeOr(t->childText("chromatic"), 0, -127, 127) + 12 * wholeOr(t->childText("octave-change"), 0, -10, 10);
        if (const Element* time = a.child("time"); time && part_ > 1) compareMeter(*time, bar);
        const Element* key = a.child("key");
        if (!key) return;
        const int fifths = wholeOr(key->childText("fifths"), 99, -7, 7);
        if (fifths == 99) {
            find(out_.notRead, "key", bar + 1, "the key signature is not read");
            return;
        }
        fifths_ = fifths;
        // Every part repeats the key; a part that sounds in another key than it is written names its own.
        if (transpose_ % 12 != 0 || !keyRead_.insert(bar).second) return;
        const KeySignature k = keyOf(fifths, key->childText("mode"));
        Composition& c = out_.song;
        if (bar == 0) {
            c.key = k;
            c.keyDeclared = true;
            return;
        }
        auto place = std::find_if(c.keyChanges.begin(), c.keyChanges.end(), [bar](const KeyChange& x) { return x.bar > bar; });
        const KeySignature& before = place == c.keyChanges.begin() ? c.key : std::prev(place)->key;
        if (!(k == before)) c.keyChanges.insert(place, {bar, k});
    }

    void readDirection(const Element& d, Tick cursor, int bar) {
        const Tick at = placeWithOffset(cursor, d, bar);
        const Element* sound = d.name == "sound" ? &d : d.child("sound");
        const std::string writtenTempo = sound ? sound->attribute("tempo") : std::string();
        std::optional<double> tempo = number(writtenTempo);
        if (!tempo && !writtenTempo.empty()) find(out_.notRead, "tempo", bar + 1, "the tempo '" + shown(writtenTempo) + "' is not read");
        const std::string writtenLevel = sound ? sound->attribute("dynamics") : std::string();
        std::optional<double> level = number(writtenLevel);
        if (level ? *level <= 0 : !writtenLevel.empty()) countUnread("dynamics " + shown(writtenLevel), bar);
        for (const auto& type : d.children) {
            if (type.name != "direction-type") continue;
            for (const auto& mark : type.children) {
                if (mark.name == "metronome") {
                    if (tempo) continue;
                    tempo = metronome(mark);
                    if (!tempo) countUnread("metronome", bar);
                } else if (mark.name == "dynamics") {
                    if (level) continue;
                    level = dynamicsLevel(mark);
                    if (!level) countUnread("dynamics" + (mark.children.empty() ? std::string() : " " + shown(mark.children.front().name)), bar);
                } else if (mark.name == "words" && (mark.text == "legato" || mark.text == "ord.")) {
                    legato_[at] = mark.text == "legato";  // MG-2991: a legato run, ended by "ord." (the export writes both)
                } else {
                    countUnread(mark.name, bar);
                }
            }
        }
        if (tempo) tempi_[at] = usableTempo(*tempo, bar);
        if (level && *level > 0) dynamics_[at] = static_cast<int>(std::clamp(std::round(*level * 0.9), 1.0, 127.0));  // 100 percent is velocity 90
    }
    // As with a MIDI file: a strange tempo is named and kept, one that a song cannot hold is named and moved to the limit.
    double usableTempo(double bpm, int bar) {
        constexpr double slowest = 60'000'000.0 / 16'777'215.0, fastest = 60'000'000.0;
        if (bpm >= midi::kPlausibleMinBpm && bpm <= midi::kPlausibleMaxBpm) return bpm;
        const double used = std::clamp(bpm, slowest, fastest);
        char text[160];
        std::snprintf(text, sizeof text, "the tempo %.6g BPM is outside %d to %d BPM; %.6g BPM is used", bpm, midi::kPlausibleMinBpm, midi::kPlausibleMaxBpm, used);
        find(out_.notRead, "tempo", bar + 1, text);
        return used;
    }
    static std::optional<double> metronome(const Element& m) {
        static const std::map<std::string, double> quarters = {{"whole", 4}, {"half", 2}, {"quarter", 1}, {"eighth", 0.5}, {"16th", 0.25}};
        const auto unit = quarters.find(m.childText("beat-unit"));
        const auto count = number(m.childText("per-minute"));
        if (unit == quarters.end() || !count) return std::nullopt;
        return *count * unit->second * (m.child("beat-unit-dot") ? 1.5 : 1.0);
    }
    static std::optional<double> dynamicsLevel(const Element& d) {  // in percent, as <sound dynamics>
        static const std::map<std::string, double> velocity = {{"pppp", 10}, {"ppp", 20}, {"pp", 32}, {"p", 48}, {"mp", 64}, {"mf", 80}, {"f", 96},
                                                                {"ff", 112}, {"fff", 124}, {"ffff", 127}, {"sf", 112}, {"sfz", 112}, {"fp", 96}};
        const auto it = d.children.empty() ? velocity.end() : velocity.find(d.children.front().name);
        if (it == velocity.end()) return std::nullopt;
        return it->second / 0.9;
    }

    void countUnread(const std::string& what, int bar) { ++unread_.try_emplace(what, 0, bar + 1).first->second.first; }

    void readHarmony(const Element& h, Tick cursor, int bar) {
        const auto name = [&h](const std::string& what) {
            const Element* e = h.child(what);
            const std::string step = e ? e->childText(what + "-step") : std::string();
            return step.size() == 1 && letterPitchClass(step[0]) >= 0 ? noteName(step[0], wholeOr(e->childText(what + "-alter"), 0, -2, 2)) : std::string();
        };
        const std::string root = name("root"), bass = name("bass");
        const Element* kind = h.child("kind");
        std::optional<std::string> ending;
        if (kind) ending = kind->attributes.count("text") ? std::optional<std::string>(kind->attribute("text")) : kindEnding(kind->text);
        ChordEvent c;
        c.start = placeWithOffset(cursor, h, bar);
        c.symbol = root + ending.value_or("") + (bass.empty() ? "" : "/" + bass);
        const auto chord = theory::parseChordSymbol(c.symbol);
        if (root.empty() || !ending || !chord.ok()) {
            find(out_.notRead, "chord_symbol", bar + 1, "the chord symbol '" + c.symbol + "' is not read");
            return;
        }
        c.root = chord->root;
        c.bass = chord->bass;
        c.pitchClasses = chord->pitchClasses();
        out_.song.chords.push_back(std::move(c));
    }
    // A chord symbol holds until the next one, the last until the end of its bar.
    void placeChords() {
        auto& chords = out_.song.chords;
        std::stable_sort(chords.begin(), chords.end(), [](const ChordEvent& a, const ChordEvent& b) { return a.start < b.start; });
        const auto& map = out_.song.timeMap;
        for (std::size_t i = 0; i < chords.size(); ++i) {
            const Tick end = i + 1 < chords.size() ? chords[i + 1].start : map.barToTick(map.tickToBar(chords[i].start).bar + 1);
            chords[i].duration = std::max<Tick>(1, end - chords[i].start);
        }
    }

    void readNote(const Element& e, const PartHead& head, int bar, Tick start, Tick length) {
        WrittenNote n;
        n.start = start;
        n.length = std::max<Tick>(1, length);
        n.bar = bar;
        n.voice = e.childText("voice");
        if (const Element* p = e.child("pitch")) {
            const std::string step = p->childText("step"), written = p->childText("alter");
            const auto alter = number(written.empty() ? "0" : written);
            if (step.size() != 1 || letterPitchClass(step[0]) < 0 || !alter || std::abs(*alter) > 3) {
                countUnread("pitch", bar);
                return;
            }
            const int octave = wholeOr(p->childText("octave"), -9, -1, 10);
            if (octave == -9) {
                find(out_.notRead, "pitch", bar + 1, "a note with the octave '" + shown(p->childText("octave")) + "' is left out");
                return;
            }
            const int semitones = static_cast<int>(std::lround(*alter));
            if (*alter != semitones) find(out_.notRead, "microtone", bar + 1, "a quarter tone is read as the nearest half tone");
            n.pitch = 12 * (octave + 1) + letterPitchClass(step[0]) + semitones + transpose_;
            checkSpelling(step[0], semitones, bar);
        } else {
            percussion_ = true;
            const Element* id = e.child("instrument");
            const auto it = id ? head.instruments.find(id->attribute("id")) : head.instruments.begin();
            n.pitch = it == head.instruments.end() ? -1 : it->second.key;
            if (n.pitch < 0) {
                find(out_.notRead, "unpitched", bar + 1, "a drum note without a MIDI key is left out");
                return;
            }
        }
        if (n.pitch < 0 || n.pitch > 127) {
            countUnread("pitch", bar);
            return;
        }
        for (const auto& t : e.children)
            if (t.name == "tie") (t.attribute("type") == "stop" ? n.tieStop : n.tieStart) = true;
        if (e.attributes.count("attack")) {  // MG-2319: performed timing kept beside the notation
            const auto a = number(e.attribute("attack"));
            if (a && std::abs(*a) < 1e9) n.attack = static_cast<Tick>(std::lround(*a));
            else find(out_.notRead, "attack", bar + 1, "the attack '" + shown(e.attribute("attack")) + "' is not read");
        }
        if (const Element* notations = e.child("notations")) readNotations(*notations, n);
        if (e.child("lyric")) countUnread("lyric", bar);
        written_.push_back(std::move(n));
    }

    void readNotations(const Element& notations, WrittenNote& n) {
        static const std::map<std::string, Articulation> known = {
            {"staccato", Articulation::Staccato}, {"accent", Articulation::Accent}, {"tenuto", Articulation::Tenuto}, {"strong-accent", Articulation::Marcato}};
        for (const auto& mark : notations.children) {
            if (mark.name == "tied") continue;  // the sign; <tie> says how it sounds
            if (mark.name != "articulations") {
                countUnread(mark.name, n.bar);
                continue;
            }
            for (const auto& a : mark.children) {
                const auto it = known.find(a.name);
                if (it == known.end()) countUnread(a.name, n.bar);
                else n.articulation = it->second;
            }
        }
    }

    void checkSpelling(char step, int alter, int bar) {
        const int sounding = ((letterPitchClass(step) + alter) % 12 + 12) % 12;
        for (char letter = 'A'; letter <= 'G'; ++letter) {
            const int expected = signatureAlter(letter, fifths_);
            if ((letterPitchClass(letter) + expected + 12) % 12 != sounding) continue;
            if (letter != step) ++spelling_[{bar + 1, noteName(step, alter) + " instead of " + noteName(letter, expected)}];
            return;
        }
    }

    // Notes joined by ties become one note with the length of all.
    void joinTies(Track& t) {
        std::stable_sort(written_.begin(), written_.end(), [](const WrittenNote& a, const WrittenNote& b) { return a.start < b.start; });
        struct Open {
            std::size_t note;
            std::string voice;
            int bar;
        };
        std::multimap<int, Open> open;  // pitch -> a note whose tie waits for its next note
        std::vector<Tick> attacks;      // MG-2319: per note of t, applied once the ties are joined (they meet at written places)
        const auto broken = [&](int bar, int pitch, const std::string& what) { find(out_.notation, "broken_tie", bar + 1, "the tie of " + pitchName(pitch, fifths_ < 0) + " " + what); };
        for (const auto& w : written_) {
            auto found = open.end();
            if (w.tieStop) {
                const auto range = open.equal_range(w.pitch);
                for (auto it = range.first; it != range.second; ++it) {  // the note of the same voice first
                    if (t.notes[it->second.note].end() != w.start) continue;
                    if (found == open.end() || (found->second.voice != w.voice && it->second.voice == w.voice)) found = it;
                }
            }
            if (found != open.end()) {
                t.notes[found->second.note].duration += w.length;
                if (w.tieStart) found->second.bar = w.bar;
                else open.erase(found);
                continue;
            }
            if (w.tieStop) broken(w.bar, w.pitch, "has no note before it");
            Note n;
            n.start = w.start;
            n.duration = w.length;
            n.pitch = w.pitch;
            n.velocity = velocityAt(w.start);
            n.articulation = w.articulation;
            if (n.articulation == Articulation::Normal && (w.voice.empty() || w.voice == "1") && legatoAt(w.start)) n.articulation = Articulation::Legato;
            t.notes.push_back(n);
            attacks.push_back(w.attack);
            if (w.tieStart) open.emplace(w.pitch, Open{t.notes.size() - 1, w.voice, w.bar});
        }
        for (const auto& [pitch, o] : open) broken(o.bar, pitch, "does not reach a note of the same pitch");
        for (std::size_t i = 0; i < t.notes.size(); ++i) t.notes[i].start = std::max<Tick>(0, t.notes[i].start + attacks[i]);
    }
    bool legatoAt(Tick tick) const {  // MG-2991: inside a "legato" ... "ord." run of this part
        const auto after = legato_.upper_bound(tick);
        return after != legato_.begin() && std::prev(after)->second;
    }
    int velocityAt(Tick tick) const {
        const auto after = dynamics_.upper_bound(tick);
        return after == dynamics_.begin() ? 80 : std::prev(after)->second;
    }

    ScoreImport out_;
    std::vector<Tick> barStarts_;  // of every bar, and the end of the last one
    std::map<std::string, PartHead> heads_;
    std::map<Tick, double> tempi_;
    std::set<int> keyRead_;  // bars whose key is known
    int nextChannel_ = 0;
    // The part that is read now.
    int part_ = 0;
    std::string partName_;
    int divisions_ = 1, fifths_ = 0, transpose_ = 0;
    bool percussion_ = false;
    std::vector<WrittenNote> written_;
    std::map<Tick, int> dynamics_;                         // tick -> velocity
    std::map<Tick, bool> legato_;                          // MG-2991: tick -> a legato run starts (true) or ends ("ord.", false)
    std::map<std::string, std::pair<int, int>> unread_;    // marking -> how many, first bar
    std::map<std::pair<int, std::string>, int> spelling_;  // bar and spelling -> how many notes
};

}  // namespace

std::string ScoreFinding::text() const {
    std::string where = bar > 0 ? "bar " + std::to_string(bar) : std::string();
    if (part > 0) where += (where.empty() ? "part " : ", part ") + std::to_string(part) + (partName.empty() ? "" : " \"" + partName + "\"");
    return where.empty() ? detail : where + ": " + detail;
}

Json ScoreFinding::toJson() const {
    Json j = Json::object();
    j["kind"] = kind;
    j["part"] = part > 0 ? Json(part) : Json();
    j["part_name"] = partName;
    j["bar"] = bar > 0 ? Json(bar) : Json();
    j["detail"] = detail;
    return j;
}

Json scoreFindingsJson(const std::vector<ScoreFinding>& findings) {
    Json list = Json::array();
    for (const auto& f : findings) list.push(f.toJson());
    return list;
}

Result<ScoreImport> readMusicXml(const std::string& xml) {
    if (xml.rfind("PK\x03\x04", 0) == 0) return Result<ScoreImport>::fail("musicxml.compressed", "this is a compressed score (.mxl), which is not read; save it as .musicxml in the notation program");
    if (xml.rfind("\xFF\xFE", 0) == 0 || xml.rfind("\xFE\xFF", 0) == 0 || xml.rfind(std::string("<\0", 2), 0) == 0 || xml.rfind(std::string("\0<", 2), 0) == 0)
        return Result<ScoreImport>::fail("musicxml.encoding", "this score is in UTF-16; only UTF-8 scores are read");
    auto root = XmlReader(xml).document();
    if (!root.ok()) return root.error();
    return ScoreReader().read(root.value());
}

bool isScorePath(const std::string& path) {
    std::string ending = pathToUtf8(pathFromUtf8(path).extension());
    for (char& ch : ending) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    return ending == ".musicxml" || ending == ".xml" || ending == ".mxl";
}

Result<Composition> loadScoreFile(const std::string& path, std::ostream& notes) {
    auto bytes = midi::readFileBytes(path);
    if (!bytes) return bytes.error();
    auto score = readMusicXml(std::string(bytes.value().begin(), bytes.value().end()));
    if (!score) return score.error();
    const auto& left = score.value().notRead;
    constexpr std::size_t kShown = 20;
    for (std::size_t i = 0; i < left.size() && i < kShown; ++i) notes << "score_not_read: " << left[i].text() << "\n";
    if (left.size() > kShown) notes << "score_not_read: " << left.size() - kShown << " more\n";
    return std::move(score.value().song);
}

double ScoreLossReport::f1() const { return notes + kept + other == 0 ? 1.0 : 2.0 * kept / (notes + kept + other); }

Json ScoreLossReport::toJson() const {
    Json j = Json::object();
    j["notes"] = notes;
    j["kept"] = kept;
    j["other"] = other;
    j["f1"] = f1();
    j["losses"] = scoreFindingsJson(losses);
    return j;
}

Result<ScoreLossReport> musicXmlLosses(const Composition& song, const std::string& score) {
    ScoreLossReport r;
    if (std::all_of(song.tracks.begin(), song.tracks.end(), [](const Track& t) { return t.notes.empty(); })) return r;
    auto read = readMusicXml(score);
    if (!read.ok()) return read.error();
    const Composition& back = read.value().song;
    if (back.timeMap.ppq() % song.timeMap.ppq() != 0) return Result<ScoreLossReport>::fail("musicxml.other_song", "the score divides the beat otherwise than the song");
    const Tick scale = back.timeMap.ppq() / song.timeMap.ppq();
    std::size_t part = 0;  // the score has one part per track with notes, in the same order
    for (const auto& t : song.tracks) {
        if (t.notes.empty()) continue;
        const std::vector<Note> written = part < back.tracks.size() ? back.tracks[part].notes : std::vector<Note>{};
        ++part;
        const auto lost = [&](const std::string& kind, Tick tick, const std::string& detail) {
            r.losses.push_back({kind, static_cast<int>(part), t.name.empty() ? roleName(t.role) : t.name, tick < 0 ? 0 : song.timeMap.tickToBar(tick).bar + 1, detail});
        };
        std::multimap<std::pair<int, Tick>, const Note*> left;  // pitch and start -> a note of the score
        for (const auto& n : written) left.emplace(std::pair{n.pitch, n.start}, &n);
        int velocities = 0, farthest = 0, articulations = 0, kept = 0;
        const auto compare = [&](const Note& n, const Note& w) {
            velocities += n.velocity != w.velocity ? 1 : 0;
            farthest = std::max(farthest, std::abs(n.velocity - w.velocity));
            articulations += n.articulation != w.articulation ? 1 : 0;
        };
        std::vector<const Note*> changed;
        for (const auto& n : t.notes) {  // first the notes that came back as they were
            const auto range = left.equal_range({n.pitch, n.start * scale});
            const auto it = std::find_if(range.first, range.second, [&](const auto& x) { return x.second->duration == n.duration * scale; });
            if (it == range.second) {
                changed.push_back(&n);
                continue;
            }
            compare(n, *it->second);
            left.erase(it);
            ++kept;
        }
        for (const Note* n : changed) {
            const std::string what = pitchName(n->pitch) + " at tick " + std::to_string(n->start);
            const Tick reach = back.timeMap.ppq() / 8;  // the score writes starts on 1/32 notes
            auto it = left.find({n->pitch, n->start * scale});
            if (it == left.end()) {
                it = left.lower_bound({n->pitch, n->start * scale - reach});
                if (it != left.end() && (it->first.first != n->pitch || it->first.second > n->start * scale + reach)) it = left.end();
            }
            if (it == left.end()) {
                lost("note_missing", n->start, what + " is not in the score");
                continue;
            }
            const Note& w = *it->second;
            if (w.start != n->start * scale) lost("note_start", n->start, what + " starts at tick " + std::to_string(w.start / scale));
            if (w.duration != n->duration * scale)
                lost("note_length", n->start, what + " lasts " + std::to_string(w.duration / scale) + " instead of " + std::to_string(n->duration) + " ticks");
            compare(*n, w);
            left.erase(it);
        }
        for (const auto& [key, w] : left) lost("note_added", w->start / scale, pitchName(w->pitch) + " at tick " + std::to_string(w->start / scale) + " is not in the song");
        r.notes += static_cast<int>(t.notes.size());
        r.kept += kept;
        r.other += static_cast<int>(written.size()) - kept;
        if (velocities > 0) lost("dynamics", -1, std::to_string(velocities) + " notes have another velocity, at most " + std::to_string(farthest) + " apart");
        if (articulations > 0) lost("articulation", -1, std::to_string(articulations) + " notes have another articulation");
        if (!t.controls.empty()) lost("controllers", -1, std::to_string(t.controls.size()) + " controller events are not in the score");
    }
    for (const auto& f : read.value().notation)
        if (f.kind == "broken_tie") r.losses.push_back(f);
    for (const auto& tempo : song.timeMap.tempos()) {
        const double written = back.timeMap.bpmAt(tempo.tick * scale);
        if (std::abs(written - tempo.bpm()) <= 0.01) continue;
        char text[96];
        std::snprintf(text, sizeof text, "%.2f BPM is written as %.2f BPM", tempo.bpm(), written);
        r.losses.push_back({"tempo", 0, "", song.timeMap.tickToBar(tempo.tick).bar + 1, text});
    }
    return r;
}

}  // namespace mg::exporter
