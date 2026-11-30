// MGL diagnostics (MG-147).
#include "midigenesis/mgl/diagnostic.h"

#include <algorithm>
#include <cstdio>

#include "midigenesis/mgl/ast.h"  // isValidUtf8

namespace mg::mgl {

std::string severityName(Severity s) {
    switch (s) {
        case Severity::Error: return "error";
        case Severity::Warning: return "warning";
        case Severity::Note: return "note";
    }
    return "error";
}

namespace {
const char* kHex = "0123456789abcdef";
std::string escByte(unsigned char c) { return std::string("\\x") + kHex[c >> 4] + kHex[c & 15]; }
// Length of a valid UTF-8 sequence at s[i] (1..4), or 0 when invalid.
std::size_t utf8Len(std::string_view s, std::size_t i, char32_t& cp) {
    const auto c = static_cast<unsigned char>(s[i]);
    std::size_t n = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 0;
    if (n == 0 || i + n > s.size() || !isValidUtf8(s.substr(i, n))) return 0;
    cp = n == 1 ? c : n == 2 ? (c & 0x1F) : n == 3 ? (c & 0x0F) : (c & 0x07);
    for (std::size_t k = 1; k < n; ++k) cp = (cp << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3F);
    return n;
}
}  // namespace

std::string sanitizeText(std::string_view s, std::size_t maxBytes) {
    std::string out;
    std::size_t i = 0;
    while (i < s.size()) {
        std::string piece;
        const auto c = static_cast<unsigned char>(s[i]);
        char32_t cp = 0;
        std::size_t n = 1;
        if (c < 0x20 || c == 0x7F) {
            piece = escByte(c);
        } else if (c < 0x80) {
            piece = static_cast<char>(c);
        } else if ((n = utf8Len(s, i, cp)) == 0) {
            n = 1;
            piece = escByte(c);
        } else if ((cp >= 0x202A && cp <= 0x202E) || (cp >= 0x2066 && cp <= 0x2069) || cp == 0x200E || cp == 0x200F) {
            char buf[16];
            std::snprintf(buf, sizeof buf, "\\u{%04X}", static_cast<unsigned>(cp));
            piece = buf;
        } else {
            piece = std::string(s.substr(i, n));
        }
        if (out.size() + piece.size() > maxBytes || (i + n < s.size() && out.size() + piece.size() + 3 > maxBytes)) {
            if (out.size() + 3 <= maxBytes) out += "...";
            break;
        }
        out += piece;
        i += n;
    }
    return out;
}

std::string formatDiagnostic(const Diagnostic& d) {
    std::string out;
    if (d.location.known()) {
        out = std::to_string(d.location.line) + ":" + std::to_string(d.location.column) + ": ";
    } else if (!d.path.empty()) {
        out = sanitizeText(d.path) + ": ";
    }
    out += severityName(d.severity) + " " + sanitizeText(d.code, 128) + ": " + sanitizeText(d.message);  // MG-166: terminal-safe
    if (!d.hint.empty()) out += " (hint: " + sanitizeText(d.hint) + ")";
    return out;
}

bool hasErrors(const std::vector<Diagnostic>& ds) {
    return std::any_of(ds.begin(), ds.end(), [](const Diagnostic& d) { return d.severity == Severity::Error; });
}

std::size_t countCode(const std::vector<Diagnostic>& ds, const std::string& code) {
    return static_cast<std::size_t>(std::count_if(ds.begin(), ds.end(), [&](const Diagnostic& d) { return d.code == code; }));
}

void boundDiagnostics(std::vector<Diagnostic>& ds, std::size_t limit) {
    for (auto& d : ds) {
        d.message = sanitizeText(d.message);
        d.hint = sanitizeText(d.hint);
        d.path = sanitizeText(d.path);
    }
    if (ds.size() <= limit + 1) return;
    ds.resize(limit);
    ds.push_back(Diagnostic{Severity::Error, "mgl.too_many_diagnostics", "too many diagnostics; stopped after " + std::to_string(limit), {}, {},
                            "fix the reported problems and retry"});
}

void DiagnosticSink::report(Diagnostic d) {
    if (overflowed_) return;
    if (ds_.size() >= limit_) {
        overflowed_ = true;
        ++errors_;
        ds_.push_back(Diagnostic{Severity::Error, "mgl.too_many_diagnostics",
                                 "too many diagnostics; stopped after " + std::to_string(limit_), {}, {},
                                 "fix the reported problems and retry"});
        return;
    }
    if (d.severity == Severity::Error) ++errors_;
    d.message = sanitizeText(d.message);  // MG-166: input-derived text never reaches terminals raw
    d.hint = sanitizeText(d.hint);
    d.path = sanitizeText(d.path);
    ds_.push_back(std::move(d));
}

void DiagnosticSink::error(std::string code, std::string message, std::string path, SourceLocation loc, std::string hint) {
    report(Diagnostic{Severity::Error, std::move(code), std::move(message), std::move(path), loc, std::move(hint)});
}

void DiagnosticSink::warning(std::string code, std::string message, std::string path, SourceLocation loc, std::string hint) {
    report(Diagnostic{Severity::Warning, std::move(code), std::move(message), std::move(path), loc, std::move(hint)});
}

}  // namespace mg::mgl
