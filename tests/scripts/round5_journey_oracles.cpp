// MG-641 docs.round5_journey_oracles(_negative), converted to C++ by MG-968 (Round 7 HA; was round5_journey_oracles.py).
// Build-independent checker of the committed Round 5 journey oracles (<fixtures>/oracles/*.json). Every oracle is a
// scripted-mock record (schema mg.round5.journey/1). The checker refuses any record that could be read as a real model
// result or that leaks local data: the 6 expected journeys present and no other; evidence_class "scripted-mock", mock
// true, counts_as_real false; steps numbered 1..n with unique names, known stage, surface and actor names; every step
// with a provider has provider.mock true; every refused step names a code; every record's stage list matches its steps;
// the union of stages covers all 8 Round 5 stages; no user-profile path, drive path or key-shaped text; the album
// export files equal across the album-service and executable journeys; canonical form exactly as Python's
// json.dumps(indent=2, sort_keys=True, ensure_ascii=False) plus a trailing LF writes it (numbers spelled as Python
// would write them). Prints "round5 journey oracles: OK journeys=6 stages=8" only when there is no defect.
// --self-test mutates the valid records once per defect class (built at run time, never written) and prints
// "round5 journey oracles selftest: all N defects detected". Reads files only: no product header or library (T1).
// Usage: mg_core_tests round5_journey_oracles <tests/fixtures/round5_journeys> [--self-test]
// Assertion map: specs/968-mg-968-convert-pianoroll-journey-mcp/evidence/round5_journey_oracles.assertion-map.md
#include "files.h"
#include "json_canon.h"
#include "mg_test_main.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using mgh::JsonValue;
using Kind = mgh::JsonValue::Kind;

namespace {

const char* const kSchema = "mg.round5.journey/1";
const std::vector<std::string> kJourneys = {"song_claude_mock",      "song_local_refused_repair", "provider_failure_offline",
                                            "mcp_agent_song",        "album_sequence_export",     "cli_album_process"};
const std::vector<std::string> kStages = {"brief_to_plan", "lint",     "compile",          "metrics",
                                          "critique",      "revision", "album_sequencing", "export"};
const std::set<std::string> kStepStages = {"brief_to_plan", "lint",     "compile",          "metrics", "critique",
                                           "revision",      "album_sequencing", "export",   "approval", "guard"};
const std::set<std::string> kSurfaces = {"planner", "flow", "mcp", "critic", "workspace", "album", "cli"};
const std::set<std::string> kActors = {"mock-model", "scripted-client", "person-simulated", "system"};

// ---------------------------------------------------------------- Python text forms (canonical writer and repr)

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
        std::string out;
        if (exp >= 0) {
            const std::size_t intLen = static_cast<std::size_t>(exp) + 1;
            std::string ip = digits.substr(0, std::min(intLen, digits.size()));
            ip.append(intLen > digits.size() ? intLen - digits.size() : 0, '0');
            std::string fp = digits.size() > intLen ? digits.substr(intLen) : std::string();
            out = ip + "." + (fp.empty() ? "0" : fp);
        } else {
            out = "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
        }
        return sign + out;
    }
    std::string out = digits.substr(0, 1);
    if (digits.size() > 1) {
        out += "." + digits.substr(1);
    }
    char ebuf[16];
    std::snprintf(ebuf, sizeof ebuf, "e%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp);
    return sign + out + ebuf;
}

