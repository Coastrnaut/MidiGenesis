// MG-974 (the platform plan HC): test-only helpers of the converted corpus, taxonomy, holdout and E13 harnesses (see the header).
#include "r6_test_util.h"

#include "files.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>
#include <system_error>

namespace r6t {

fs::path u8path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

std::string text(const fs::path& p) {
    const std::u8string u = p.generic_u8string();
    return std::string(u.begin(), u.end());
}

std::string envOr(const char* name) {
#ifdef _WIN32
    char* buf = nullptr;
    std::size_t len = 0;
    if (_dupenv_s(&buf, &len, name) != 0 || buf == nullptr) {
        return std::string();
    }
    std::string v(buf);
    std::free(buf);
    return v;
#else
    const char* v = std::getenv(name);
    return v ? std::string(v) : std::string();
#endif
}

std::string which(const std::string& name) {
#ifdef _WIN32
    const char sep = ';';
    std::vector<std::string> exts;
    std::string pathext = envOr("PATHEXT");
    if (pathext.empty()) {
        pathext = ".COM;.EXE;.BAT;.CMD";
    }
    std::size_t s = 0;
    while (s <= pathext.size()) {
        const std::size_t e = std::min(pathext.find(';', s), pathext.size());
        if (e > s) {
            exts.push_back(pathext.substr(s, e - s));
        }
        s = e + 1;
    }
#else
    const char sep = ':';
    const std::vector<std::string> exts = {""};
#endif
    const std::string path = envOr("PATH");
    std::size_t s2 = 0;
    while (s2 <= path.size()) {
        const std::size_t e = std::min(path.find(sep, s2), path.size());
        const std::string dir = path.substr(s2, e - s2);
        s2 = e + 1;
        if (dir.empty()) {
            continue;
        }
        for (const auto& ext : exts) {
            std::error_code ec;
            const fs::path cand = u8path(dir) / (name + ext);
            if (fs::is_regular_file(cand, ec)) {
                return text(cand);
            }
        }
    }
    return std::string();
}

std::string readFile(const fs::path& p) {
    try {
        return mgh::readBytes(p);
    } catch (const std::exception&) {
        return std::string();
    }
}

void writeFile(const fs::path& p, const std::string& bytes) { mgh::writeBytes(p, bytes); }

bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}

std::vector<std::string> filesUnder(const fs::path& root) {
    std::vector<std::string> out;
    std::error_code ec;
    if (!fs::is_directory(root, ec)) {
        return out;
    }
    for (fs::recursive_directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
        if (it->is_regular_file(ec)) {
            out.push_back(text(fs::relative(it->path(), root, ec)));
        }
    }
    std::sort(out.begin(), out.end());
    return out;
}

void removeTree(const fs::path& p) {
    std::error_code ec;
    if (!fs::exists(p, ec)) {
        return;
    }
    for (fs::recursive_directory_iterator it(p, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code pe;
        fs::permissions(it->path(), fs::perms::owner_write, fs::perm_options::add, pe);
    }
    for (int attempt = 0; attempt < 10; ++attempt) {
        fs::remove_all(p, ec);
        if (!fs::exists(p, ec)) {
            return;
        }
    }
}

fs::path freshDir(const fs::path& base, const std::string& name) {
    const fs::path d = base / name;
    removeTree(d);
    std::error_code ec;
    fs::create_directories(d, ec);
    return d;
}

std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    if (from.empty()) {
        return s;
    }
    std::size_t at = 0;
    while ((at = s.find(from, at)) != std::string::npos) {
        s.replace(at, from.size(), to);
        at += to.size();
    }
    return s;
}

bool contains(const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; }

std::string lf(std::string s) { return replaceAll(std::move(s), "\r\n", "\n"); }

std::optional<JsonValue> parse(const std::string& textValue) {
    try {
        return mgh::parseJson(textValue);
    } catch (const std::exception&) {
        return std::nullopt;
    }
}

JsonValue J(const std::string& jsonText) { return mgh::parseJson(jsonText); }

JsonValue str(const std::string& s) {
    JsonValue v;
    v.kind = JsonValue::Kind::String;
    v.text = s;
    return v;
}

JsonValue num(long long n) {
    JsonValue v;
    v.kind = JsonValue::Kind::Number;
    v.text = std::to_string(n);
    return v;
}

JsonValue boolean(bool b) {
    JsonValue v;
    v.kind = JsonValue::Kind::Bool;
    v.boolean = b;
    return v;
}

JsonValue null() { return JsonValue(); }

namespace {

void hex4(std::string& out, unsigned v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "\\u%04x", v & 0xFFFFu);
    out += buf;
}

