// NE5' Q10 case-directory reader and path guards (MG-1149 T006, T007). A required file that is absent or a line that
// does not parse is a record defect reported by the record or sidecar check, never a refusal; unreadable named inputs,
// forbidden paths and bounds are refusals.
#include <fstream>
#include <sstream>

#include "../fileformat/sha256.h"
#include "../metric_family/json.h"
#include "q10.h"

namespace ne5::q10 {

namespace {

using oracle::JValue;

std::string str(const JValue& o, const std::string& k) {
    if (o.kind != JValue::Kind::Object || !o.has(k) || o[k].kind != JValue::Kind::String) return "";
    return o[k].s();
}
std::int64_t num(const JValue& o, const std::string& k, std::int64_t d = 0) {
    if (o.kind != JValue::Kind::Object || !o.has(k) || o[k].kind != JValue::Kind::Number) return d;
    return o[k].i();
}
bool flag(const JValue& o, const std::string& k) {
    return o.kind == JValue::Kind::Object && o.has(k) && o[k].kind == JValue::Kind::Bool && o[k].b;
}
std::vector<std::string> strings(const JValue& o, const std::string& k) {
    std::vector<std::string> v;
    if (o.kind != JValue::Kind::Object || !o.has(k) || o[k].kind != JValue::Kind::Array) return v;
    for (const JValue& e : o[k].arr)
        if (e.kind == JValue::Kind::String) v.push_back(e.s());
    return v;
}
// [role, on, off, pitch, vel]
bool toNote(const JValue& a, Note& n) {
    if (a.kind != JValue::Kind::Array || a.size() != 5 || a[0].kind != JValue::Kind::String) return false;
    for (std::size_t i = 1; i < 5; ++i)
        if (a[i].kind != JValue::Kind::Number) return false;
    n = Note{a[0].s(), a[1].i(), a[2].i(), static_cast<int>(a[3].i()), static_cast<int>(a[4].i())};
    return true;
}
std::vector<Note> notes(const JValue& o, const std::string& k) {
    std::vector<Note> v;
    if (o.kind != JValue::Kind::Object || !o.has(k) || o[k].kind != JValue::Kind::Array) return v;
    for (const JValue& e : o[k].arr) {
        Note n;
        if (toNote(e, n)) v.push_back(n);
    }
    return v;
}

// Reads a file into `text` and records its sha256; false when absent or unreadable.
bool load(Case& c, const std::string& rel, std::string& text) {
    bool ok = false;
    text = readFileOrEmpty(c.dir / rel, ok);
    if (ok) c.inputs[rel] = oracle::sha256Hex(text);
    return ok;
}

// JSON Lines: one object per non-empty line; returns the parsed objects and counts the lines that do not parse.
std::vector<JValue> lines(const std::string& text, int& bad) {
    std::vector<JValue> out;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.find_first_not_of(" \t") == std::string::npos) continue;
        try {
            JValue v = oracle::parseJson(line);
            if (v.kind != JValue::Kind::Object) {
                ++bad;
                continue;
            }
            out.push_back(std::move(v));
        } catch (const std::exception&) {
            ++bad;
        }
    }
    return out;
}

// The track of a window, from MG-1134's key `<role>@<bars>`; a second window with the very same key is `<role>-2`.
std::string windowRole(const std::string& key, std::map<std::string, int>& seen) {
    const std::size_t at = key.find('@');
    if (at == std::string::npos) return "";
    const int n = ++seen[key];
    return key.substr(0, at) + (n > 1 ? "-" + std::to_string(n) : "");
}

}  // namespace

