// MG-629 process test workspace.album_cli: the album layer through the real midigenesis_ws executable and the SQLite
// workspace store. Converted to C++ by MG-969 (Round 7 HA; was album_cli_check.py); the program is driven as a process
// only, JSON is read with the test-only reader and hashes use the test-only sha256 of tests/harness.
// Checks: create a workspace, save the 4-track fixture album (shuffled order, planned tracks), add the 4 P0 plans as
// tracks (each stores its song branch and the album revision together), sequence (preview changes nothing; apply needs
// the current token and is refused as stale with an old one, exit 7), check the arc (pass, three readings and the
// margin per track), history, round trip after reopening (canonical album bytes unchanged: the album object written
// with sorted keys, "," and ":" separators, raw UTF-8 and Python number spelling, then hashed), export the folder
// (4 .mid, 4 .mgl, manifest.json with matching SHA-256; existing folder refused without --overwrite; a folder inside
// the workspace refused). A document missing a field the old check indexed ends the run with a FAIL line (the old check
// raised). Prints "album_cli_check: OK" on success; exits 1 with "FAIL ..." lines otherwise.
// Usage: mg_core_tests album_cli_check WS_EXE FIXTURE_DIR WORK_DIR
// Assertion map: specs/969-mg-969-convert-cli-checks/evidence/album_cli_check.assertion-map.md
#include "files.h"
#include "json_canon.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace {

using mgh::JsonValue;

int g_fails = 0;

void check(bool cond, const std::string& id, const std::string& what) {
    if (!cond) {
        ++g_fails;
        std::printf("FAIL %s\n", what.c_str());
        std::fflush(stdout);
        (void)id;
    }
}

struct Missing {
    std::string id;
    std::string field;
};

