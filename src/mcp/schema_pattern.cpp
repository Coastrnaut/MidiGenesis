// Chore C5: JSON Schema `pattern` matching with toolset-independent anchors (see the header).
#include "midigenesis/mcp/schema_pattern.h"

#include <map>
#include <memory>
#include <mutex>
#include <regex>

namespace mg::mcp {

namespace {

enum class Shape { Plain, Simple, Complex };

struct Compiled {
    std::regex whole;     // the pattern as written
    std::regex core;      // Simple only: the pattern without its leading ^ and trailing $
    Shape shape = Shape::Plain;
    bool leading = false;   // Simple: had a leading ^
    bool trailing = false;  // Simple: had a trailing $
};

// Scans for unescaped ^ and $ outside character classes and for a top-level alternation bar.
void classify(const std::string& p, Compiled& c, std::string& core) {
    bool inClass = false, topAlt = false;
    int depth = 0;
    std::size_t anchors = 0, caretAtStart = 0, dollarAtEnd = 0;
    for (std::size_t i = 0; i < p.size(); ++i) {
        const char ch = p[i];
        if (ch == '\\') { ++i; continue; }
        if (inClass) { if (ch == ']') inClass = false; continue; }
        if (ch == '[') inClass = true;
        else if (ch == '(') ++depth;
        else if (ch == ')') --depth;
        else if (ch == '|' && depth == 0) topAlt = true;
        else if (ch == '^' || ch == '$') {
            ++anchors;
            if (ch == '^' && i == 0) ++caretAtStart;
            if (ch == '$' && i + 1 == p.size() && depth == 0) ++dollarAtEnd;
        }
    }
    if (anchors == 0) { c.shape = Shape::Plain; return; }
    if (topAlt || anchors != caretAtStart + dollarAtEnd) { c.shape = Shape::Complex; return; }
    c.shape = Shape::Simple;
    c.leading = caretAtStart != 0;
    c.trailing = dollarAtEnd != 0;
    core = p.substr(c.leading ? 1 : 0, p.size() - (c.leading ? 1 : 0) - (c.trailing ? 1 : 0));
}

bool hasLineTerminator(const std::string& s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        const auto b = static_cast<unsigned char>(s[i]);
        if (b == '\n' || b == '\r') return true;
        if (b == 0xE2 && i + 2 < s.size() && static_cast<unsigned char>(s[i + 1]) == 0x80 &&
            (static_cast<unsigned char>(s[i + 2]) == 0xA8 || static_cast<unsigned char>(s[i + 2]) == 0xA9))
            return true;
    }
    return false;
}

std::shared_ptr<const Compiled> compile(const std::string& pattern, std::string* error) {
    static std::mutex m;
    static std::map<std::string, std::shared_ptr<const Compiled>> cache;
    std::lock_guard<std::mutex> lock(m);
    if (auto it = cache.find(pattern); it != cache.end()) return it->second;
    try {
        auto c = std::make_shared<Compiled>();
        c->whole = std::regex(pattern, std::regex::ECMAScript);
        std::string core;
        classify(pattern, *c, core);
        if (c->shape == Shape::Simple) c->core = std::regex("(?:" + core + ")", std::regex::ECMAScript);
        cache.emplace(pattern, c);
        return c;
    } catch (const std::regex_error& e) {
        if (error) *error = e.what();
        return nullptr;
    }
}

}  // namespace

bool schemaPatternCompiles(const std::string& pattern, std::string* error) { return compile(pattern, error) != nullptr; }

bool schemaPatternFinds(const std::string& pattern, const std::string& subject) {
    const auto c = compile(pattern, nullptr);
    if (!c) return false;
    try {
        if (c->shape == Shape::Plain || !hasLineTerminator(subject)) return std::regex_search(subject, c->whole);
        if (c->shape == Shape::Complex) return false;
        if (c->leading && c->trailing) return std::regex_match(subject, c->core);
        if (c->leading) return std::regex_search(subject, c->core, std::regex_constants::match_continuous);
        for (std::size_t i = 0; i <= subject.size(); ++i) {
            const auto flags = i == 0 ? std::regex_constants::match_default : std::regex_constants::match_prev_avail;
            if (std::regex_match(subject.begin() + static_cast<std::ptrdiff_t>(i), subject.end(), c->core, flags))
                return true;
        }
        return false;
    } catch (const std::regex_error&) {
        return false;  // complexity or stack limits: no match
    }
}

}  // namespace mg::mcp