std::string readFileOrEmpty(const fs::path& p, bool& ok) {
    ok = false;
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return "";
    std::ifstream in(p, std::ios::binary);
    if (!in) return "";
    std::string s((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    ok = !in.bad();
    return s;
}

void checkForbidden(const std::string& path) {
    for (const fs::path& part : fs::path(path).lexically_normal()) {
        const std::string c = part.generic_string();
        if (c == "MidiGenesis-out" || c == "r6-holdout")
            throw Q10Refusal("ne5.path.forbidden", "path has a protected component " + c + ": " + path);
    }
}

Tuple toTuple(const Song& s, const Note& n, bool& mapped) {
    auto it = s.roles.find(n.role);
    mapped = it != s.roles.end();
    if (!mapped) return Tuple{n.role, -1, "", n.on, n.off, n.pitch, n.vel};
    return Tuple{n.role, it->second.channel, it->second.track, n.on, n.off, n.pitch, n.vel};
}

Case readCase(const fs::path& dir) {
    Case c;
    c.dir = dir;
    std::string text;
    if (!load(c, "song.json", text)) throw Q10Refusal("ne5.input.unreadable", "song.json in " + dir.generic_string());
    JValue sj;
    try {
        sj = oracle::parseJson(text);
    } catch (const std::exception& e) {
        throw Q10Refusal("ne5.input.unreadable", std::string("song.json does not parse: ") + e.what());
    }
    Song& s = c.song;
    s.id = str(sj, "song_id");
    s.arm = str(sj, "arm");
    s.division = static_cast<int>(num(sj, "division", 480));
    s.endTick = num(sj, "end_tick");
    s.tickRounding = std::max<std::int64_t>(1, num(sj, "tick_rounding", 1));
    if (s.id.empty() || (s.arm != "GEN" && s.arm != "P+"))
        throw Q10Refusal("ne5.input.unreadable", "song.json lacks song_id or arm GEN|P+");
    std::map<std::string, int> keys;
    if (sj.has("windows") && sj["windows"].kind == JValue::Kind::Array)
        for (const JValue& w : sj["windows"].arr)
            s.windows.push_back(Window{static_cast<int>(num(w, "window")), num(w, "start_tick"), num(w, "end_tick"),
                                       str(w, "route").empty() ? "provider" : str(w, "route"), windowRole(str(w, "key"), keys)});
    if (sj.has("roles") && sj["roles"].kind == JValue::Kind::Object)
        for (const auto& [role, o] : sj["roles"].obj) s.roles[role] = RoleOut{str(o, "track"), static_cast<int>(num(o, "channel"))};
    if (static_cast<int>(s.windows.size()) > kMaxWindows)
        throw Q10Refusal("ne5.bounds", "more than 64 windows in " + s.id);

    if (load(c, "run.json", text)) {
        try {
            JValue r = oracle::parseJson(text);
            c.run = Run{str(r, "run_label"), str(r, "binary_identity"), str(r, "actual_run_label"),
                        str(r, "actual_binary_identity"), strings(r, "events")};
            c.runPresent = true;
        } catch (const std::exception&) {
            c.runPresent = false;
        }
    }
    if ((c.answersPresent = load(c, "answers.jsonl", text)))
        for (const JValue& a : lines(text, c.answersUnparseable))
            c.answers.push_back(Answer{static_cast<int>(num(a, "window")), str(a, "request_id"), str(a, "bytes_file"),
                                       str(a, "response_sha256"), str(a, "answer_source"),
                                       static_cast<int>(num(a, "attempt")), flag(a, "accepted"),
                                       static_cast<int>(num(a, "from_check"))});
    if ((c.wirePresent = load(c, "wire.jsonl", text)))
        for (const JValue& w : lines(text, c.wireUnparseable))
            c.wires.push_back(Wire{str(w, "request_id"), str(w, "response_sha256"), static_cast<int>(num(w, "window")),
                                   flag(w, "success")});
    int ignored = 0;
    if (load(c, "receipts.jsonl", text))
        for (const JValue& r : lines(text, ignored))
            c.receipts.push_back(Receipt{str(r, "result_id"), str(r, "tool"), str(r, "song_id"), str(r, "arm"),
                                         str(r, "draft_state"), flag(r, "delivered_before_answer"), notes(r, "notes"),
                                         static_cast<int>(num(r, "window"))});
    if (load(c, "native.jsonl", text))
        for (const JValue& r : lines(text, ignored))
            c.natives.push_back(Native{str(r, "kind"), flag(r, "announced"), notes(r, "notes")});
    if (load(c, "snapshot.jsonl", text))
        for (const JValue& r : lines(text, ignored)) {
            Note n;
            if (r.has("note") && toNote(r["note"], n)) c.natives.push_back(Native{"skeleton", false, {n}});
        }
    if (load(c, "supersede.jsonl", text))
        for (const JValue& r : lines(text, ignored))
            c.supersedes.push_back(Supersede{str(r, "note_id"), str(r, "superseded_by"), flag(r, "deleted")});
    if (load(c, "merged.jsonl", text))
        for (const JValue& r : lines(text, ignored)) {
            Note n;
            if (r.has("note") && toNote(r["note"], n)) c.merged.push_back(Merged{n, strings(r, "transforms")});
        }
    if ((c.sidecarPresent = load(c, "sidecar.jsonl", text)))
        for (const JValue& r : lines(text, c.sidecarUnparseable)) {
            SideRecord sr{str(r, "note_id"), str(r, "origin"), str(r, "cause_ref"), str(r, "parent_note_id"),
                          str(r, "state"), str(r, "binary_identity"), str(r, "run_label"), strings(r, "transform_chain"),
                          static_cast<int>(num(r, "multiplicity_index")), Tuple{}};
            if (r.has("tuple") && r["tuple"].kind == JValue::Kind::Array && r["tuple"].size() == 7) {
                const JValue& t = r["tuple"];
                sr.tuple = Tuple{t[0].kind == JValue::Kind::String ? t[0].s() : "", static_cast<int>(t[1].i()),
                                 t[2].kind == JValue::Kind::String ? t[2].s() : "", t[3].i(), t[4].i(),
                                 static_cast<int>(t[5].i()), static_cast<int>(t[6].i())};
            }
            c.sidecar.push_back(sr);
        }
    c.smfPresent = load(c, "song.mid", c.smfBytes);
    for (const Answer& a : c.answers) {
        if (a.bytesFile.empty() || c.answerBytes.count(a.bytesFile)) continue;
        std::string bytes;
        const bool ok = load(c, a.bytesFile, bytes);
        c.answerBytes[a.bytesFile] = {ok, bytes};
    }
    return c;
}

}  // namespace ne5::q10
