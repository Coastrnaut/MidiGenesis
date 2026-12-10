// MG-1110: corpus melody readers to the canonical note list at 480 PPQ (CORPUS sections 5-6, research R9/R10):
//   a plain note list ("pitch onset duration" per line, ticks at 480 PPQ; '#' comments and blank lines ignored);
//   MusicXML (uncompressed): part 1, voice 1, the highest chord tone, grace notes dropped, ties merged, rests kept as
//     gaps; work, identification, credit, harmony and lyric elements are never read;
//   MIDI: the first track with notes off channel 10 (format 0: the lowest such channel), its top voice at each onset;
//     a note ends at its note-off or the next top-voice onset.
// A small XML tag scanner, no third-party library; mg_core's bounded readSmf for MIDI. See audit.h.
#include "audit.h"

#include "cli.h"

#include "midigenesis/midi/smf.h"

#include <algorithm>
#include <map>
#include <optional>

namespace mgevidence::audit {

namespace {

[[noreturn]] void badInput(const std::string& why) {
    throw EvidenceError(kExitValidation, "evidence.validation.input_format", why);
}

std::int64_t rescale(std::int64_t ticks, std::int64_t division) {  // to 480 PPQ, half up
    return (ticks * kPpq * 2 + division) / (division * 2);
}

std::vector<Note> sortedNotes(std::vector<Note> notes) {
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.onset < b.onset; });
    return notes;
}

}  // namespace

std::vector<Note> readNoteListText(std::string_view text) {
    std::vector<Note> notes;
    std::size_t lineNo = 0, i = 0;
    while (i <= text.size()) {
        std::size_t j = text.find('\n', i);
        if (j == std::string_view::npos) j = text.size();
        std::string line(text.substr(i, j - i));
        ++lineNo;
        i = j + 1;
        if (const auto h = line.find('#'); h != std::string::npos) line.erase(h);
        for (auto& c : line)
            if (c == '\t' || c == '\r') c = ' ';
        std::vector<std::string> f;
        for (std::size_t k = 0; k < line.size();) {
            while (k < line.size() && line[k] == ' ') ++k;
            std::size_t e = k;
            while (e < line.size() && line[e] != ' ') ++e;
            if (e > k) f.push_back(line.substr(k, e - k));
            k = e;
        }
        if (f.empty()) continue;
        if (f.size() != 3) badInput("note list line " + std::to_string(lineNo) + ": expected pitch onset duration");
        std::int64_t v[3];
        for (int k = 0; k < 3; ++k) {
            if (f[k].empty() || f[k].size() > 15 || !std::all_of(f[k].begin(), f[k].end(), [](char c) { return c >= '0' && c <= '9'; }))
                badInput("note list line " + std::to_string(lineNo) + ": fields are non-negative integers");
            v[k] = std::stoll(f[k]);
        }
        if (v[0] > 127 || v[2] <= 0) badInput("note list line " + std::to_string(lineNo) + ": pitch 0..127, duration > 0");
        notes.push_back(Note{static_cast<int>(v[0]), v[1], v[2]});
    }
    return sortedNotes(std::move(notes));
}

// ---- MusicXML ----
namespace {

struct Tag {
    std::string name;
    std::map<std::string, std::string> attrs;
    bool end = false, selfClosing = false;
};

struct XmlScanner {
    std::string_view s;
    std::size_t pos = 0;

    static std::string decode(std::string_view t) {
        std::string out;
        for (std::size_t i = 0; i < t.size(); ++i) {
            if (t[i] != '&') {
                out += t[i];
                continue;
            }
            const std::size_t semi = t.find(';', i);
            if (semi == std::string_view::npos) badInput("MusicXML: bad entity");
            const std::string_view e = t.substr(i + 1, semi - i - 1);
            if (e == "lt") out += '<';
            else if (e == "gt") out += '>';
            else if (e == "amp") out += '&';
            else if (e == "quot") out += '"';
            else if (e == "apos") out += '\'';
            else if (!e.empty() && e[0] == '#') out += '?';  // numeric references: text content only, never a number we read
            else badInput("MusicXML: unknown entity");
            i = semi;
        }
        return out;
    }

