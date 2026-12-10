// MG-1090 (Round 8 F22-3) Part A: host-free edit delta check, an independent oracle-family program (standard C++ and the
// oracle JSON reader only; no product code).
//
//   mg_oracle_daw_delta BEFORE AFTER EDIT [--ppq N]
//
// BEFORE and AFTER are MG-1088 schema 2 host reports of the same song. EDIT is `none` or TRACK:INDEX:FIELD:AMOUNT,
// read from the right (FIELD pitch|velocity|start|end, AMOUNT a signed integer in semitones, velocity steps or ticks).
// The expected after notes are computed here from BEFORE and EDIT (never read from the host) and compared with AFTER
// per track as sorted multisets; tempo/meter markers, track names and each track's non-note events must be equal.
// Note INDEX counts the track's notes sorted by (start, pitch, end, velocity, channel). Host quarter notes count as
// tick t only within 1e-6 of t/ppq (MG-1088 rule), else "off grid".
// Output: `edit agree` or `edit DIFFER - <lines joined by "; ">`, then `edit delta: tracks=N notes=M differ=D`.
// Exit 0 agree, 1 difference or unreadable / non-schema-2 input, 2 usage (bad EDIT, unknown track, index out of range,
// result outside 0..127 or end not after start). The program writes nothing.
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <exception>
#include <iostream>
#include <iterator>
#include <map>
#include <stdexcept>
#include <string>
#include <tuple>
#include <vector>

#include "../oracles/metric_family/json.h"