// Python's encoder: ensure_ascii escapes everything outside ' '..'~'; otherwise only '"', '\\' and controls.
std::string pyString(const std::string& s, bool ensureAscii) {
    std::string out = "\"";
    for (std::size_t i = 0; i < s.size();) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c == '"') {
            out += "\\\"";
        } else if (c == '\\') {
            out += "\\\\";
        } else if (c == '\n') {
            out += "\\n";
        } else if (c == '\r') {
            out += "\\r";
        } else if (c == '\t') {
            out += "\\t";
        } else if (c == '\b') {
            out += "\\b";
        } else if (c == '\f') {
            out += "\\f";
        } else if (c < 0x20) {
            hex4(out, c);
        } else if (c < 0x7F || (c == 0x7F && !ensureAscii)) {
            out += static_cast<char>(c);
        } else if (c == 0x7F) {
            hex4(out, c);
        } else if (!ensureAscii) {
            out += static_cast<char>(c);
        } else {
            // Decode one UTF-8 sequence and write it as \uXXXX (a surrogate pair above U+FFFF).
            unsigned cp = 0;
            int extra = 0;
            if ((c & 0xE0) == 0xC0) {
                cp = c & 0x1F;
                extra = 1;
            } else if ((c & 0xF0) == 0xE0) {
                cp = c & 0x0F;
                extra = 2;
            } else {
                cp = c & 0x07;
                extra = 3;
            }
            for (int k = 1; k <= extra && i + k < s.size(); ++k) {
                cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
            }
            i += static_cast<std::size_t>(extra);
            if (cp >= 0x10000) {
                cp -= 0x10000;
                hex4(out, 0xD800 + (cp >> 10));
                hex4(out, 0xDC00 + (cp & 0x3FF));
            } else {
                hex4(out, cp);
            }
        }
        ++i;
    }
    out += "\"";
    return out;
}

std::string pyNumber(const std::string& spelling) {
    if (spelling.find_first_of(".eE") == std::string::npos) {
        return spelling;
    }
    try {
        return pyFloat(std::stod(spelling));
    } catch (const std::exception&) {
        return spelling;
    }
}

void dump(const JsonValue& v, int indent, bool ascii, bool tight, int level, std::string& out) {
    using K = JsonValue::Kind;
    const auto nl = [&](int lv) {
        out += "\n";
        out.append(static_cast<std::size_t>(indent * lv), ' ');
    };
    switch (v.kind) {
    case K::Null:
        out += "null";
        return;
    case K::Bool:
        out += v.boolean ? "true" : "false";
        return;
    case K::Number:
        out += pyNumber(v.text);
        return;
    case K::String:
        out += pyString(v.text, ascii);
        return;
    case K::Array: {
        if (v.items.empty()) {
            out += "[]";
            return;
        }
        out += "[";
        bool first = true;
        for (const auto& it : v.items) {
            if (!first) {
                out += (indent < 0 && !tight) ? ", " : ",";
            }
            first = false;
            if (indent >= 0) {
                nl(level + 1);
            }
            dump(it, indent, ascii, tight, level + 1, out);
        }
        if (indent >= 0) {
            nl(level);
        }
        out += "]";
        return;
    }
    case K::Object: {
        if (v.members.empty()) {
            out += "{}";
            return;
        }
        out += "{";
        bool first = true;
        for (const auto& [k, m] : v.members) {  // std::map: sorted keys (sort_keys=True)
            if (!first) {
                out += (indent < 0 && !tight) ? ", " : ",";
            }
            first = false;
            if (indent >= 0) {
                nl(level + 1);
            }
            out += pyString(k, ascii);
            out += tight ? ":" : ": ";
            dump(m, indent, ascii, tight, level + 1, out);
        }
        if (indent >= 0) {
            nl(level);
        }
        out += "}";
        return;
    }
    }
}

}  // namespace

std::string pyDumps(const JsonValue& v, int indent, bool ensureAscii, bool tight) {
    std::string out;
    dump(v, indent, ensureAscii, tight, 0, out);
    return out;
}