    // Next tag, or nullopt at the end; text between tags goes to `text`.
    std::optional<Tag> next(std::string& text) {
        text.clear();
        while (pos < s.size()) {
            const std::size_t lt = s.find('<', pos);
            if (lt == std::string_view::npos) {
                text += decode(s.substr(pos));
                pos = s.size();
                return std::nullopt;
            }
            text += decode(s.substr(pos, lt - pos));
            pos = lt;
            if (s.compare(pos, 4, "<!--") == 0) {
                const std::size_t e = s.find("-->", pos + 4);
                if (e == std::string_view::npos) badInput("MusicXML: unclosed comment");
                pos = e + 3;
                continue;
            }
            if (s.compare(pos, 9, "<![CDATA[") == 0) {
                const std::size_t e = s.find("]]>", pos + 9);
                if (e == std::string_view::npos) badInput("MusicXML: unclosed CDATA");
                text += std::string(s.substr(pos + 9, e - pos - 9));
                pos = e + 3;
                continue;
            }
            if (s.compare(pos, 2, "<?") == 0) {
                const std::size_t e = s.find("?>", pos + 2);
                if (e == std::string_view::npos) badInput("MusicXML: unclosed declaration");
                pos = e + 2;
                continue;
            }
            if (s.compare(pos, 2, "<!") == 0) {  // DOCTYPE (an internal subset in brackets is skipped)
                int depth = 0;
                std::size_t k = pos + 2;
                for (; k < s.size(); ++k) {
                    if (s[k] == '[') ++depth;
                    else if (s[k] == ']') --depth;
                    else if (s[k] == '>' && depth <= 0) break;
                }
                if (k >= s.size()) badInput("MusicXML: unclosed DOCTYPE");
                pos = k + 1;
                continue;
            }
            // an element tag; quoted attribute values may hold '>'
            std::size_t k = pos + 1;
            char quote = 0;
            for (; k < s.size(); ++k) {
                if (quote) {
                    if (s[k] == quote) quote = 0;
                } else if (s[k] == '"' || s[k] == '\'') {
                    quote = s[k];
                } else if (s[k] == '>') {
                    break;
                }
            }
            if (k >= s.size()) badInput("MusicXML: unclosed tag");
            std::string_view body = s.substr(pos + 1, k - pos - 1);
            pos = k + 1;
            Tag t;
            if (!body.empty() && body[0] == '/') {
                t.end = true;
                body.remove_prefix(1);
            }
            if (!body.empty() && body.back() == '/') {
                t.selfClosing = true;
                body.remove_suffix(1);
            }
            std::size_t i = 0;
            while (i < body.size() && body[i] != ' ' && body[i] != '\t' && body[i] != '\n' && body[i] != '\r') ++i;
            t.name = std::string(body.substr(0, i));
            while (i < body.size()) {
                while (i < body.size() && (body[i] == ' ' || body[i] == '\t' || body[i] == '\n' || body[i] == '\r')) ++i;
                const std::size_t eq = body.find('=', i);
                if (eq == std::string_view::npos) break;
                std::string key(body.substr(i, eq - i));
                while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) key.pop_back();
                std::size_t v = eq + 1;
                while (v < body.size() && body[v] == ' ') ++v;
                if (v >= body.size() || (body[v] != '"' && body[v] != '\'')) badInput("MusicXML: bad attribute");
                const char q = body[v];
                const std::size_t ve = body.find(q, v + 1);
                if (ve == std::string_view::npos) badInput("MusicXML: bad attribute");
                t.attrs[key] = decode(body.substr(v + 1, ve - v - 1));
                i = ve + 1;
            }
            if (t.name.empty()) badInput("MusicXML: empty tag");
            return t;
        }
        return std::nullopt;
    }
};

