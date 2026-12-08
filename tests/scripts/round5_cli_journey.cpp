// MG-641 workspace.round5_cli_journey, converted to C++ by MG-968 (Round 7 HA; was round5_cli_journey.py).
// Process journey: album sequencing and export through the real midigenesis_ws executable (SQLite store), driven as a
// process only (no product header or library, T1). FIXTURES is tests/fixtures/round5_journeys (the MG-629 album
// fixtures are read from its sibling folder "album").
// Steps: create, album set (the person's bible and planned tracks), add-track x4 in a shuffled order, sequence preview
// (nothing stored), stale apply refused (exit 7, nothing stored), apply, arc check, album metrics, export (file names
// and hashes with the test-only sha256; manifest hashes match the files). The record (schema mg.round5.journey/1,
// evidence_class scripted-mock: the "person" is this program; no model is involved) is compared value by value with
// oracles/cli_album_process.json; --write-oracles writes it instead (Python's canonical text: indent 2, sorted keys,
// trailing LF). Identifiers, tokens, times and paths are never recorded. Prints "round5_cli_journey: OK steps=N" only
// on success; "FAIL ..." / "ORACLE ..." lines and exit 1 otherwise.
// Usage: mg_core_tests round5_cli_journey WS_EXE FIXTURES WORK [--write-oracles DIR]
// Assertion map: specs/968-mg-968-convert-pianoroll-journey-mcp/evidence/round5_cli_journey.assertion-map.md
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
#include <initializer_list>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using mgh::JsonValue;
using Kind = mgh::JsonValue::Kind;

namespace {

const char* const kJourney = "cli_album_process";
// The pinned oracle records this regeneration text (tests/fixtures/round5_journeys/oracles/cli_album_process.json is
// byte-unchanged by the conversion), so the record keeps it verbatim.
const char* const kRegenerate =
    "python -I tests/scripts/round5_cli_journey.py <midigenesis_ws> tests/fixtures/round5_journeys <work folder> "
    "--write-oracles tests/fixtures/round5_journeys/oracles";

struct Fail {
    std::string id;
    std::string message;
};

void need(bool cond, const char* id, const std::string& message) {
    if (!cond) {
        throw Fail{id, message};
    }
}

fs::path u8path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }
std::string u8text(const fs::path& p) {
    const std::u8string u = p.u8string();
    return std::string(u.begin(), u.end());
}

// ---------------------------------------------------------------- Python text forms

