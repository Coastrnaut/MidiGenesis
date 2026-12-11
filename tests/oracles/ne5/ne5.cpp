// Independent NE5' endpoint (MG-1148): identity, song input, canonical note multiset, failures and reports.
// Standard C++20 only; see ne5.h and PROTOCOL.md for the independence rule.
#include "ne5.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "../fileformat/sha256.h"
#include "../fileformat/smf.h"
#include "../fileformat/tuples.h"
#include "../metric_family/json.h"

namespace fs = std::filesystem;

namespace ne5 {

namespace {

std::optional<std::string> readBytes(const fs::path& p) {
    std::error_code ec;
    if (!fs::is_regular_file(p, ec)) return std::nullopt;
    std::ifstream in(p, std::ios::binary);
    if (!in) return std::nullopt;
    std::string s((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (in.bad()) return std::nullopt;
    return s;
}

// One field of a failure: a string or an integer (compared numerically).
struct Field {
    std::string name;
    bool isNum = false;
    std::int64_t n = 0;
    std::string s;
    bool operator<(const Field& o) const {
        if (isNum && o.isNum) return n < o.n;
        if (isNum != o.isNum) return isNum;
        return s < o.s;
    }
    bool operator==(const Field& o) const { return isNum == o.isNum && n == o.n && s == o.s && name == o.name; }
};

struct Failure {
    std::string code;
    std::vector<Field> fields;
    bool operator<(const Failure& o) const {
        if (code != o.code) return code < o.code;
        return std::lexicographical_compare(fields.begin(), fields.end(), o.fields.begin(), o.fields.end());
    }
    bool operator==(const Failure& o) const { return code == o.code && fields == o.fields; }
};

Field str(const std::string& name, const std::string& v) { return Field{name, false, 0, v}; }
Field num(const std::string& name, std::int64_t v) { return Field{name, true, v, {}}; }

std::string jsonString(const std::string& s) {
    static const char* hex = "0123456789abcdef";
    std::string o = "\"";
    for (unsigned char c : s) {
        switch (c) {
            case '"': o += "\\\""; break;
            case '\\': o += "\\\\"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\t': o += "\\t"; break;
            default:
                if (c < 0x20) {
                    o += "\\u00";
                    o += hex[c >> 4];
                    o += hex[c & 0xF];
                } else {
                    o += static_cast<char>(c);
                }
        }
    }
    return o + "\"";
}

// (role, channel, track, on, off, pitch, velocity); std::string compares byte-wise (unsigned char traits).
using Canon = std::tuple<std::string, int, std::string, std::int64_t, std::int64_t, int, int>;

struct Window {
    std::string id;
    std::int64_t start = 0;
    std::int64_t end = 0;
};

bool validSongId(const std::string& id) {
    if (id.empty() || id.size() > 64) return false;
    return std::all_of(id.begin(), id.end(), [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
    });
}

bool isInt(const oracle::JValue& v) { return v.kind == oracle::JValue::Kind::Number && v.isInt; }

// Track label: the first FF 03 text, or "#<MTrk index>" for a track without one.
std::string trackLabel(const std::vector<oracle::Event>& events, std::size_t index, bool& named) {
    for (const oracle::Event& e : events)
        if (e.kind == oracle::EvKind::Meta && e.type == 3) {
            named = true;
            return e.data;
        }
    named = false;
    return "#" + std::to_string(index);
}

void writeFile(const fs::path& p, const std::string& text) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    if (!out) throw std::runtime_error("cannot write " + p.generic_string());
}

}  // namespace

void checkPath(const std::string& path, const char* what) {
    for (const fs::path& part : fs::path(path).lexically_normal()) {
        const std::string c = part.generic_string();
        if (c == "MidiGenesis-out" || c == "r6-holdout")
            throw Refusal(std::string(what) + " path has a protected component " + c);
    }
}

Identity readIdentity(const std::string& argv0) {
    std::error_code ec;
    fs::path bin = fs::absolute(fs::path(argv0), ec);
    if (ec) throw Refusal("cannot resolve the endpoint binary from argv[0]");
    if (!fs::is_regular_file(bin, ec)) {
        fs::path withExe = bin;
        withExe += ".exe";
        if (!fs::is_regular_file(withExe, ec)) throw Refusal("endpoint binary not found: " + bin.generic_string());
        bin = withExe;
    }
    auto binBytes = readBytes(bin);
    if (!binBytes) throw Refusal("cannot read the endpoint binary");
    auto srcBytes = readBytes(bin.parent_path() / "mg_oracle_ne5.sources");
    if (!srcBytes) throw Refusal("cannot read mg_oracle_ne5.sources beside the endpoint binary");
    Identity id;
    id.binarySha256 = oracle::sha256Hex(*binBytes);
    id.sourcesSha256 = oracle::sha256Hex(*srcBytes);
    id.endpointHash = oracle::sha256Hex("ne5-endpoint-v1\n" + id.binarySha256 + "\n" + id.sourcesSha256 + "\n");
    return id;
}

int runSong(const std::string& songPath, const std::string& outDir, const Identity& id) {
    checkPath(songPath, "song");
    checkPath(outDir, "output");
    auto songBytes = readBytes(fs::path(songPath));
    if (!songBytes) throw Refusal("cannot read song file " + fs::path(songPath).filename().generic_string());
    oracle::JValue song;
    try {
        song = oracle::parseJson(*songBytes);
    } catch (const std::exception& e) {
        throw Refusal(std::string("song file is not JSON: ") + e.what());
    }
    if (song.kind != oracle::JValue::Kind::Object || !song.has("song_id") ||
        song["song_id"].kind != oracle::JValue::Kind::String || !validSongId(song["song_id"].s()))
        throw Refusal("song_id missing or not 1-64 characters of [A-Za-z0-9_-]");
    const std::string songId = song["song_id"].s();

    std::set<Failure> failures;
    auto missingRecord = [&](const std::string& field) { failures.insert({"missing_record", {str("field", field)}}); };

    if (!song.has("schema") || song["schema"].kind != oracle::JValue::Kind::String ||
        song["schema"].s() != "ne5-song-v1")
        missingRecord("schema");
    if (!song.has("smf") || song["smf"].kind != oracle::JValue::Kind::String || song["smf"].s().empty())
        throw Refusal("song input names no smf file");
    const fs::path smfPath = (fs::path(songPath).parent_path() / fs::path(song["smf"].s())).lexically_normal();
    checkPath(smfPath.generic_string(), "smf");

    std::optional<std::int64_t> songDivision;
    if (song.has("division") && isInt(song["division"])) songDivision = song["division"].i();
    else missingRecord("division");

    std::optional<std::vector<Window>> windows;
    if (song.has("windows") && song["windows"].kind == oracle::JValue::Kind::Array && song["windows"].size() > 0) {
        std::vector<Window> ws;
        bool ok = true;
        for (std::size_t k = 0; k < song["windows"].size() && ok; ++k) {
            const oracle::JValue& w = song["windows"][k];
            if (w.kind != oracle::JValue::Kind::Object || !w.has("id") || w["id"].kind != oracle::JValue::Kind::String ||
                !w.has("start_tick") || !isInt(w["start_tick"]) || !w.has("end_tick") || !isInt(w["end_tick"])) {
                ok = false;
                break;
            }
            Window win{w["id"].s(), w["start_tick"].i(), w["end_tick"].i()};
            if (win.start < 0 || win.start >= win.end) ok = false;
            ws.push_back(win);
        }
        if (ok) windows = ws;
    }
    if (!windows) missingRecord("windows");

    std::optional<std::map<std::string, std::string>> roleMap;
    if (song.has("role_map") && song["role_map"].kind == oracle::JValue::Kind::Object) {
        std::map<std::string, std::string> rm;
        bool ok = true;
        for (const auto& [name, role] : song["role_map"].obj) {
            if (role.kind != oracle::JValue::Kind::String || role.s().empty()) ok = false;
            else rm[name] = role.s();
        }
        if (ok) roleMap = rm;
    }
    if (!roleMap) missingRecord("role_map");

    const fs::path tsvPath = fs::path(outDir) / (songId + ".multiset.tsv");
    const fs::path jsonPath = fs::path(outDir) / (songId + ".ne5.json");
    std::error_code ec;
    if (fs::exists(tsvPath, ec) || fs::exists(jsonPath, ec)) throw Refusal("report file already exists for " + songId);
    auto smfBytes = readBytes(smfPath);
    if (!smfBytes) throw Refusal("cannot read smf file " + smfPath.filename().generic_string());

    const std::string songSha = oracle::sha256Hex(*songBytes);
    const std::string smfSha = oracle::sha256Hex(*smfBytes);

    bool refused = false;
    std::optional<int> smfDivision;
    std::map<Canon, std::int64_t> multiset;
    std::int64_t events = 0;
    std::vector<std::string> ignored;
    try {
        const oracle::SmfFile f = oracle::parseSmf(*smfBytes);
        smfDivision = f.division;
        if (songDivision && *songDivision != f.division)
            failures.insert({"division_mismatch", {num("song_division", *songDivision), num("smf_division", f.division)}});
        std::map<std::string, std::vector<std::size_t>> noteTracksByName;
        for (std::size_t t = 0; t < f.tracks.size(); ++t) {
            const auto& ev = f.tracks[t];
            bool named = false;
            const std::string label = trackLabel(ev, t, named);
            const bool hasNotes = std::any_of(ev.begin(), ev.end(), [](const oracle::Event& e) {
                return e.kind == oracle::EvKind::NoteOn || e.kind == oracle::EvKind::NoteOff;
            });
            if (!hasNotes) {
                if (!roleMap || !named || roleMap->count(label) == 0) ignored.push_back(label);
                continue;
            }
            if (!named)
                failures.insert({"track_id_ambiguous", {str("reason", "missing"), str("tracks", label)}});
            else
                noteTracksByName[label].push_back(t);
            std::string role = "unmapped";
            if (roleMap) {
                auto it = named ? roleMap->find(label) : roleMap->end();
                if (it != roleMap->end()) role = it->second;
                else failures.insert({"unmapped_role", {str("track", label)}});
            }
            const oracle::PairReport pr = oracle::pairNotes(ev, static_cast<int>(t));
            for (const oracle::Flag& fl : pr.flags)
                failures.insert({fl.name, {str("track", label), num("tick", fl.tick), num("channel", fl.ch),
                                           num("key", fl.key)}});
            for (const oracle::PairedNote& n : pr.notes) {
                if (n.closedAtEnd) continue;  // reported as unclosed_note, never kept as a closed note
                ++multiset[Canon{role, n.ch, label, n.on, n.off, n.key, n.vel}];
                ++events;
            }
        }
        for (const auto& [name, idx] : noteTracksByName)
            if (idx.size() > 1) {
                std::string list;
                for (std::size_t i : idx) list += (list.empty() ? "" : ",") + std::to_string(i);
                failures.insert({"track_id_ambiguous", {str("reason", "duplicate"), str("tracks", list)}});
            }
        if (roleMap)
            for (const auto& [name, role] : *roleMap)
                if (noteTracksByName.count(name) == 0)
                    failures.insert({"empty_track", {str("track", name), str("role", role)}});
        if (windows)
            for (const Window& w : *windows) {
                bool covered = false;
                for (const auto& entry : multiset) {
                    const std::int64_t on = std::get<3>(entry.first);
                    if (on >= w.start && on < w.end) {
                        covered = true;
                        break;
                    }
                }
                if (!covered) failures.insert({"missing_window", {str("window", w.id)}});
            }
    } catch (const oracle::SmfError& e) {
        refused = true;
        failures.insert({"smf_refused", {str("reason", e.what()), num("offset", e.offset), num("track", e.track),
                                         num("status", e.status)}});
    }
    const bool pass = failures.empty();

    std::error_code mk;
    fs::create_directories(fs::path(outDir), mk);
    if (!refused) {
        std::string tsv = "# ne5-multiset-v1\tendpoint_hash=" + id.endpointHash + "\tsmf_sha256=" + smfSha +
                          "\tsong_sha256=" + songSha + "\n";
        tsv += "role\tchannel\ttrack\ton\toff\tpitch\tvelocity\tcount\n";
        for (const auto& [c, count] : multiset) {
            const auto& [role, ch, track, on, off, pitch, vel] = c;
            tsv += role + "\t" + std::to_string(ch) + "\t" + track + "\t" + std::to_string(on) + "\t" +
                   std::to_string(off) + "\t" + std::to_string(pitch) + "\t" + std::to_string(vel) + "\t" +
                   std::to_string(count) + "\n";
        }
        writeFile(tsvPath, tsv);
    }
    std::string j = "{\n";
    j += "  \"schema\": \"ne5-report-v1\",\n";
    j += "  \"song_id\": " + jsonString(songId) + ",\n";
    j += "  \"endpoint\": {\"binary_sha256\": \"" + id.binarySha256 + "\", \"sources_sha256\": \"" + id.sourcesSha256 +
         "\", \"endpoint_hash\": \"" + id.endpointHash + "\"},\n";
    j += "  \"inputs\": {\"song_sha256\": \"" + songSha + "\", \"smf_sha256\": \"" + smfSha + "\"},\n";
    j += "  \"division\": " + (smfDivision ? std::to_string(*smfDivision) : std::string("null")) + ",\n";
    j += "  \"events\": " + std::to_string(events) + ",\n";
    j += "  \"distinct_events\": " + std::to_string(multiset.size()) + ",\n";
    j += "  \"ignored_tracks\": [";
    for (std::size_t k = 0; k < ignored.size(); ++k) j += (k ? ", " : "") + jsonString(ignored[k]);
    j += "],\n";
    if (failures.empty()) {
        j += "  \"failures\": [],\n";
    } else {
        j += "  \"failures\": [\n";
        std::size_t k = 0;
        for (const Failure& fl : failures) {
            j += "    {\"code\": " + jsonString(fl.code);
            for (const Field& fd : fl.fields)
                j += ", " + jsonString(fd.name) + ": " + (fd.isNum ? std::to_string(fd.n) : jsonString(fd.s));
            j += (++k < failures.size()) ? "},\n" : "}\n";
        }
        j += "  ],\n";
    }
    j += std::string("  \"verdict\": \"") + (pass ? "pass" : "fail") + "\"\n}\n";
    writeFile(jsonPath, j);
    return pass ? 0 : 5;
}

}  // namespace ne5
