// MGL diagnostics (MG-147).
#include "midigenesis/mgl/diagnostic.h"

#include <algorithm>
#include <cstdio>
#include <optional>

#include "midigenesis/core/json.h"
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

namespace {
bool wordByte(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; }

// The byte offset of 1-based line and column (columns count bytes; a line break is CRLF, LF or a lone CR).
std::size_t offsetOf(std::string_view t, int line, int column) {
    std::size_t i = 0;
    for (int l = 1; l < line && i < t.size(); ++i) {
        if (t[i] == '\r' && i + 1 < t.size() && t[i + 1] == '\n') ++i;
        if (t[i] == '\n' || t[i] == '\r') ++l;
    }
    return std::min(t.size(), i + static_cast<std::size_t>(column > 0 ? column - 1 : 0));
}

std::optional<std::string> pointerValue(std::string_view text, const std::string& pointer) {
    auto j = Json::parse(text);
    if (!j.ok()) return std::nullopt;
    const Json* at = &j.value();
    if (pointer.empty()) return at->dump();
    if (pointer[0] != '/') return std::nullopt;
    for (std::size_t i = 1;;) {
        const std::size_t e = std::min(pointer.find('/', i), pointer.size());
        std::string key;
        for (std::size_t k = i; k < e; ++k) {
            if (pointer[k] == '~' && k + 1 < e) {
                key += pointer[k + 1] == '1' ? '/' : '~';
                ++k;
            } else {
                key += pointer[k];
            }
        }
        if (at->isObject()) {
            if (!at->contains(key)) return std::nullopt;
            at = &(*at)[std::string_view(key)];
        } else if (at->isArray()) {
            if (key.empty() || key.find_first_not_of("0123456789") != std::string::npos) return std::nullopt;
            const std::size_t n = std::stoul(key);
            if (n >= at->asArray().size()) return std::nullopt;
            at = &at->asArray()[n];
        } else {
            return std::nullopt;
        }
        if (e >= pointer.size()) break;
        i = e + 1;
    }
    return at->dump();
}
}  // namespace

std::string diagnosticQuote(const Diagnostic& d, std::string_view text) {
    std::string q;
    if (d.location.known()) {
        const std::size_t off = d.location.offset > 0 || (d.location.line == 1 && d.location.column == 1)
                                    ? std::min(d.location.offset, text.size())
                                    : offsetOf(text, d.location.line, d.location.column);
        if (off >= text.size()) return "end of file";
        std::size_t e = off;
        if (wordByte(text[off])) {
            while (e < text.size() && (wordByte(text[e]) || (text[e] == '.' && e + 1 < text.size() && text[e + 1] >= '0' && text[e + 1] <= '9' &&
                                                             e > off && text[e - 1] >= '0' && text[e - 1] <= '9')))
                ++e;
        } else if (text[off] == '"') {
            e = off + 1;
            while (e < text.size() && text[e] != '"' && text[e] != '\n' && text[e] != '\r') e += text[e] == '\\' && e + 1 < text.size() ? 2 : 1;
            if (e < text.size() && text[e] == '"') ++e;
        } else {
            const auto c = static_cast<unsigned char>(text[off]);
            const std::size_t n = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1;
            e = std::min(text.size(), off + n);
        }
        q = std::string(text.substr(off, e - off));
    } else if (!d.path.empty()) {
        std::size_t s = 0;
        while (s < text.size() && (text[s] == ' ' || text[s] == '\t' || text[s] == '\r' || text[s] == '\n')) ++s;
        if (s >= text.size() || text[s] != '{') return {};
        auto v = pointerValue(text, d.path);
        if (!v) return {};
        q = *v;
    }
    return q.empty() ? std::string() : sanitizeText(q, 40);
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
    // MG-5331: an error only when there is one, also behind the cut: many warnings don't refuse a good plan.
    const Severity closing = hasErrors(ds) ? Severity::Error : Severity::Warning;
    ds.resize(limit);
    ds.push_back(Diagnostic{closing, "mgl.too_many_diagnostics", "too many diagnostics; stopped after " + std::to_string(limit), {}, {},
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