std::string pyFloatRepr(double d) {
    if (std::isnan(d)) {
        return "NaN";
    }
    if (std::isinf(d)) {
        return d < 0 ? "-Infinity" : "Infinity";
    }
    if (d == 0.0) {
        return std::signbit(d) ? "-0.0" : "0.0";
    }
    char buf[64];
    const auto res = std::to_chars(buf, buf + sizeof buf, d, std::chars_format::scientific);
    const std::string sci(buf, res.ptr);
    const std::size_t e = sci.find('e');
    std::string mant = sci.substr(0, e);
    const int exp = std::atoi(sci.c_str() + e + 1);
    std::string sign;
    if (mant[0] == '-') {
        sign = "-";
        mant.erase(0, 1);
    }
    std::string digits;
    for (const char c : mant) {
        if (c != '.') {
            digits += c;
        }
    }
    if (exp >= -4 && exp < 16) {
        if (exp >= 0) {
            const std::size_t intLen = static_cast<std::size_t>(exp) + 1;
            std::string ip = digits.substr(0, std::min(intLen, digits.size()));
            ip.append(intLen > digits.size() ? intLen - digits.size() : 0, '0');
            const std::string fp = digits.size() > intLen ? digits.substr(intLen) : std::string();
            return sign + ip + "." + (fp.empty() ? "0" : fp);
        }
        return sign + "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
    }
    std::string out = digits.substr(0, 1);
    if (digits.size() > 1) {
        out += "." + digits.substr(1);
    }
    char ebuf[16];
    std::snprintf(ebuf, sizeof ebuf, "e%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp);
    return sign + out + ebuf;
}

bool isFloatSpelling(const std::string& text) { return text.find_first_of(".eE") != std::string::npos; }

std::string pyNumber(const std::string& text) {
    if (!isFloatSpelling(text)) {
        const bool neg = !text.empty() && text[0] == '-';
        const std::string digits = neg ? text.substr(1) : text;
        return digits.find_first_not_of('0') == std::string::npos ? "0" : text;
    }
    return pyFloatRepr(std::strtod(text.c_str(), nullptr));
}

std::string pyQuote(const std::string& s) {
    std::string out = "\"";
    for (const unsigned char c : s) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof buf, "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out + "\"";
}

void writeIndented(const JsonValue& v, int level, std::string& out) {
    const std::string pad(static_cast<std::size_t>(level + 1) * 2, ' ');
    const std::string close(static_cast<std::size_t>(level) * 2, ' ');
    switch (v.kind) {
        case Kind::Null: out += "null"; break;
        case Kind::Bool: out += v.boolean ? "true" : "false"; break;
        case Kind::Number: out += pyNumber(v.text); break;
        case Kind::String: out += pyQuote(v.text); break;
        case Kind::Array:
            if (v.items.empty()) {
                out += "[]";
                break;
            }
            out += "[\n";
            for (std::size_t i = 0; i < v.items.size(); ++i) {
                out += pad;
                writeIndented(v.items[i], level + 1, out);
                out += i + 1 < v.items.size() ? ",\n" : "\n";
            }
            out += close + "]";
            break;
        case Kind::Object: {
            if (v.members.empty()) {
                out += "{}";
                break;
            }
            out += "{\n";
            std::size_t i = 0;
            for (const auto& [k, m] : v.members) {
                out += pad + pyQuote(k) + ": ";
                writeIndented(m, level + 1, out);
                out += ++i < v.members.size() ? ",\n" : "\n";
            }
            out += close + "}";
            break;
        }
    }
}

// json.dumps(obj, indent=2, sort_keys=True, ensure_ascii=False) + "\n"
std::string canonicalText(const JsonValue& v) {
    std::string out;
    writeIndented(v, 0, out);
    return out + "\n";
}

std::string pyReprStr(const std::string& s) {
    const bool dq = s.find('\'') != std::string::npos && s.find('"') == std::string::npos;
    const char q = dq ? '"' : '\'';
    std::string out(1, q);
    for (const unsigned char c : s) {
        if (c == '\\' || c == static_cast<unsigned char>(q)) {
            out += '\\';
            out += static_cast<char>(c);
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\r') {
            out += "\\r";
        } else if (c == '\t') {
            out += "\\t";
        } else if (c < 0x20 || c == 0x7f) {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", c);
            out += buf;
        } else {
            out += static_cast<char>(c);
        }
    }
    return out + q;
}

std::string pyRepr(const JsonValue* v) {
    if (!v || v->kind == Kind::Null) {
        return "None";
    }
    switch (v->kind) {
        case Kind::Bool: return v->boolean ? "True" : "False";
        case Kind::Number: return pyNumber(v->text);
        case Kind::String: return pyReprStr(v->text);
        case Kind::Array: {
            std::string out = "[";
            for (std::size_t i = 0; i < v->items.size(); ++i) {
                out += (i ? ", " : "") + pyRepr(&v->items[i]);
            }
            return out + "]";
        }
        default: {
            std::string out = "{";
            bool first = true;
            for (const auto& [k, m] : v->members) {
                out += (first ? "" : ", ") + pyReprStr(k) + ": " + pyRepr(&m);
                first = false;
            }
            return out + "}";
        }
    }
}

// ---------------------------------------------------------------- record values

JsonValue text(const std::string& s) {
    JsonValue v;
    v.kind = Kind::String;
    v.text = s;
    return v;
}

JsonValue integer(long long n) {
    JsonValue v;
    v.kind = Kind::Number;
    v.text = std::to_string(n);
    return v;
}

JsonValue boolean(bool b) {
    JsonValue v;
    v.kind = Kind::Bool;
    v.boolean = b;
    return v;
}

JsonValue object(std::initializer_list<std::pair<const std::string, JsonValue>> members) {
    JsonValue v;
    v.kind = Kind::Object;
    v.members = members;
    return v;
}

JsonValue array() {
    JsonValue v;
    v.kind = Kind::Array;
    return v;
}

// j[key] of the old journey: a missing member raised KeyError there (traceback, exit 1).
const JsonValue& member(const JsonValue& v, const std::string& key) {
    const JsonValue* m = v.kind == Kind::Object ? v.find(key) : nullptr;
    if (!m) {
        throw Fail{"CJ-014", "missing member '" + key + "' in " + pyRepr(&v).substr(0, 300)};
    }
    return *m;
}

const JsonValue* get(const JsonValue& v, const std::string& key) { return v.kind == Kind::Object ? v.find(key) : nullptr; }

bool truthy(const JsonValue* v) {
    if (!v) {
        return false;
    }
    switch (v->kind) {
        case Kind::Null: return false;
        case Kind::Bool: return v->boolean;
        case Kind::Number: return std::strtod(v->text.c_str(), nullptr) != 0.0;
        case Kind::String: return !v->text.empty();
        case Kind::Array: return !v->items.empty();
        case Kind::Object: return !v->members.empty();
    }
    return false;
}

std::size_t length(const JsonValue& v) {
    if (v.kind == Kind::Array) {
        return v.items.size();
    }
    if (v.kind == Kind::Object) {
        return v.members.size();
    }
    if (v.kind == Kind::String) {
        return v.text.size();
    }
    throw Fail{"CJ-016", "len() of " + pyRepr(&v)};
}

// None if v is None, else round(float(v), 4) + 0.0 (spelled as Python's float repr).
JsonValue r4(const JsonValue* v) {
    if (!v || v->kind == Kind::Null) {
        return JsonValue{};
    }
    double x = 0;
    if (v->kind == Kind::Number || v->kind == Kind::String) {
        x = std::strtod(v->text.c_str(), nullptr);
    } else if (v->kind == Kind::Bool) {
        x = v->boolean ? 1.0 : 0.0;
    } else {
        throw Fail{"CJ-017", "float() of " + pyRepr(v)};
    }
    char buf[512];
    std::snprintf(buf, sizeof buf, "%.4f", x);
    double rounded = std::strtod(buf, nullptr) + 0.0;
    JsonValue out;
    out.kind = Kind::Number;
    out.text = pyFloatRepr(rounded);
    return out;
}

// json.dumps of a dict key that is not a str.
std::string keyText(const JsonValue& v) {
    switch (v.kind) {
        case Kind::String: return v.text;
        case Kind::Number: return pyNumber(v.text);
        case Kind::Bool: return v.boolean ? "true" : "false";
        case Kind::Null: return "null";
        default: throw Fail{"CJ-018", "unhashable dict key " + pyRepr(&v)};
    }
}

class Record {
public:
    void step(const std::string& stage, const std::string& name, const std::string& status, JsonValue obs = JsonValue{},
              const std::string& actor = "system") {
        if (obs.kind == Kind::Null) {
            obs.kind = Kind::Object;
        }
        steps_.items.push_back(object({{"n", integer(static_cast<long long>(steps_.items.size()) + 1)},
                                       {"stage", text(stage)},
                                       {"name", text(name)},
                                       {"surface", text("cli")},
                                       {"actor", text(actor)},
                                       {"status", text(status)},
                                       {"obs", obs}}));
        if (stage != "approval" && stage != "guard" &&
            std::find(stages_.begin(), stages_.end(), stage) == stages_.end()) {
            stages_.push_back(stage);
        }
    }

    JsonValue toJson() const {
        JsonValue stages = array();
        for (const auto& s : stages_) {
            stages.items.push_back(text(s));
        }
        return object({{"schema", text("mg.round5.journey/1")},
                       {"journey", text(kJourney)},
                       {"story", text("US2")},
                       {"title", text("Album sequencing and export through the midigenesis_ws executable (scripted "
                                      "person, no model)")},
                       {"evidence_class", text("scripted-mock")},
                       {"mock", boolean(true)},
                       {"counts_as_real", boolean(false)},
                       {"stages", stages},
                       {"steps", steps_},
                       {"regenerate", text(kRegenerate)}});
    }

    std::size_t stepCount() const { return steps_.items.size(); }
    const std::vector<std::string>& stages() const { return stages_; }

private:
    JsonValue steps_ = array();
    std::vector<std::string> stages_;
};

struct Result {
    int rc = -1;
    JsonValue j;
};

Result run(const std::string& exe, std::vector<std::string> args) {
    args.push_back("--json");
    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = std::move(args);
    spec.timeoutSeconds = 300;
    const auto r = mgh::run(spec);
    if (r.timedOut || r.startFailed) {
        throw std::runtime_error("midigenesis_ws " + spec.args.front() + (r.timedOut ? " timed out" : " did not start"));
    }
    Result out;
    out.rc = r.exitCode;
    try {
        out.j = mgh::parseJson(r.out);
    } catch (const mgh::JsonError&) {
        out.j = object({{"_text", text(r.out + r.err)}});
    }
    return out;
}

std::string rcText(const Result& r) { return "rc=" + std::to_string(r.rc) + " " + pyRepr(&r.j); }

JsonValue journey(const std::string& exe, const fs::path& albumDir, const fs::path& work) {
    Record rec;
    const std::string ws = u8text(work / "album workspace");
    const fs::path out = work / "export";
    Result r = run(exe, {"create", ws, "--title", "Lantern Hours"});
    need(r.rc == 0, "CJ-001", "create: " + rcText(r));
    rec.step("compile", "create_workspace", "ok", JsonValue{}, "person-simulated");

    r = run(exe, {"album", "set", ws, "--file", u8text(albumDir / "album.json"), "--reason", "bible and planned tracks"});
    need(r.rc == 0, "CJ-002", "album set: " + rcText(r));
    const JsonValue first = member(member(r.j, "revision"), "token");
    JsonValue token = first;
    rec.step("album_sequencing", "album_set", "ok", object({{"number", member(member(r.j, "revision"), "number")}}),
             "person-simulated");

    const std::pair<const char*, const char*> tracks[] = {{"first-light", "04_first_light.mgl"},
                                                          {"ignition", "01_ignition.mgl"},
                                                          {"squall-line", "03_squall_line.mgl"},
                                                          {"long-watch", "02_long_watch.mgl"}};
    for (const auto& [tid, file] : tracks) {
        r = run(exe, {"album", "add-track", ws, "--mgl", u8text(albumDir / file), "--id", tid, "--base",
                      token.kind == Kind::String ? token.text : mgh::canonical(token)});
        need(r.rc == 0, "CJ-003", std::string("add-track ") + tid + ": " + rcText(r));
        token = member(member(r.j, "revision"), "token");
        rec.step("compile", std::string("add_track_") + tid, "ok",
                 object({{"branch_name", member(r.j, "branch")},
                         {"album_revision", member(member(r.j, "revision"), "number")}}),
                 "person-simulated");
    }
    const std::string tokenArg = token.kind == Kind::String ? token.text : mgh::canonical(token);
    const std::string firstArg = first.kind == Kind::String ? first.text : mgh::canonical(first);
    auto unchangedNow = [&]() {
        const Result shown = run(exe, {"album", "show", ws});
        return shown.rc == 0 && mgh::canonical(member(member(shown.j, "revision"), "token")) == mgh::canonical(token);
    };

    r = run(exe, {"album", "sequence", ws});
    need(r.rc == 0, "CJ-004", "sequence preview: " + rcText(r));
    const JsonValue order = member(member(r.j, "sequence"), "order");
    const JsonValue method = member(member(r.j, "sequence"), "method");
    bool unchanged = unchangedNow();
    rec.step("album_sequencing", "sequence_preview", "ok",
             object({{"order", order}, {"method", method}, {"unchanged", boolean(unchanged)}}));
    need(unchanged, "CJ-005", "preview stored nothing");

    r = run(exe, {"album", "sequence", ws, "--apply", "--base", firstArg});
    unchanged = unchangedNow();
    const JsonValue* error = get(r.j, "error");
    JsonValue code = text("");
    if (truthy(error)) {
        if (const JsonValue* c = get(*error, "code")) {
            code = *c;
        } else if (error->kind != Kind::Object) {
            throw std::runtime_error("error member is not an object: " + pyRepr(error));
        }
    }
    rec.step("album_sequencing", "stale_apply_refused", r.rc != 0 ? "refused" : "ok",
             object({{"exit", integer(r.rc)}, {"code", code}, {"unchanged", boolean(unchanged)}}), "person-simulated");
    need(r.rc == 7 && code.kind == Kind::String && code.text == "ws.album.stale" && unchanged, "CJ-006",
         "stale apply refused with nothing stored");

    r = run(exe, {"album", "sequence", ws, "--apply", "--base", tokenArg});
    need(r.rc == 0, "CJ-007", "apply: " + rcText(r));
    rec.step("album_sequencing", "sequence_applied", "ok",
             object({{"album_revision", member(member(r.j, "revision"), "number")}}), "person-simulated");

    r = run(exe, {"album", "check", ws});
    need(r.rc == 0, "CJ-008", "check: " + rcText(r));
    const JsonValue& arc = member(r.j, "arc");
    JsonValue arcOrder = array();
    JsonValue energy = array();
    const JsonValue& arcTracks = member(arc, "tracks");
    for (const auto& t : arcTracks.items) {
        arcOrder.items.push_back(member(t, "track"));
    }
    for (const auto& t : arcTracks.items) {
        energy.items.push_back(r4(&member(t, "energy")));
    }
    rec.step("album_sequencing", "arc_check", truthy(&member(arc, "pass")) ? "pass" : "fail",
             object({{"template", member(arc, "template")},
                     {"order", arcOrder},
                     {"energy", energy},
                     {"rules", integer(static_cast<long long>(length(member(arc, "rules"))))}}));

    r = run(exe, {"album", "metrics", ws});
    need(r.rc == 0 && truthy(get(r.j, "ok")), "CJ-009", "metrics: " + rcText(r));
    const JsonValue& m = member(r.j, "metrics");
    JsonValue motifs = object({});
    for (const auto& x : member(m, "motifs").items) {
        motifs.members[keyText(member(x, "name"))] =
            object({{"recurring", member(x, "recurring")}, {"tracks_with", member(x, "tracks_with")}});
    }
    JsonValue curves = object({});
    for (const auto& c : member(m, "curves").items) {
        JsonValue values = array();
        for (const auto& v : member(c, "values").items) {
            values.items.push_back(r4(&v));
        }
        curves.members[keyText(member(c, "id"))] = values;
    }
    rec.step("metrics", "album_metrics", "ok",
             object({{"order", member(m, "order")}, {"motifs", motifs}, {"curves", curves}}));

    r = run(exe, {"album", "export", ws, "--out", u8text(out)});
    need(r.rc == 0, "CJ-010", "export: " + rcText(r));
    JsonValue files = object({});
    std::vector<fs::path> entries;
    for (const auto& e : fs::directory_iterator(out)) {
        entries.push_back(e.path());
    }
    std::sort(entries.begin(), entries.end());
    for (const auto& p : entries) {
        const std::string name = u8text(p.filename());
        files.members[name] = name == "manifest.json" ? text("(contains workspace ids; checked, not recorded)")
                                                      : text(mgh::sha256File(p));
    }
    const JsonValue manifest = mgh::parseJson(mgh::readBytes(out / "manifest.json"));
    bool match = true;
    const JsonValue& mtracks = member(manifest, "tracks");
    for (const auto& t : mtracks.items) {
        for (const char* k : {"mid", "mgl"}) {
            if (!match) {
                break;
            }
            const std::string rel = member(t, k).text;
            match = mgh::sha256File(out / u8path(rel)) == member(t, std::string(k) + "_sha256").text;
        }
    }
    rec.step("export", "album_export", "ok",
             object({{"files", files}, {"manifest_schema", member(manifest, "schema")},
                     {"manifest_hashes_match", boolean(match)}}));
    need(match && length(mtracks) == 4, "CJ-011", "manifest hashes match the files");
    return rec.toJson();
}

// first_diff of the old journey: the first difference between the oracle and the record (Python value semantics).
std::optional<std::string> firstDiff(const JsonValue& want, const JsonValue& got, const std::string& path) {
    const auto mismatch = [&]() { return path + ": expected " + pyRepr(&want) + " actual " + pyRepr(&got); };
    if (want.kind == Kind::Number && got.kind == Kind::Number) {
        if (std::strtod(want.text.c_str(), nullptr) == std::strtod(got.text.c_str(), nullptr)) {
            return std::nullopt;
        }
        return mismatch();
    }
    if (want.kind != got.kind) {
        return mismatch();
    }
    if (want.kind == Kind::Array) {
        const std::size_t n = std::min(want.items.size(), got.items.size());
        for (std::size_t i = 0; i < n; ++i) {
            if (auto d = firstDiff(want.items[i], got.items[i], path + "[" + std::to_string(i) + "]")) {
                return d;
            }
        }
        if (want.items.size() == got.items.size()) {
            return std::nullopt;
        }
        return path + ": expected " + std::to_string(want.items.size()) + " items actual " +
               std::to_string(got.items.size());
    }
    if (want.kind == Kind::Object) {
        for (const auto& [k, w] : want.members) {
            const JsonValue* g = got.find(k);
            if (!g) {
                return path + "." + k + ": missing in actual";
            }
            if (auto d = firstDiff(w, *g, path + "." + k)) {
                return d;
            }
        }
        for (const auto& [k, g] : got.members) {
            if (!want.find(k)) {
                return path + "." + k + ": not in oracle";
            }
        }
        return std::nullopt;
    }
    const bool same = want.kind == Kind::Null || (want.kind == Kind::Bool && want.boolean == got.boolean) ||
                      (want.kind == Kind::String && want.text == got.text);
    return same ? std::nullopt : std::optional<std::string>(mismatch());
}

// Path.read_text: universal newlines.
std::string readText(const fs::path& p) {
    const std::string raw = mgh::readBytes(p);
    std::string out;
    for (std::size_t i = 0; i < raw.size(); ++i) {
        if (raw[i] == '\r') {
            out += '\n';
            if (i + 1 < raw.size() && raw[i + 1] == '\n') {
                ++i;
            }
        } else {
            out += raw[i];
        }
    }
    return out;
}

}  // namespace

