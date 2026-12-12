// MG-1083c2 (Round 8): Python text-mode helpers shared by the converted r7 harnesses (moved unchanged from
// tests/r6/r7/op_harness.cpp, MG-1083c1): Path.read_text / write_text newline handling, str.splitlines for LF and CRLF,
// and the scanner form of the ABSOLUTE regex of the old op_check.py and run_rendering_check.py (both converted). Standard library and
// tests/harness only.
#pragma once

#include "files.h"
#include "json_canon.h"

#include <cctype>
#include <filesystem>
#include <string>
#include <vector>

namespace mgh::pytext {

namespace fs = std::filesystem;

inline std::string crlfToLf(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n') continue;
        out += s[i];
    }
    return out;
}

// Python's Path.read_text / write_text (text mode: universal newlines in, os.linesep out).
inline std::string readText(const fs::path& p) { return crlfToLf(mgh::readBytes(p)); }
inline void writeText(const fs::path& p, const std::string& s) {
#ifdef _WIN32
    std::string out;
    out.reserve(s.size() + 64);
    for (char c : s) {
        if (c == '\n') out += '\r';
        out += c;
    }
    mgh::writeBytes(p, out);
#else
    mgh::writeBytes(p, s);
#endif
}

inline std::vector<std::string> splitLines(const std::string& s) {  // str.splitlines for \n and \r\n
    std::vector<std::string> out;
    std::size_t start = 0;
    while (start < s.size()) {
        std::size_t nl = s.find('\n', start);
        std::string line = s.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        out.push_back(line);
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    return out;
}

// op_check.py ABSOLUTE: rb'(?<![A-Za-z0-9])[A-Za-z]:[\\/]|(?:^|[\s"\'=(\[,])(?:/|\\\\)[A-Za-z0-9._~$-]' (re.M),
// leftmost non-overlapping matches.
inline std::vector<std::string> absoluteHits(const std::string& d) {
    auto alpha = [](char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; };
    auto alnum = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0; };
    auto tailOk = [](char c) {
        return std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '_' || c == '~' || c == '$' || c == '-';
    };
    auto rooted = [&](std::size_t i) -> std::size_t {  // length of (?:/|\\\\)[A-Za-z0-9._~$-] at i, or 0
        if (i < d.size() && d[i] == '/' && i + 1 < d.size() && tailOk(d[i + 1])) return 2;
        if (i + 1 < d.size() && d[i] == '\\' && d[i + 1] == '\\' && i + 2 < d.size() && tailOk(d[i + 2])) return 3;
        return 0;
    };
    static const std::string pre = std::string(" \t\n\r\f\v") + "\"'=([,";
    std::vector<std::string> hits;
    std::size_t i = 0;
    while (i < d.size()) {
        if (alpha(d[i]) && i + 2 < d.size() && d[i + 1] == ':' && (d[i + 2] == '\\' || d[i + 2] == '/') &&
            (i == 0 || !alnum(d[i - 1]))) {
            hits.push_back(d.substr(i, 3));
            i += 3;
            continue;
        }
        if (i == 0 || d[i - 1] == '\n') {
            if (const std::size_t len = rooted(i)) {
                hits.push_back(d.substr(i, len));
                i += len;
                continue;
            }
        }
        if (pre.find(d[i]) != std::string::npos) {
            if (const std::size_t len = rooted(i + 1)) {
                hits.push_back(d.substr(i, len + 1));
                i += len + 1;
                continue;
            }
        }
        ++i;
    }
    return hits;
}

// json.dumps(doc, sort_keys=True, separators=(item, key)) with ensure_ascii (non-ASCII as \uXXXX, surrogate pairs);
// the default separators are the compact (",", ":"); (", ", ": ") gives json.dumps's default spacing. Number spellings
// are kept as read.
inline void pyString(std::string& out, const std::string& s) {
    static const char* hex = "0123456789abcdef";
    auto u = [&](unsigned v) {
        out += "\\u";
        for (int sh = 12; sh >= 0; sh -= 4) out += hex[(v >> sh) & 0xf];
    };
    out += '"';
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c < 0x80) {
            switch (c) {
                case '"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                case '\b': out += "\\b"; break;
                case '\f': out += "\\f"; break;
                default:
                    if (c < 0x20) u(c);
                    else out += static_cast<char>(c);
            }
            ++i;
            continue;
        }
        unsigned cp = 0;
        int n = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : 1;
        cp = c & (n == 3 ? 0x07 : n == 2 ? 0x0f : 0x1f);
        for (int k = 1; k <= n && i + k < s.size(); ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3f);
        i += static_cast<std::size_t>(n) + 1;
        if (cp >= 0x10000) {
            cp -= 0x10000;
            u(0xd800 + (cp >> 10));
            u(0xdc00 + (cp & 0x3ff));
        } else {
            u(cp);
        }
    }
    out += '"';
}
inline void pyDumps(std::string& out, const JsonValue& v, const char* item = ",", const char* key = ":") {
    switch (v.kind) {
        case JsonValue::Kind::Null: out += "null"; break;
        case JsonValue::Kind::Bool: out += v.boolean ? "true" : "false"; break;
        case JsonValue::Kind::Number: out += v.text; break;
        case JsonValue::Kind::String: pyString(out, v.text); break;
        case JsonValue::Kind::Array:
            out += '[';
            for (std::size_t i = 0; i < v.items.size(); ++i) {
                if (i) out += item;
                pyDumps(out, v.items[i], item, key);
            }
            out += ']';
            break;
        case JsonValue::Kind::Object: {
            out += '{';
            bool first = true;
            for (const auto& [k, m] : v.members) {
                if (!first) out += item;
                first = false;
                pyString(out, k);
                out += key;
                pyDumps(out, m, item, key);
            }
            out += '}';
            break;
        }
    }
}

}  // namespace mgh::pytext