std::int64_t toInt(const std::string& t, const char* what) {
    std::string x;
    for (char c : t)
        if (c != ' ' && c != '\n' && c != '\r' && c != '\t') x += c;
    bool neg = !x.empty() && x[0] == '-';
    const std::string digits = neg ? x.substr(1) : x;
    if (digits.empty() || digits.size() > 15 || !std::all_of(digits.begin(), digits.end(), [](char c) { return c >= '0' && c <= '9'; }))
        badInput(std::string("MusicXML: ") + what + " must be an integer");
    const std::int64_t v = std::stoll(digits);
    return neg ? -v : v;
}

}  // namespace

std::vector<Note> readMusicXml(std::string_view xml) {
    XmlScanner sc{xml};
    std::string text;
    std::vector<std::string> stack;
    bool inPart = false, partDone = false;
    std::int64_t divisions = 1, cursor = 0, lastOnset = 0;  // cursor in 480-PPQ ticks
    std::vector<Note> notes;
    // the <note> being read
    struct Cur {
        bool active = false, rest = false, chord = false, grace = false, tieStop = false;
        std::string step;
        std::int64_t alter = 0, octave = 4, duration = 0, voice = 1;
    } cur;
    // forward/backup duration being read
    bool inMove = false, moveBack = false;
    std::int64_t moveDur = 0;
    std::string elemText;
    while (auto t = sc.next(text)) {
        if (!stack.empty()) elemText += text;
        if (partDone) break;
        if (!t->end) {
            if (t->name == "part" && !inPart && !partDone) inPart = true;
            if (!inPart) {
                if (!t->selfClosing) stack.push_back(t->name);
                continue;
            }
            if (t->name == "note") cur = Cur{}, cur.active = true;
            if (cur.active) {
                if (t->name == "rest") cur.rest = true;
                if (t->name == "chord") cur.chord = true;
                if (t->name == "grace") cur.grace = true;
                if (t->name == "tie" && t->attrs["type"] == "stop") cur.tieStop = true;
            }
            if (t->name == "backup" || t->name == "forward") {
                inMove = true;
                moveBack = t->name == "backup";
                moveDur = 0;
            }
            if (!t->selfClosing) stack.push_back(t->name);
            elemText.clear();
            continue;
        }
        // end tag
        if (stack.empty() || stack.back() != t->name) badInput("MusicXML: mismatched end tag </" + t->name + ">");
        stack.pop_back();
        if (!inPart) continue;
        const std::string& name = t->name;
        if (name == "divisions") {
            divisions = toInt(elemText, "divisions");
            if (divisions <= 0) badInput("MusicXML: divisions must be positive");
        } else if (cur.active && name == "step") {
            cur.step = elemText;
            cur.step.erase(std::remove_if(cur.step.begin(), cur.step.end(), [](char c) { return c == ' ' || c == '\n' || c == '\r' || c == '\t'; }), cur.step.end());
        } else if (cur.active && name == "alter") {
            cur.alter = toInt(elemText, "alter");
        } else if (cur.active && name == "octave") {
            cur.octave = toInt(elemText, "octave");
        } else if (cur.active && name == "voice") {
            cur.voice = toInt(elemText, "voice");
        } else if (name == "duration") {
            const std::int64_t d = toInt(elemText, "duration");
            if (d < 0) badInput("MusicXML: duration must not be negative");
            if (inMove) moveDur = d;
            else if (cur.active) cur.duration = d;
        } else if (name == "backup" || name == "forward") {
            const std::int64_t ticks = rescale(moveDur, divisions);
            cursor += moveBack ? -ticks : ticks;
            if (cursor < 0) badInput("MusicXML: backup before the start of the part");
            inMove = false;
        } else if (name == "note" && cur.active) {
            cur.active = false;
            if (cur.grace) continue;  // grace notes are dropped and take no time
            const std::int64_t dur = rescale(cur.duration, divisions);
            const std::int64_t onset = cur.chord ? lastOnset : cursor;
            if (!cur.chord) {
                lastOnset = cursor;
                cursor += dur;
            }
            if (cur.rest || cur.voice != 1 || dur <= 0) continue;
            static const std::map<std::string, int> kStep = {{"C", 0}, {"D", 2}, {"E", 4}, {"F", 5}, {"G", 7}, {"A", 9}, {"B", 11}};
            const auto st = kStep.find(cur.step);
            if (st == kStep.end()) badInput("MusicXML: bad pitch step");
            const std::int64_t pitch = (cur.octave + 1) * 12 + st->second + cur.alter;
            if (pitch < 0 || pitch > 127) badInput("MusicXML: pitch out of range");
            if (cur.chord && !notes.empty() && notes.back().onset == onset) {  // keep the highest chord tone
                if (pitch > notes.back().pitch) notes.back() = Note{static_cast<int>(pitch), onset, dur};
                continue;
            }
            if (cur.tieStop && !notes.empty() && notes.back().pitch == pitch && notes.back().onset + notes.back().dur == onset) {
                notes.back().dur += dur;  // a tied note merges into the note it continues
                continue;
            }
            notes.push_back(Note{static_cast<int>(pitch), onset, dur});
        } else if (name == "part") {
            inPart = false;
            partDone = true;
        }
        elemText.clear();
    }
    if (!partDone && !inPart) badInput("MusicXML: no <part> element");
    return sortedNotes(std::move(notes));
}