MG_TEST_MAIN_ARGS(round5_cli_journey, int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    std::optional<fs::path> writeDir;
    if (const auto it = std::find(args.begin(), args.end(), "--write-oracles"); it != args.end() && it + 1 != args.end()) {
        writeDir = u8path(*(it + 1));
        args.erase(it, it + 2);
    }
    if (args.size() != 3) {
        std::printf("usage: round5_cli_journey WS_EXE FIXTURES WORK [--write-oracles DIR]\n");
        return 2;
    }
    const std::string exe = u8text(fs::absolute(u8path(args[0])));
    const fs::path fixtures = u8path(args[1]);
    const fs::path work = u8path(args[2]);
    std::error_code ec;
    fs::remove_all(work, ec);
    fs::create_directories(work);
    JsonValue rec;
    try {
        rec = journey(exe, fixtures.parent_path() / "album", work);
    } catch (const Fail& f) {
        std::printf("FAIL %s %s [%s]\n", kJourney, f.message.c_str(), f.id.c_str());
        fs::remove_all(work, ec);
        return 1;
    } catch (const std::exception& e) {
        std::printf("FAIL %s %s\n", kJourney, e.what());
        fs::remove_all(work, ec);
        return 1;
    }
    fs::remove_all(work, ec);
    const std::string recText = canonicalText(rec);
    JsonValue reread;
    try {
        reread = mgh::parseJson(recText);
    } catch (const mgh::JsonError& e) {
        std::printf("FAIL %s record text does not parse: %s\n", kJourney, e.what());
        return 1;
    }
    if (writeDir) {
        mgh::writeBytes(*writeDir / (std::string(kJourney) + ".json"), recText);
    } else {
        const fs::path oracle = fixtures / "oracles" / (std::string(kJourney) + ".json");
        if (!fs::exists(oracle)) {
            std::printf("ORACLE %s: missing oracles/%s.json\nregenerate: %s [%s]\n", kJourney, kJourney, kRegenerate,
                        "CJ-012");
            return 1;
        }
        JsonValue want;
        try {
            want = mgh::parseJson(readText(oracle));
        } catch (const std::exception& e) {
            std::printf("ORACLE %s: oracle is not JSON (%s) [%s]\n", kJourney, e.what(), "CJ-015");
            return 1;
        }
        if (const auto d = firstDiff(want, reread, "$")) {
            std::printf("ORACLE %s: %s\nregenerate: %s [%s]\n", kJourney, d->c_str(), kRegenerate, "CJ-013");
            return 1;
        }
    }
    std::string stages;
    for (const auto& s : member(reread, "stages").items) {
        stages += (stages.empty() ? "" : ",") + s.text;
    }
    std::printf("journey %s: OK steps=%zu stages=%s (scripted person, no model)\n", kJourney,
                member(reread, "steps").items.size(), stages.c_str());
    std::printf("round5_cli_journey: OK steps=%zu\n", member(reread, "steps").items.size());
    return 0;
}