// The spelling Python writes for a JSON number it has read (int stays int, float goes through repr).
std::string pyNumber(const std::string& text) {
    if (text.find_first_of(".eE") == std::string::npos) {
        const bool neg = !text.empty() && text[0] == '-';
        const std::string digits = neg ? text.substr(1) : text;
        if (digits.find_first_not_of('0') == std::string::npos) {
            return "0";
        }
        return text;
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

// json.dumps(obj) on one line (", " and ": " separators): a different layout of the same record.
void writeFlat(const JsonValue& v, std::string& out) {
    switch (v.kind) {
        case Kind::Array:
            out += "[";
            for (std::size_t i = 0; i < v.items.size(); ++i) {
                out += i ? ", " : "";
                writeFlat(v.items[i], out);
            }
            out += "]";
            break;
        case Kind::Object: {
            out += "{";
            bool first = true;
            for (const auto& [k, m] : v.members) {
                out += first ? "" : ", ";
                first = false;
                out += pyQuote(k) + ": ";
                writeFlat(m, out);
            }
            out += "}";
            break;
        }
        default: writeIndented(v, 0, out);
    }
}

std::string utf8Prefix(const std::string& s, std::size_t codePoints) {
    std::size_t i = 0;
    std::size_t n = 0;
    while (i < s.size() && n < codePoints) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        i += c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
        ++n;
    }
    return s.substr(0, std::min(i, s.size()));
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

// repr() of a loaded value; nullptr is None.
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

// str() of a loaded value for '%s' formatting.
std::string pyStr(const JsonValue* v) { return v && v->kind == Kind::String ? v->text : pyRepr(v); }

// ---------------------------------------------------------------- Python value semantics

const JsonValue* get(const JsonValue& obj, const std::string& key) {
    return obj.kind == Kind::Object ? obj.find(key) : nullptr;
}

bool isStr(const JsonValue* v, const std::string& s) { return v && v->kind == Kind::String && v->text == s; }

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

bool numeric(const JsonValue& v, double& out) {
    if (v.kind == Kind::Number) {
        out = std::strtod(v.text.c_str(), nullptr);
        return true;
    }
    if (v.kind == Kind::Bool) {
        out = v.boolean ? 1.0 : 0.0;
        return true;
    }
    return false;
}

// Python ==, with nullptr as None (bool equals int, int equals float, dict order ignored).
bool pyEqual(const JsonValue* a, const JsonValue* b) {
    const bool an = !a || a->kind == Kind::Null;
    const bool bn = !b || b->kind == Kind::Null;
    if (an || bn) {
        return an && bn;
    }
    double x = 0;
    double y = 0;
    if (numeric(*a, x) && numeric(*b, y)) {
        return x == y;
    }
    if (a->kind != b->kind) {
        return false;
    }
    switch (a->kind) {
        case Kind::String: return a->text == b->text;
        case Kind::Array:
            if (a->items.size() != b->items.size()) {
                return false;
            }
            for (std::size_t i = 0; i < a->items.size(); ++i) {
                if (!pyEqual(&a->items[i], &b->items[i])) {
                    return false;
                }
            }
            return true;
        case Kind::Object:
            if (a->members.size() != b->members.size()) {
                return false;
            }
            for (const auto& [k, m] : a->members) {
                const JsonValue* o = b->find(k);
                if (!o || !pyEqual(&m, o)) {
                    return false;
                }
            }
            return true;
        default: return false;
    }
}

// A hashable key with Python's equality for set membership (1, 1.0 and True collide; None for a missing value).
std::string pyKey(const JsonValue* v) {
    double x = 0;
    if (!v || v->kind == Kind::Null) {
        return "N";
    }
    if (numeric(*v, x)) {
        return "#" + pyFloatRepr(x);
    }
    if (v->kind == Kind::String) {
        return "s" + v->text;
    }
    return "u" + mgh::canonical(*v);
}

void collectStrings(const JsonValue& v, std::vector<std::string>& out) {
    if (v.kind == Kind::String) {
        out.push_back(v.text);
    } else if (v.kind == Kind::Object) {
        for (const auto& [k, m] : v.members) {
            out.push_back(k);
            collectStrings(m, out);
        }
    } else if (v.kind == Kind::Array) {
        for (const auto& m : v.items) {
            collectStrings(m, out);
        }
    }
}

std::string asciiLower(std::string s) {
    for (char& c : s) {
        if (c >= 'A' && c <= 'Z') {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }
    return s;
}

// The six patterns of the old checker, in its order; true for each pattern that matches.
std::vector<bool> privateHits(const std::string& t) {
    const std::string l = asciiLower(t);
    bool drive = false;
    for (std::size_t i = 0; i + 2 < t.size(); ++i) {
        const char c = t[i];
        const bool letter = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
        drive = drive || (letter && t[i + 1] == ':' && (t[i + 2] == '\\' || t[i + 2] == '/'));
    }
    const bool apiKey = l.find("apikey") != std::string::npos || l.find("api_key") != std::string::npos ||
                        l.find("api-key") != std::string::npos;
    return {drive,
            l.find("users\\") != std::string::npos || l.find("users/") != std::string::npos,
            l.find("/home/") != std::string::npos,
            t.find("sk-ant-") != std::string::npos,
            apiKey,
            l.find("bearer ") != std::string::npos};
}

// ---------------------------------------------------------------- the rules

using Defects = std::vector<std::string>;

void add(Defects& d, const char* id, const std::string& message) { d.push_back(message + " [" + id + "]"); }

struct Record {
    JsonValue value;
    std::optional<std::string> text;  // file text (universal newlines); nullopt for a planted record
};
using Records = std::map<std::string, Record>;

Defects checkRecord(const std::string& name, const JsonValue& rec, const std::optional<std::string>& text) {
    Defects d;
    if (text && *text != canonicalText(rec)) {
        add(d, "RJO-001", name + ": not in canonical form");
    }
    if (!isStr(get(rec, "schema"), kSchema)) {
        add(d, "RJO-002", name + ": schema");
    }
    if (!isStr(get(rec, "journey"), name)) {
        add(d, "RJO-003", name + ": journey id does not match the file name");
    }
    if (!isStr(get(rec, "evidence_class"), "scripted-mock")) {
        add(d, "RJO-004", name + ": evidence_class must be scripted-mock");
    }
    const JsonValue* mock = get(rec, "mock");
    if (!(mock && mock->kind == Kind::Bool && mock->boolean)) {
        add(d, "RJO-005", name + ": mock must be true");
    }
    const JsonValue* real = get(rec, "counts_as_real");
    if (!(real && real->kind == Kind::Bool && !real->boolean)) {
        add(d, "RJO-006", name + ": counts_as_real must be false");
    }
    const JsonValue* regen = get(rec, "regenerate");
    if (!(regen && regen->kind == Kind::String && regen->text.find("--write-oracles") != std::string::npos)) {
        add(d, "RJO-007", name + ": regenerate command");
    }
    const JsonValue* steps = get(rec, "steps");
    if (!steps || steps->kind != Kind::Array || steps->items.empty()) {
        add(d, "RJO-008", name + ": no steps");
        return d;
    }
    std::set<std::string> names;
    std::vector<std::string> seenStages;
    int i = 0;
    for (const JsonValue& s : steps->items) {
        ++i;
        const std::string where = name + " step " + pyStr(get(s, "name"));
        double n = 0;
        const JsonValue* nv = get(s, "n");
        if (!(nv && numeric(*nv, n) && n == i)) {
            add(d, "RJO-009", where + ": numbered " + pyStr(nv) + ", expected " + std::to_string(i));
        }
        const std::string key = pyKey(get(s, "name"));
        if (names.count(key) != 0) {
            add(d, "RJO-010", where + ": duplicate name");
        }
        names.insert(key);
        const JsonValue* stage = get(s, "stage");
        if (!(stage && stage->kind == Kind::String && kStepStages.count(stage->text) != 0)) {
            add(d, "RJO-011", where + ": unknown stage " + pyStr(stage));
        } else if (std::find(kStages.begin(), kStages.end(), stage->text) != kStages.end() &&
                   std::find(seenStages.begin(), seenStages.end(), stage->text) == seenStages.end()) {
            seenStages.push_back(stage->text);
        }
        const JsonValue* surface = get(s, "surface");
        if (!(surface && surface->kind == Kind::String && kSurfaces.count(surface->text) != 0)) {
            add(d, "RJO-012", where + ": unknown surface " + pyStr(surface));
        }
        const JsonValue* actor = get(s, "actor");
        if (!(actor && actor->kind == Kind::String && kActors.count(actor->text) != 0)) {
            add(d, "RJO-013", where + ": unknown actor " + pyStr(actor));
        }
        const JsonValue* status = get(s, "status");
        if (!(status && status->kind == Kind::String && !status->text.empty())) {
            add(d, "RJO-014", where + ": status");
        }
        const JsonValue* obs = get(s, "obs");
        if (!(obs && obs->kind == Kind::Object)) {
            add(d, "RJO-015", where + ": obs");
        }
        if (isStr(status, "refused") && !truthy(obs && obs->kind == Kind::Object ? obs->find("code") : nullptr)) {
            add(d, "RJO-016", where + ": refused without a code");
        }
        const JsonValue* provider = get(s, "provider");
        if (provider) {
            const JsonValue* pm = get(*provider, "mock");
            if (provider->kind != Kind::Object || !(pm && pm->kind == Kind::Bool && pm->boolean)) {
                add(d, "RJO-017", where + ": provider not labelled mock");
            }
        }
        if (isStr(actor, "mock-model") && !provider) {
            add(d, "RJO-018", where + ": mock-model step without its provider label");
        }
    }
    JsonValue seen;
    seen.kind = Kind::Array;
    for (const auto& st : seenStages) {
        JsonValue x;
        x.kind = Kind::String;
        x.text = st;
        seen.items.push_back(x);
    }
    const JsonValue* stages = get(rec, "stages");
    if (!(stages && stages->kind == Kind::Array && pyEqual(stages, &seen))) {
        add(d, "RJO-019", name + ": stages " + pyRepr(stages) + " do not match the steps " + pyRepr(&seen));
    }
    std::vector<std::string> all;
    collectStrings(rec, all);
    for (const auto& t : all) {
        for (const bool hit : privateHits(t)) {
            if (hit) {
                add(d, "RJO-020", name + ": private or path-like text " + pyReprStr(utf8Prefix(t, 60)));
            }
        }
    }
    return d;
}

const JsonValue* exportFiles(const JsonValue& rec) {
    const JsonValue* steps = get(rec, "steps");
    if (!steps || steps->kind != Kind::Array) {
        return nullptr;
    }
    for (const auto& s : steps->items) {
        if (isStr(get(s, "name"), "album_export")) {
            const JsonValue* obs = get(s, "obs");
            return obs ? get(*obs, "files") : nullptr;
        }
    }
    return nullptr;
}

Defects checkSet(const Records& records) {
    Defects d;
    for (const auto& j : kJourneys) {
        if (records.count(j) == 0) {
            add(d, "RJO-021", "missing oracle " + j + ".json");
        }
    }
    for (const auto& [name, r] : records) {
        if (std::find(kJourneys.begin(), kJourneys.end(), name) == kJourneys.end()) {
            add(d, "RJO-022", "unexpected oracle " + name + ".json");
        }
    }
    std::set<std::string> covered;
    for (const auto& [name, r] : records) {
        const Defects one = checkRecord(name, r.value, r.text);
        d.insert(d.end(), one.begin(), one.end());
        if (const JsonValue* st = get(r.value, "stages")) {
            if (st->kind == Kind::Array) {
                for (const auto& x : st->items) {
                    covered.insert(x.kind == Kind::String ? x.text : mgh::canonical(x));
                }
            } else if (st->kind == Kind::Object) {
                for (const auto& [k, m] : st->members) {
                    covered.insert(k);
                }
            } else if (st->kind == Kind::String) {
                for (const char c : st->text) {
                    covered.insert(std::string(1, c));
                }
            }
        }
    }
    // The album export is the same through the album service and through the midigenesis_ws executable.
    const auto album = records.find("album_sequence_export");
    const auto cli = records.find("cli_album_process");
    if (album != records.end() && cli != records.end() &&
        !pyEqual(exportFiles(album->second.value), exportFiles(cli->second.value))) {
        add(d, "RJO-023", "album export files differ between the album service journey and the executable journey");
    }
    std::string missing;
    for (const auto& s : kStages) {
        if (covered.count(s) == 0) {
            missing += (missing.empty() ? "" : ", ") + s;
        }
    }
    if (!missing.empty()) {
        add(d, "RJO-024", "stages not covered by any journey: " + missing);
    }
    return d;
}

bool validUtf8(const std::string& s) {
    std::size_t i = 0;
    while (i < s.size()) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        const std::size_t len = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
        if (len == 0 || i + len > s.size()) {
            return false;
        }
        for (std::size_t k = 1; k < len; ++k) {
            if ((static_cast<unsigned char>(s[i + k]) >> 6) != 2) {
                return false;
            }
        }
        i += len;
    }
    return true;
}

// Path.read_text: UTF-8 with universal newlines (CRLF and CR read as LF).
std::string universalNewlines(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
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

Records load(const fs::path& oracles, bool& loadFailed) {
    Records records;
    loadFailed = false;
    std::vector<fs::path> files;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(oracles, ec)) {
        if (e.path().extension() == ".json") {
            files.push_back(e.path());
        }
    }
    std::sort(files.begin(), files.end());
    for (const auto& p : files) {
        const std::u8string stem = p.stem().u8string();
        const std::u8string fname = p.filename().u8string();
        const std::string name(stem.begin(), stem.end());
        const std::string display(fname.begin(), fname.end());
        std::string why;
        std::string text;
        try {
            text = mgh::readBytes(p);
            if (!validUtf8(text)) {
                why = "not UTF-8";
            } else {
                text = universalNewlines(text);
                records[name] = Record{mgh::parseJson(text), text};
            }
        } catch (const std::exception& e) {
            why = e.what();
        }
        if (!why.empty()) {
            records[name] = Record{JsonValue{}, std::nullopt};
            records[name].value.kind = Kind::Object;
            loadFailed = true;
            std::printf("FAIL %s: not JSON (%s) [%s]\n", display.c_str(), why.c_str(), "RJO-025");
        }
    }
    return records;
}

// ---------------------------------------------------------------- self-test

JsonValue jsonText(const std::string& s) {
    JsonValue v;
    v.kind = Kind::String;
    v.text = s;
    return v;
}

JsonValue jsonBool(bool b) {
    JsonValue v;
    v.kind = Kind::Bool;
    v.boolean = b;
    return v;
}

JsonValue jsonNumber(const std::string& spelling) {
    JsonValue v;
    v.kind = Kind::Number;
    v.text = spelling;
    return v;
}

struct SelfTestAbort {
    std::string id;
    std::string message;
};

JsonValue& steps(Records& r, const std::string& name) { return r.at(name).value.members.at("steps"); }

JsonValue& stepWithProvider(Records& r) {
    for (auto& s : steps(r, kJourneys[0]).items) {
        if (s.find("provider")) {
            return s;
        }
    }
    throw SelfTestAbort{"RJO-027", "no provider step"};
}

JsonValue& stepRefused(Records& r) {
    for (const auto& k : kJourneys) {
        for (auto& s : steps(r, k).items) {
            if (isStr(s.find("status"), "refused")) {
                return s;
            }
        }
    }
    throw SelfTestAbort{"RJO-028", "no refused step"};
}

struct Case {
    const char* id;
    const char* name;
    std::function<void(Records&)> plant;
};

int selfTest(const fs::path& oracles) {
    bool loadFailed = false;
    const Records records = load(oracles, loadFailed);
    const Defects base = checkSet(records);
    if (!base.empty() || loadFailed) {
        std::printf("FAIL self-test needs valid oracles first: [%s]\n", "RJO-026");
        for (const auto& x : base) {
            std::printf("  %s\n", x.c_str());
        }
        return 1;
    }
    const std::string first = kJourneys[0];
    auto rec = [&first](Records& r) -> JsonValue& { return r.at(first).value; };
    const std::vector<Case> cases = {
        {"RJO-029", "counts_as_real", [&](Records& r) { rec(r).members["counts_as_real"] = jsonBool(true); }},
        {"RJO-030", "mock_false", [&](Records& r) { rec(r).members["mock"] = jsonBool(false); }},
        {"RJO-031", "evidence_class", [&](Records& r) { rec(r).members["evidence_class"] = jsonText("real-model"); }},
        {"RJO-032", "provider_not_mock",
         [&](Records& r) { stepWithProvider(r).members.at("provider").members["mock"] = jsonBool(false); }},
        {"RJO-033", "provider_label_missing", [&](Records& r) { stepWithProvider(r).members.erase("provider"); }},
        {"RJO-034", "missing_journey", [&](Records& r) { r.erase("cli_album_process"); }},
        {"RJO-035", "extra_journey", [&](Records& r) { r["unknown_journey"] = r.at(first); }},
        {"RJO-036", "step_numbering", [&](Records& r) { steps(r, first).items.at(1).members["n"] = jsonNumber("7"); }},
        {"RJO-037", "duplicate_step",
         [&](Records& r) {
             auto& st = steps(r, first).items;
             st.at(1).members["name"] = st.at(0).members.at("name");
         }},
        {"RJO-038", "unknown_stage",
         [&](Records& r) { steps(r, first).items.at(0).members["stage"] = jsonText("listening"); }},
        {"RJO-039", "unknown_surface",
         [&](Records& r) { steps(r, first).items.at(0).members["surface"] = jsonText("network"); }},
        {"RJO-040", "refusal_without_code",
         [&](Records& r) { stepRefused(r).members.at("obs").members["code"] = jsonText(""); }},
        {"RJO-041", "stage_list_mismatch", [&](Records& r) { rec(r).members.at("stages").items.pop_back(); }},
        {"RJO-042", "stage_uncovered",
         [&](Records& r) {
             for (auto& [k, one] : r) {
                 auto& st = one.value.members.at("stages").items;
                 st.erase(std::remove_if(st.begin(), st.end(),
                                         [](const JsonValue& x) { return isStr(&x, "critique"); }),
                          st.end());
                 for (auto& s : one.value.members.at("steps").items) {
                     if (isStr(s.find("stage"), "critique")) {
                         s.members["stage"] = jsonText("guard");
                     }
                 }
             }
         }},
        {"RJO-043", "user_path",
         [&](Records& r) {
             steps(r, first).items.at(0).members.at("obs").members["where"] = jsonText("C:\\Users\\someone\\song.mgl");
         }},
        {"RJO-044", "key_text",
         [&](Records& r) {
             steps(r, first).items.at(0).members.at("obs").members["note"] = jsonText("sk-ant-fake-not-a-key");
         }},
        {"RJO-045", "regenerate", [&](Records& r) { rec(r).members["regenerate"] = jsonText(""); }},
        {"RJO-046", "album_surfaces_differ",
         [&](Records& r) {
             for (auto& s : steps(r, "cli_album_process").items) {
                 if (isStr(s.find("name"), "album_export")) {
                     s.members.at("obs").members.at("files").members["01-ignition.mid"] = jsonText(std::string(64, '0'));
                     return;
                 }
             }
             throw std::runtime_error("self-test: no album_export step in cli_album_process");
         }},
    };
    std::vector<std::string> missed;
    for (const auto& c : cases) {
        Records planted;
        for (const auto& [k, r] : records) {
            planted[k] = Record{r.value, std::nullopt};
        }
        c.plant(planted);
        if (checkSet(planted).empty()) {
            missed.push_back(std::string(c.name) + " (" + c.id + ")");
        }
    }
    // canonical form: same record, different layout
    std::string flat;
    writeFlat(records.at(first).value, flat);
    const bool layoutDetected = !checkRecord(first, records.at(first).value, flat).empty();
    if (!layoutDetected) {
        missed.push_back(std::string("non_canonical (") + "RJO-047" + ")");
    }
    const std::size_t total = cases.size() + 1;
    if (!missed.empty()) {
        std::string list;
        for (const auto& m : missed) {
            list += (list.empty() ? "" : ", ") + m;
        }
        std::printf("FAIL self-test: undetected defects: %s [%s]\n", list.c_str(), "RJO-048");
        return 1;
    }
    std::printf("round5 journey oracles selftest: all %zu defects detected\n", total);
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(round5_journey_oracles, int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    bool self = false;
    if (const auto it = std::find(args.begin(), args.end(), "--self-test"); it != args.end()) {
        self = true;
        args.erase(it);
    }
    if (args.size() != 1) {
        std::printf("usage: round5_journey_oracles <tests/fixtures/round5_journeys> [--self-test]\n");
        return 2;
    }
    const fs::path oracles = fs::path(std::u8string(args[0].begin(), args[0].end())) / "oracles";
    try {
        if (self) {
            return selfTest(oracles);
        }
        bool loadFailed = false;
        const Records records = load(oracles, loadFailed);
        const Defects defects = checkSet(records);
        if (!defects.empty() || loadFailed) {
            for (const auto& x : defects) {
                std::printf("FAIL %s\n", x.c_str());
            }
            std::printf("FAIL round5 journey oracles: %zu defect(s) [%s]\n", defects.size(), "RJO-049");
            return 1;
        }
        std::printf("round5 journey oracles: OK journeys=%zu stages=%zu\n", records.size(), kStages.size());
        return 0;
    } catch (const SelfTestAbort& a) {
        std::printf("FAIL self-test: %s [%s]\n", a.message.c_str(), a.id.c_str());
        return 1;
    } catch (const std::exception& e) {
        std::printf("FAIL round5 journey oracles: %s\n", e.what());
        return 1;
    }
}