std::string text(const fs::path& p) {
    const std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

fs::path u8path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

struct Out {
    int code = -1;
    std::string out;
    std::string err;
};

Out run(const std::string& exe, std::vector<std::string> args) {
    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = std::move(args);
    spec.timeoutSeconds = 300;
    const auto r = mgh::run(spec);
    return {r.exitCode, r.out, r.err};
}

struct JsonOut {
    int code = -1;
    std::optional<JsonValue> doc;  // nullopt: not JSON (err then holds stdout + stderr)
    std::string err;
};

JsonOut runJson(const std::string& exe, std::vector<std::string> args) {
    args.push_back("--json");
    const Out r = run(exe, std::move(args));
    try {
        return {r.code, mgh::parseJson(r.out), r.err};
    } catch (const mgh::JsonError&) {
        return {r.code, std::nullopt, r.out + r.err};
    }
}

bool truthy(const JsonValue& v) {
    switch (v.kind) {
        case JsonValue::Kind::Null:
            return false;
        case JsonValue::Kind::Bool:
            return v.boolean;
        case JsonValue::Kind::Number:
            try {
                return std::stod(v.text) != 0.0;
            } catch (...) {
                return true;
            }
        case JsonValue::Kind::String:
            return !v.text.empty();
        case JsonValue::Kind::Array:
            return !v.items.empty();
        case JsonValue::Kind::Object:
            return !v.members.empty();
    }
    return false;
}

bool truthy(const std::optional<JsonValue>& v) { return v && truthy(*v); }

// v[key] of the old check: a missing member (or indexing a non-object) ends the run.
const JsonValue& need(const JsonValue& v, const std::string& key, const std::string& id) {
    const JsonValue* m = v.find(key);
    if (!m) {
        throw Missing{id, key};
    }
    return *m;
}

const JsonValue& need(const std::optional<JsonValue>& v, const std::string& key, const std::string& id) {
    if (!v) {
        throw Missing{id, key};
    }
    return need(*v, key, id);
}

bool isString(const JsonValue& v, const std::string& s) { return v.kind == JsonValue::Kind::String && v.text == s; }
bool isTrue(const JsonValue& v) { return v.kind == JsonValue::Kind::Bool && v.boolean; }

double num(const JsonValue& v) {
    if (v.kind != JsonValue::Kind::Number) {
        return std::nan("");
    }
    try {
        return std::stod(v.text);
    } catch (...) {
        return std::nan("");
    }
}

bool numberIs(const JsonValue& v, double want) { return num(v) == want; }

std::string shown(const std::optional<JsonValue>& doc, const std::string& err) {
    return truthy(doc) ? mgh::canonical(*doc) : err;
}

std::vector<std::string> strings(const JsonValue& list, const std::string& member, const std::string& id) {
    std::vector<std::string> out;
    for (const auto& x : list.items) {
        out.push_back(member.empty() ? x.text : need(x, member, id).text);
    }
    return out;
}

std::string pyStrList(const std::vector<std::string>& v) {
    std::string s = "[";
    for (std::size_t k = 0; k < v.size(); ++k) {
        s += (k ? ", '" : "'") + v[k] + "'";
    }
    return s + "]";
}

// ---- json.dumps(v, sort_keys=True, separators=(",", ":"), ensure_ascii=False) of the old check
std::string pyNumber(const std::string& t) {
    if (t.find_first_of(".eE") == std::string::npos) {
        std::string digits = t;
        bool neg = false;
        if (!digits.empty() && digits[0] == '-') {
            neg = true;
            digits.erase(0, 1);
        }
        digits.erase(0, std::min(digits.find_first_not_of('0'), digits.size() - 1));
        return (neg && digits != "0") ? "-" + digits : digits;
    }
    double v = 0;
    std::from_chars(t.data(), t.data() + t.size(), v);
    if (std::isinf(v)) {
        return v > 0 ? "Infinity" : "-Infinity";
    }
    // Shortest round-trip digits, then Python's repr layout (fixed for -4 <= exp < 16, else d.ddde+XX).
    char buf[64];
    const auto r = std::to_chars(buf, buf + sizeof buf, v, std::chars_format::scientific);
    std::string sci(buf, r.ptr);
    bool neg = false;
    if (!sci.empty() && sci[0] == '-') {
        neg = true;
        sci.erase(0, 1);
    }
    const std::size_t e = sci.find('e');
    std::string mant = sci.substr(0, e);
    const int exp = std::atoi(sci.c_str() + e + 1);
    std::string digits;
    for (const char c : mant) {
        if (c != '.') {
            digits.push_back(c);
        }
    }
    std::string out;
    if (exp >= -4 && exp < 16) {
        if (exp < 0) {
            out = "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
        } else if (static_cast<std::size_t>(exp) + 1 >= digits.size()) {
            out = digits + std::string(static_cast<std::size_t>(exp) + 1 - digits.size(), '0') + ".0";
        } else {
            out = digits.substr(0, static_cast<std::size_t>(exp) + 1) + "." +
                  digits.substr(static_cast<std::size_t>(exp) + 1);
        }
    } else {
        out = digits.substr(0, 1);
        if (digits.size() > 1) {
            out += "." + digits.substr(1);
        }
        const int a = exp < 0 ? -exp : exp;
        out += std::string("e") + (exp < 0 ? "-" : "+") + (a < 10 ? "0" : "") + std::to_string(a);
    }
    return neg ? "-" + out : out;
}

void pyString(std::string& out, const std::string& s) {
    static const char* hex = "0123456789abcdef";
    out.push_back('"');
    for (const char ch : s) {
        const unsigned c = static_cast<unsigned char>(ch);
        if (ch == '"' || ch == '\\') {
            out.push_back('\\');
            out.push_back(ch);
        } else if (ch == '\n') {
            out += "\\n";
        } else if (ch == '\r') {
            out += "\\r";
        } else if (ch == '\t') {
            out += "\\t";
        } else if (ch == '\b') {
            out += "\\b";
        } else if (ch == '\f') {
            out += "\\f";
        } else if (c < 0x20) {
            out += "\\u00";
            out.push_back(hex[c >> 4]);
            out.push_back(hex[c & 0xF]);
        } else {
            out.push_back(ch);
        }
    }
    out.push_back('"');
}

std::string pyCanonical(const JsonValue& v) {
    std::string out;
    switch (v.kind) {
        case JsonValue::Kind::Null:
            return "null";
        case JsonValue::Kind::Bool:
            return v.boolean ? "true" : "false";
        case JsonValue::Kind::Number:
            return pyNumber(v.text);
        case JsonValue::Kind::String:
            pyString(out, v.text);
            return out;
        case JsonValue::Kind::Array:
            out = "[";
            for (std::size_t i = 0; i < v.items.size(); ++i) {
                out += (i ? "," : "") + pyCanonical(v.items[i]);
            }
            return out + "]";
        case JsonValue::Kind::Object: {
            out = "{";
            bool first = true;
            for (const auto& [k, m] : v.members) {
                if (!first) {
                    out += ",";
                }
                first = false;
                pyString(out, k);
                out += ":" + pyCanonical(m);
            }
            return out + "}";
        }
    }
    return out;
}

std::vector<std::string> folderNames(const fs::path& dir) {
    std::vector<std::string> names;
    std::error_code ec;
    if (!fs::exists(dir, ec)) {
        return names;
    }
    for (const auto& e : fs::directory_iterator(dir, ec)) {
        names.push_back(text(e.path().filename()));
    }
    std::sort(names.begin(), names.end());
    return names;
}

int body(const std::string& exe, const fs::path& fixtures, const fs::path& work) {
    constexpr const char* kField = "ALB-042";       // a document missing a field the old check indexed
    constexpr const char* kFirstToken = "ALB-043";  // the set reply without its revision token
    constexpr const char* kApplyToken = "ALB-044";  // the apply reply without its revision token
    constexpr const char* kExportFile = "ALB-046";  // an exported file named by the manifest is unreadable
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work, ec);
    const fs::path wsPath = (work / u8path("Lantern \xC3\xA4lbum")).make_preferred();
    const fs::path out = (work / "export").make_preferred();
    const std::string ws = text(wsPath);
    const std::vector<std::string> order4 = {"ignition", "long-watch", "squall-line", "first-light"};

    JsonOut j = runJson(exe, {"create", ws, "--title", "Lantern Hours"});
    check(j.code == 0, "ALB-001", "create: rc=" + std::to_string(j.code) + " " + j.err);

    j = runJson(exe, {"album", "show", ws});
    {
        const JsonValue* album = j.doc ? j.doc->find("album") : nullptr;
        check(j.code == 0 && truthy(j.doc) && (!album || album->kind == JsonValue::Kind::Null), "ALB-002",
              "show on an empty workspace: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    }

    // MG-630: album metrics need an album, like album check.
    j = runJson(exe, {"album", "metrics", ws});
    check(j.code != 0 && truthy(j.doc) && isString(need(need(j.doc, "error", kField), "code", kField), "ws.album.none"),
          "ALB-003", "metrics without an album refused: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));

    const std::string albumJson = text((fixtures / "album.json").make_preferred());
    j = runJson(exe, {"album", "set", ws, "--file", albumJson, "--reason", "bible and planned tracks"});
    check(j.code == 0 && truthy(j.doc) && numberIs(need(need(j.doc, "revision", kField), "number", kField), 1),
          "ALB-004", "set: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    if (g_fails != 0) {
        return 1;
    }
    const std::string firstToken = need(need(j.doc, "revision", kFirstToken), "token", kFirstToken).text;
    std::string token = firstToken;

    // A second set without the base token is refused as stale and stores nothing.
    j = runJson(exe, {"album", "set", ws, "--file", albumJson});
    check(j.code == 7 && truthy(j.doc) && isString(need(need(j.doc, "error", kField), "code", kField), "ws.album.stale"),
          "ALB-005", "set without base: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));

    const std::vector<std::pair<std::string, std::string>> plans = {{"first-light", "04_first_light.mgl"},
                                                                    {"ignition", "01_ignition.mgl"},
                                                                    {"squall-line", "03_squall_line.mgl"},
                                                                    {"long-watch", "02_long_watch.mgl"}};
    for (const auto& [tid, f] : plans) {
        j = runJson(exe, {"album", "add-track", ws, "--mgl", text((fixtures / f).make_preferred()), "--id", tid, "--base",
                          token});
        check(j.code == 0 && truthy(j.doc) && isString(need(j.doc, "branch", kField), "album-" + tid), "ALB-006",
              "add-track " + tid + ": rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
        if (j.code != 0) {
            return 1;
        }
        token = need(need(j.doc, "revision", kField), "token", kField).text;
    }

    // Preview: no change.
    j = runJson(exe, {"album", "sequence", ws});
    {
        std::optional<std::vector<std::string>> order;
        if (truthy(j.doc)) {
            order = strings(need(need(j.doc, "sequence", kField), "order", kField), "", kField);
        }
        check(j.code == 0 && order && *order == order4, "ALB-007", "sequence preview: " + shown(j.doc, j.err));
        check(truthy(j.doc) && isString(need(need(j.doc, "sequence", kField), "method", kField), "exhaustive"),
              "ALB-008", "sequence method");
    }
    j = runJson(exe, {"album", "show", ws});
    check(truthy(j.doc) && isString(need(need(j.doc, "revision", kField), "token", kField), token), "ALB-009",
          "preview stored nothing");

    j = runJson(exe, {"album", "sequence", ws, "--apply", "--base", firstToken});
    check(j.code == 7 && truthy(j.doc) && isString(need(need(j.doc, "error", kField), "code", kField), "ws.album.stale"),
          "ALB-010", "stale apply refused: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    j = runJson(exe, {"album", "sequence", ws, "--apply", "--base", token});
    check(j.code == 0 && truthy(j.doc) && numberIs(need(need(j.doc, "revision", kField), "number", kField), 6),
          "ALB-011", "apply: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    token = need(need(j.doc, "revision", kApplyToken), "token", kApplyToken).text;

    j = runJson(exe, {"album", "check", ws});
    check(j.code == 0 && truthy(j.doc) && isTrue(need(need(j.doc, "arc", kField), "pass", kField)), "ALB-012",
          "check passes: " + shown(j.doc, j.err));
    if (truthy(j.doc)) {
        const JsonValue& arc = need(j.doc, "arc", kField);
        check(isString(need(arc, "template", kField), "classic-v1") &&
                  std::fabs(num(need(arc, "margin", kField)) - 0.05) < 1e-9,
              "ALB-013", "template and margin reported");
        check(strings(need(arc, "tracks", kField), "track", kField) == order4, "ALB-014", "check order");
        for (const auto& t : need(arc, "tracks", kField).items) {
            const bool readings = isString(need(t, "source", kField), "measured") && t.find("plan_energy") &&
                                  t.find("notes_per_second") && t.find("mean_velocity") && t.find("energy");
            check(readings, "ALB-015", "readings of " + need(t, "track", kField).text);
        }
        check(need(arc, "rules", kField).items.size() == 8, "ALB-016", "8 rules");
    }
    check(truthy(j.doc) && !j.doc->find("motif_rule"), "ALB-MR1", "without --motifs the check shows no motif rule");
    j = runJson(exe, {"album", "check", ws, "--motifs"});
    check(j.code == 0 && truthy(j.doc) && isString(need(need(j.doc, "motif_rule", kField), "outcome", kField), "pass") &&
              strings(need(need(j.doc, "motif_rule", kField), "tracks", kField), "track", kField) == order4,
          "ALB-MR2", "--motifs shows the motif rule per song: " + shown(j.doc, j.err));

    j = runJson(exe, {"album", "history", ws});
    {
        bool ok = j.code == 0 && truthy(j.doc);
        if (ok) {
            const JsonValue& revs = need(j.doc, "revisions", kField);
            ok = revs.items.size() == 6 && isString(need(revs.items.back(), "token", kField), token);
        }
        check(ok, "ALB-017", "history: " + shown(j.doc, j.err));
    }

    // Round trip: canonical bytes of the stored album equal those computed again after reopening.
    const JsonOut j1 = runJson(exe, {"album", "show", ws});
    const JsonOut j2 = runJson(exe, {"album", "show", ws});
    check(truthy(j1.doc) && truthy(j2.doc) &&
              !mgh::firstDifference(need(j1.doc, "album", kField), need(j2.doc, "album", kField)).has_value() &&
              !mgh::firstDifference(need(need(j1.doc, "revision", kField), "hash", kField),
                                    need(need(j2.doc, "revision", kField), "hash", kField))
                   .has_value(),
          "ALB-018", "stable after reopen");
    if (truthy(j1.doc)) {
        const std::string canon = pyCanonical(need(j1.doc, "album", kField));
        check(isString(need(need(j1.doc, "revision", kField), "hash", kField), mgh::sha256Hex(canon)), "ALB-019",
              "hash = SHA-256 of canonical album bytes");
        check(strings(need(need(j1.doc, "album", kField), "tracks", kField), "slot", kField) ==
                  std::vector<std::string>{"opener", "down", "up", "closer"},
              "ALB-020", "slots by position");
    }

    // Export.
    j = runJson(exe, {"album", "export", ws, "--out", text(wsPath / "inside")});
    check(j.code == 7 && truthy(j.doc) &&
              isString(need(need(j.doc, "error", kField), "code", kField), "ws.cli.inside_workspace"),
          "ALB-021", "export inside workspace refused: " + shown(j.doc, j.err));
    j = runJson(exe, {"album", "export", ws, "--out", text(out)});
    check(j.code == 0 && truthy(j.doc) && numberIs(need(j.doc, "files", kField), 9), "ALB-022",
          "export: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    std::vector<std::string> expected = {"01-ignition.mid",    "01-ignition.mgl",    "02-long-watch.mid",
                                         "02-long-watch.mgl",  "03-squall-line.mid", "03-squall-line.mgl",
                                         "04-first-light.mid", "04-first-light.mgl", "manifest.json"};
    std::sort(expected.begin(), expected.end());
    const std::vector<std::string> names = folderNames(out);
    check(names == expected, "ALB-023", "export folder content: " + pyStrList(names));
    if (fs::exists(out / "manifest.json", ec)) {
        JsonValue m;
        try {
            m = mgh::parseJson(mgh::readBytes(out / "manifest.json"));
        } catch (const std::exception& e) {
            throw Missing{"ALB-045", std::string("manifest.json (") + e.what() + ")"};
        }
        check(isString(need(m, "schema", kField), "mg.album.export/1") && isString(need(m, "revision", kField), token) &&
                  need(m, "tracks", kField).items.size() == 4,
              "ALB-024", "manifest header");
        for (const auto& t : need(m, "tracks", kField).items) {
            for (const std::string kind : {"mid", "mgl"}) {
                const std::string file = need(t, kind, kField).text;
                std::string digest;
                try {
                    digest = mgh::sha256File(out / u8path(file));
                } catch (const std::exception& e) {
                    throw Missing{kExportFile, file + " (" + e.what() + ")"};
                }
                check(isString(need(t, kind + "_sha256", kField), digest), "ALB-025", "hash of " + file);
            }
            const std::string mid = need(t, "mid", kField).text;
            std::string bytes;
            try {
                bytes = mgh::readBytes(out / u8path(mid));
            } catch (const std::exception& e) {
                throw Missing{kExportFile, mid + " (" + e.what() + ")"};
            }
            check(bytes.substr(0, 4) == "MThd", "ALB-026", "SMF header " + mid);
        }
    }
    j = runJson(exe, {"album", "export", ws, "--out", text(out)});
    check(j.code == 7 && truthy(j.doc) && isString(need(need(j.doc, "error", kField), "code", kField), "ws.cli.exists"),
          "ALB-027", "existing folder refused: " + shown(j.doc, j.err));
    j = runJson(exe, {"album", "export", ws, "--out", text(out), "--overwrite"});
    check(j.code == 0, "ALB-028", "overwrite allowed: " + shown(j.doc, j.err));
    check(folderNames(out) == expected, "ALB-029", "overwrite leaves exactly the album files");
    std::vector<std::string> leftovers;
    for (const auto& n : folderNames(work)) {
        if (n != text(wsPath.filename()) && n != text(out.filename())) {
            leftovers.push_back(n);
        }
    }
    check(leftovers.empty(), "ALB-030", "no temporary folders left: " + pyStrList(leftovers));

    Out r = run(exe, {"album", "check", ws});
    check(r.code == 0 && r.out.find("classic-v1") != std::string::npos && r.out.find("pass") != std::string::npos,
          "ALB-031", "text check output");

    // MG-630: cross-track album metrics, read-only.
    j = runJson(exe, {"album", "metrics", ws});
    check(j.code == 0 && truthy(j.doc) && isTrue(need(j.doc, "ok", kField)), "ALB-032",
          "metrics: rc=" + std::to_string(j.code) + " " + shown(j.doc, j.err));
    const JsonValue* okV = j.doc ? j.doc->find("ok") : nullptr;
    if (truthy(j.doc) && okV && truthy(*okV)) {
        const JsonValue& m = need(j.doc, "metrics", kField);
        check(isString(need(m, "schema", kField), "mg.album.metrics/1"), "ALB-033", "metrics schema");
        check(strings(need(m, "order", kField), "", kField) == order4, "ALB-034", "metrics order");
        std::map<std::string, const JsonValue*> motifs, curves;
        for (const auto& x : need(m, "motifs", kField).items) {
            motifs[need(x, "name", kField).text] = &x;
        }
        for (const auto& c : need(m, "curves", kField).items) {
            curves[need(c, "id", kField).text] = &c;
        }
        auto motif = [&](const std::string& name) -> const JsonValue& {
            const auto it = motifs.find(name);
            if (it == motifs.end()) {
                throw Missing{kField, "motif " + name};
            }
            return *it->second;
        };
        auto curve = [&](const std::string& id) -> const JsonValue& {
            const auto it = curves.find(id);
            if (it == curves.end()) {
                throw Missing{kField, "curve " + id};
            }
            return *it->second;
        };
        check(isTrue(need(motif("BEACON"), "recurring", kField)) &&
                  numberIs(need(motif("BEACON"), "tracks_with", kField), 3),
              "ALB-035", "BEACON recurs in 3 tracks");
        check(isTrue(need(motif("TIDE"), "recurring", kField)) && numberIs(need(motif("TIDE"), "tracks_with", kField), 4),
              "ALB-036", "TIDE recurs in 4 tracks");
        std::vector<double> tempo;
        for (const auto& v : need(curve("tempo"), "values", kField).items) {
            tempo.push_back(std::nearbyint(num(v)));
        }
        check(tempo == std::vector<double>{116, 92, 124, 84}, "ALB-037", "tempo curve");
        check(isString(need(curve("tempo"), "directions", kField), "dud"), "ALB-038", "tempo directions");
        check(isString(need(need(j.doc, "revision", kField), "token", kField), token), "ALB-039", "metrics stored nothing");
    }
    const JsonOut j3 = runJson(exe, {"album", "show", ws});
    check(truthy(j3.doc) && isString(need(need(j3.doc, "revision", kField), "token", kField), token), "ALB-040",
          "album unchanged after metrics");
    r = run(exe, {"album", "metrics", ws});
    check(r.code == 0 && r.out.find("BEACON") != std::string::npos && r.out.find("recurring") != std::string::npos &&
              r.out.find("tempo") != std::string::npos,
          "ALB-041", "text metrics output");

    if (g_fails != 0) {
        return 1;
    }
    std::printf("album_cli_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(album_cli_check, int argc, char** argv) {
    if (argc != 4) {
        std::printf("Usage: mg_core_tests album_cli_check WS_EXE FIXTURE_DIR WORK_DIR\n");
        return 2;
    }
    try {
        return body(argv[1], u8path(argv[2]), u8path(argv[3]));
    } catch (const Missing& m) {
        std::printf("FAIL %s: missing field %s\n", m.id.c_str(), m.field.c_str());
        std::fflush(stdout);
        return 1;
    }
}