std::vector<Note> readMidiSkyline(std::string_view bytes) {
    const std::vector<std::uint8_t> data(bytes.begin(), bytes.end());
    const auto smf = mg::midi::readSmf(data);
    if (!smf.ok()) badInput("MIDI: " + smf.error().message);
    const mg::midi::SmfFile& f = smf.value();
    struct Raw {
        int pitch;
        std::int64_t on, off;
        int channel;
    };
    auto trackNotes = [](const mg::midi::RawTrack& t) {
        std::vector<Raw> out;
        std::map<std::pair<int, int>, std::vector<std::size_t>> open;  // (channel, key) -> open notes, FIFO
        for (const auto& e : t.events) {
            if (e.isMeta() || e.isSysEx() || e.data.size() < 2) continue;
            const int kind = e.kind(), ch = e.channel(), key = e.data[0], vel = e.data[1];
            if (kind == 0x90 && vel > 0) {
                open[{ch, key}].push_back(out.size());
                out.push_back(Raw{key, static_cast<std::int64_t>(e.tick), -1, ch});
            } else if (kind == 0x80 || (kind == 0x90 && vel == 0)) {
                auto& q = open[{ch, key}];
                if (!q.empty()) {
                    out[q.front()].off = static_cast<std::int64_t>(e.tick);
                    q.erase(q.begin());
                }
            }
        }
        out.erase(std::remove_if(out.begin(), out.end(), [](const Raw& r) { return r.off <= r.on; }), out.end());
        return out;
    };
    std::vector<Raw> melody;
    if (f.format == 0) {
        std::vector<Raw> all;
        for (const auto& t : f.tracks)
            for (const auto& r : trackNotes(t)) all.push_back(r);
        int best = -1;
        for (const auto& r : all)
            if (r.channel != 9 && (best < 0 || r.channel < best)) best = r.channel;
        for (const auto& r : all)
            if (r.channel == best) melody.push_back(r);
    } else {
        for (const auto& t : f.tracks) {
            std::vector<Raw> notes;
            for (const auto& r : trackNotes(t))
                if (r.channel != 9) notes.push_back(r);
            if (!notes.empty()) {
                melody = std::move(notes);
                break;
            }
        }
    }
    if (melody.empty()) badInput("MIDI: no melody track (no notes off channel 10)");
    std::map<std::int64_t, Raw> top;  // onset -> highest note
    for (const auto& r : melody) {
        auto it = top.find(r.on);
        if (it == top.end() || r.pitch > it->second.pitch) top[r.on] = r;
    }
    std::vector<Note> notes;
    for (auto it = top.begin(); it != top.end(); ++it) {
        const auto nx = std::next(it);
        const std::int64_t end = nx == top.end() ? it->second.off : std::min(it->second.off, nx->first);
        const std::int64_t on = rescale(it->first, f.division), d = rescale(end, f.division) - on;
        if (d > 0) notes.push_back(Note{it->second.pitch, on, d});
    }
    return sortedNotes(std::move(notes));
}

}  // namespace mgevidence::audit