namespace {

using oracle::JValue;

constexpr double kQnTol = 1e-6;
constexpr std::size_t kMaxLines = 20;

struct Usage {
    std::string what;
};

std::string num(double v) {
    char buf[64];
    auto r = std::to_chars(buf, buf + sizeof buf, v);
    std::string s(buf, r.ptr);
    if (s.find_first_of(".en") == std::string::npos) s += ".0";
    return s;
}

std::int64_t toTick(double qn, int ppq, bool& off) {
    const auto t = static_cast<std::int64_t>(std::llround(qn * ppq));
    if (std::fabs(qn - static_cast<double>(t) / ppq) > kQnTol) off = true;
    return t;
}

// Sort key (start, pitch, end, velocity, channel) plus the flag (muted or off grid).
struct Note {
    std::int64_t start = 0, end = 0;
    int pitch = 0, vel = 0, ch = 0;
    bool flag = false;
    auto key() const { return std::tie(start, pitch, end, vel, ch, flag); }
    bool operator<(const Note& o) const { return key() < o.key(); }
    bool operator==(const Note& o) const { return key() == o.key(); }
    std::string text(int ppq) const {
        return "ch " + std::to_string(ch) + " pitch " + std::to_string(pitch) + " vel " + std::to_string(vel) + " start " +
               num(static_cast<double>(start) / ppq) + " end " + num(static_cast<double>(end) / ppq) + (flag ? " flagged" : "");
    }
};

struct Track {
    std::string name;
    std::vector<Note> notes;
    std::vector<std::string> events;  // canonical text, sorted
};

struct Report {
    std::vector<Track> tracks;
    std::vector<std::string> markers;
};

std::string field(const JValue& o, const char* k) {
    if (!o.has(k)) return "-";
    const JValue& v = o[k];
    if (v.kind == JValue::Kind::String) return v.s();
    if (v.kind == JValue::Kind::Number) return num(v.d());
    return v.truthy() ? "true" : "false";
}

Report readReport(const std::string& path, int ppq) {
    const JValue r = oracle::readJsonFile(path);
    if (!r.has("schema_version") || r["schema_version"].i() != 2) throw std::runtime_error("not a schema 2 report: " + path);
    Report out;
    if (r.has("tempo_timesig_markers"))
        for (const JValue& m : r["tempo_timesig_markers"].arr)
            out.markers.push_back("marker qn " + field(m, "qn") + " bpm " + field(m, "bpm") + " " + field(m, "timesig_num") +
                                  "/" + field(m, "timesig_den"));
    for (const JValue& t : r["tracks"].arr) {
        Track tr;
        tr.name = t.has("name") ? t["name"].s() : std::string();
        for (const JValue& it : t["items"].arr) {
            if (!it.has("midi")) continue;
            const JValue& midi = it["midi"];
            if (midi.has("note_list"))
                for (const JValue& x : midi["note_list"].arr) {
                    Note n;
                    bool off = false;
                    n.start = toTick(x["start_qn"].d(), ppq, off);
                    n.end = toTick(x["end_qn"].d(), ppq, off);
                    n.pitch = static_cast<int>(x["pitch"].i());
                    n.vel = static_cast<int>(x["velocity"].i());
                    n.ch = static_cast<int>(x["channel"].i());
                    n.flag = off || (x.has("muted") && x["muted"].truthy());
                    tr.notes.push_back(n);
                }
            if (midi.has("event_list"))
                for (const JValue& e : midi["event_list"].arr) {
                    bool off = false;
                    const auto tick = e.has("qn") ? toTick(e["qn"].d(), ppq, off) : -1;
                    tr.events.push_back(field(e, "kind") + " ch " + field(e, "channel") + " number " + field(e, "number") +
                                        " tick " + std::to_string(tick) + (off ? " off grid" : "") + " value " + field(e, "value"));
                }
        }
        std::sort(tr.notes.begin(), tr.notes.end());
        std::sort(tr.events.begin(), tr.events.end());
        out.tracks.push_back(std::move(tr));
    }
    return out;
}

struct Edit {
    bool none = true;
    std::string track, fieldName;
    std::size_t index = 0;
    long amount = 0;
};

long parseLong(const std::string& s) {
    long v = 0;
    const char* b = s.data();
    if (!s.empty() && s[0] == '+') ++b;
    auto r = std::from_chars(b, s.data() + s.size(), v);
    if (r.ec != std::errc() || r.ptr != s.data() + s.size() || b == s.data() + s.size()) throw Usage{"not an integer: " + s};
    return v;
}

Edit parseEdit(const std::string& s) {
    Edit e;
    if (s == "none") return e;
    const auto c3 = s.rfind(':');
    const auto c2 = c3 == std::string::npos || c3 == 0 ? std::string::npos : s.rfind(':', c3 - 1);
    const auto c1 = c2 == std::string::npos || c2 == 0 ? std::string::npos : s.rfind(':', c2 - 1);
    if (c1 == std::string::npos || c1 == 0) throw Usage{"EDIT must be none or TRACK:INDEX:FIELD:AMOUNT: " + s};
    e.none = false;
    e.track = s.substr(0, c1);
    const long idx = parseLong(s.substr(c1 + 1, c2 - c1 - 1));
    if (idx < 0) throw Usage{"negative note index"};
    e.index = static_cast<std::size_t>(idx);
    e.fieldName = s.substr(c2 + 1, c3 - c2 - 1);
    if (e.fieldName != "pitch" && e.fieldName != "velocity" && e.fieldName != "start" && e.fieldName != "end")
        throw Usage{"FIELD must be pitch, velocity, start or end: " + e.fieldName};
    e.amount = parseLong(s.substr(c3 + 1));
    return e;
}

void multisetDiff(const std::string& tag, const std::vector<Note>& expected, const std::vector<Note>& after, int ppq,
                  std::vector<std::string>& lines) {
    std::size_t i = 0, j = 0;
    while (i < expected.size() || j < after.size()) {
        if (i < expected.size() && j < after.size() && expected[i] == after[j]) {
            ++i;
            ++j;
        } else if (j >= after.size() || (i < expected.size() && expected[i] < after[j])) {
            lines.push_back(tag + ": expected note missing in after: " + expected[i++].text(ppq));
        } else {
            lines.push_back(tag + ": after note not expected: " + after[j++].text(ppq));
        }
    }
}

void textDiff(const std::string& tag, const std::vector<std::string>& a, const std::vector<std::string>& b,
              std::vector<std::string>& lines) {
    std::vector<std::string> onlyA, onlyB;
    std::set_difference(a.begin(), a.end(), b.begin(), b.end(), std::back_inserter(onlyA));
    std::set_difference(b.begin(), b.end(), a.begin(), a.end(), std::back_inserter(onlyB));
    for (const auto& x : onlyA) lines.push_back(tag + " missing in after: " + x);
    for (const auto& x : onlyB) lines.push_back(tag + " not expected in after: " + x);
}

int run(const std::string& beforePath, const std::string& afterPath, const std::string& editText, int ppq) {
    const Edit edit = parseEdit(editText);
    Report before = readReport(beforePath, ppq);
    const Report after = readReport(afterPath, ppq);

    std::string editLine;
    Note edited;
    std::string editedTrack;
    if (!edit.none) {
        auto it = std::find_if(before.tracks.begin(), before.tracks.end(), [&](const Track& t) { return t.name == edit.track; });
        if (it == before.tracks.end()) throw Usage{"unknown track: " + edit.track};
        if (edit.index >= it->notes.size())
            throw Usage{"note index " + std::to_string(edit.index) + " out of range (" + std::to_string(it->notes.size()) + " notes)"};
        Note& n = it->notes[edit.index];
        long oldV = 0, newV = 0;
        if (edit.fieldName == "pitch") { oldV = n.pitch; newV = oldV + edit.amount; n.pitch = static_cast<int>(newV); }
        else if (edit.fieldName == "velocity") { oldV = n.vel; newV = oldV + edit.amount; n.vel = static_cast<int>(newV); }
        else if (edit.fieldName == "start") { oldV = static_cast<long>(n.start); newV = oldV + edit.amount; n.start = newV; }
        else { oldV = static_cast<long>(n.end); newV = oldV + edit.amount; n.end = newV; }
        if (n.pitch < 0 || n.pitch > 127 || n.vel < 0 || n.vel > 127 || n.start < 0 || n.end <= n.start)
            throw Usage{"edit gives an invalid note: " + n.text(ppq)};
        editLine = "expected edit not found: " + edit.track + " note " + std::to_string(edit.index) + " " + edit.fieldName + " " +
                   std::to_string(oldV) + " -> " + std::to_string(newV);
        edited = n;
        editedTrack = edit.track;
        std::sort(it->notes.begin(), it->notes.end());
    }

    std::vector<std::string> lines;
    std::size_t noteCount = 0;
    textDiff("marker", before.markers, after.markers, lines);
    std::vector<std::string> namesB, namesA;
    for (const auto& t : before.tracks) namesB.push_back(t.name);
    for (const auto& t : after.tracks) namesA.push_back(t.name);
    if (namesB != namesA) {
        std::string b, a;
        for (const auto& x : namesB) b += (b.empty() ? "" : ", ") + x;
        for (const auto& x : namesA) a += (a.empty() ? "" : ", ") + x;
        lines.push_back("track names differ: before (" + b + "), after (" + a + ")");
    }
    for (const Track& tb : before.tracks) {
        noteCount += tb.notes.size();
        const auto ta = std::find_if(after.tracks.begin(), after.tracks.end(), [&](const Track& t) { return t.name == tb.name; });
        if (ta == after.tracks.end()) {
            lines.push_back(tb.name + ": track missing in after");
            continue;
        }
        multisetDiff(tb.name, tb.notes, ta->notes, ppq, lines);
        textDiff(tb.name + ": event", tb.events, ta->events, lines);
        if (!edit.none && tb.name == editedTrack && !std::binary_search(ta->notes.begin(), ta->notes.end(), edited))
            lines.push_back(editLine);
    }

    if (lines.empty()) {
        std::cout << "edit agree\n";
    } else {
        std::cout << "edit DIFFER - ";
        for (std::size_t k = 0; k < lines.size() && k < kMaxLines; ++k) std::cout << (k ? "; " : "") << lines[k];
        if (lines.size() > kMaxLines) std::cout << "; ... and " << lines.size() - kMaxLines << " more";
        std::cout << "\n";
    }
    std::cout << "edit delta: tracks=" << before.tracks.size() << " notes=" << noteCount << " differ=" << lines.size() << "\n";
    return lines.empty() ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    int ppq = 480;
    try {
        if (args.size() == 5 && args[3] == "--ppq") {
            ppq = static_cast<int>(parseLong(args[4]));
            if (ppq <= 0) throw Usage{"--ppq must be positive"};
            args.resize(3);
        }
        if (args.size() != 3) throw Usage{""};
        return run(args[0], args[1], args[2], ppq);
    } catch (const Usage& u) {
        if (!u.what.empty()) std::cout << "edit delta: " << u.what << "\n";
        std::cout << "usage: mg_oracle_daw_delta BEFORE AFTER EDIT [--ppq N]   (EDIT: none or TRACK:INDEX:FIELD:AMOUNT)\n";
        return 2;
    } catch (const std::exception& ex) {
        std::cout << "edit delta: cannot check: " << ex.what() << "\n";
        return 1;
    }
}