std::string pyFloat(double d) {
    if (std::isnan(d)) {
        return "NaN";
    }
    if (std::isinf(d)) {
        return d < 0 ? "-Infinity" : "Infinity";
    }
    char buf[64];
    const auto r = std::to_chars(buf, buf + sizeof buf, d, std::chars_format::scientific);
    std::string s(buf, r.ptr);
    std::string sign;
    if (!s.empty() && s[0] == '-') {
        sign = "-";
        s.erase(0, 1);
    }
    const auto e = s.find('e');
    const int exp = std::stoi(s.substr(e + 1));
    std::string digits;
    for (char ch : s.substr(0, e)) {
        if (ch != '.') {
            digits += ch;
        }
    }
    while (digits.size() > 1 && digits.back() == '0') {
        digits.pop_back();
    }
    if (exp < -4 || exp >= 16) {
        std::string m = digits.substr(0, 1) + (digits.size() > 1 ? "." + digits.substr(1) : "");
        char eb[8];
        std::snprintf(eb, sizeof eb, "e%c%02d", exp < 0 ? '-' : '+', exp < 0 ? -exp : exp);
        return sign + m + eb;
    }
    if (exp < 0) {
        return sign + "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
    }
    const auto intLen = static_cast<std::size_t>(exp) + 1;
    if (digits.size() <= intLen) {
        return sign + digits + std::string(intLen - digits.size(), '0') + ".0";
    }
    return sign + digits.substr(0, intLen) + "." + digits.substr(intLen);
}

const JsonValue* at(const JsonValue* v, const std::string& key) {
    if (v == nullptr || v->kind != JsonValue::Kind::Object) {
        return nullptr;
    }
    return v->find(key);
}

const JsonValue* at(const JsonValue* v, std::size_t index) {
    if (v == nullptr || v->kind != JsonValue::Kind::Array || index >= v->items.size()) {
        return nullptr;
    }
    return &v->items[index];
}

std::string strOf(const JsonValue* v) {
    return v != nullptr && v->kind == JsonValue::Kind::String ? v->text : std::string();
}

bool isStr(const JsonValue* v, const std::string& want) {
    return v != nullptr && v->kind == JsonValue::Kind::String && v->text == want;
}

bool isNum(const JsonValue* v, const std::string& spelling) {
    return v != nullptr && v->kind == JsonValue::Kind::Number && v->text == spelling;
}

bool isTrue(const JsonValue* v) { return v != nullptr && v->kind == JsonValue::Kind::Bool && v->boolean; }
bool isFalse(const JsonValue* v) { return v != nullptr && v->kind == JsonValue::Kind::Bool && !v->boolean; }
bool isNull(const JsonValue* v) { return v != nullptr && v->kind == JsonValue::Kind::Null; }

bool sameJson(const JsonValue* a, const std::string& expectedJson) {
    if (a == nullptr) {
        return false;
    }
    return !mgh::firstDifference(*a, mgh::parseJson(expectedJson)).has_value();
}

double numOf(const JsonValue* v, double fallback) {
    if (v == nullptr || v->kind != JsonValue::Kind::Number) {
        return fallback;
    }
    try {
        return std::stod(v->text);
    } catch (const std::exception&) {
        return fallback;
    }
}

std::vector<std::string> missingLocalSources(const fs::path& root) {
    std::vector<std::string> out;
    const auto doc = parse(readFile(root / "scripts" / "experiments" / "corpus_sources.json"));
    const JsonValue* sources = doc ? at(&*doc, "sources") : nullptr;
    if (sources == nullptr || sources->kind != JsonValue::Kind::Array) {
        return out;
    }
    for (const auto& s : sources->items) {
        const std::string p = strOf(at(&s, "path"));
        std::error_code ec;
        if (!fs::exists(root / u8path(p), ec)) {
            out.push_back(p);
        }
    }
    return out;
}

Proc run(const std::string& program, const std::vector<std::string>& args, const fs::path& cwd, double timeout,
         const std::vector<std::pair<std::string, std::string>>& env) {
    mgh::RunSpec spec;
    spec.program = program;
    spec.args = args;
    spec.env = env;
    if (!cwd.empty()) {
        spec.workingDir = text(cwd);
    }
    spec.timeoutSeconds = timeout;
    const mgh::RunResult r = mgh::run(spec);
    Proc p;
    p.code = r.exitCode;
    p.out = r.out;
    p.err = r.err;
    p.started = !r.startFailed;
    return p;
}

bool Studio::ok() const {
    return envelope.has_value() && isTrue(at(&*envelope, "ok"));
}

const JsonValue* Studio::result() const { return envelope ? at(&*envelope, "result") : nullptr; }

std::string Studio::errorCode() const { return envelope ? strOf(at(at(&*envelope, "error"), "code")) : std::string(); }

std::string Studio::errorMessage() const {
    return envelope ? strOf(at(at(&*envelope, "error"), "message")) : std::string();
}

Studio studio(const std::string& exe, std::vector<std::string> args, const fs::path& cwd) {
    args.insert(args.begin(), "studio");
    args.push_back("--json");
    Studio s;
    s.proc = run(exe, args, cwd);
    s.envelope = parse(s.proc.out);
    return s;
}

}  // namespace r6t
