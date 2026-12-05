#pragma once
// Minimal XML reader with xml.etree.ElementTree semantics for ported checks (MG-845, R6-269). Header-only.
// Elements, attributes, text and tail, the five predefined entities and character references, comments, processing
// instructions, CDATA and a skipped DOCTYPE; names use ElementTree's '{uri}local' form for default and prefixed
// namespaces (xmlns attributes are consumed). Comments and processing instructions are dropped and the text around
// them joins, as ElementTree's default tree builder does. Errors read like expat's ('<message>: line L, column C').
#include <cstddef>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "py_json.h"

namespace mg::repo_check::xml {

struct Node {
    std::string tag;
    std::vector<std::pair<std::string, std::string>> attrs;
    std::string text, tail;
    std::vector<Node> children;

    const std::string* get(std::string_view name) const {
        for (const auto& a : attrs)
            if (a.first == name) return &a.second;
        return nullptr;
    }
    std::string getOr(std::string_view name, std::string def = {}) const {
        const auto* v = get(name);
        return v ? *v : def;
    }
};

// Element.iter(): this node and every descendant in document order.
template <class F>
void iter(const Node& n, F&& f) {
    f(n);
    for (const auto& c : n.children) iter(c, f);
}

// "".join(Element.itertext())
inline void itertext(const Node& n, std::string& out) {
    out += n.text;
    for (const auto& c : n.children) {
        itertext(c, out);
        out += c.tail;
    }
}
inline std::string allText(const Node& n) {
    std::string out;
    itertext(n, out);
    return out;
}

class Reader {
public:
    explicit Reader(std::string_view t) : t_(t) {}

    std::optional<Node> run(std::string* err) {
        try {
            std::optional<Node> root;
            std::string dummy;
            misc(dummy);
            if (p_ >= t_.size()) fail("no element found");
            if (t_[p_] != '<') fail("syntax error");
            std::vector<std::map<std::string, std::string>> scopes{{{"xml", "http://www.w3.org/XML/1998/namespace"}}};
            root = element(scopes);
            std::string tail;
            misc(tail);
            if (p_ < t_.size()) fail("junk after document element");
            return root;
        } catch (const std::runtime_error& e) {
            if (err) *err = e.what();
            return std::nullopt;
        }
    }

private:
    std::string_view t_;
    std::size_t p_ = 0;

    [[noreturn]] void fail(const std::string& msg) const {
        int line = 1, col = 0;
        for (std::size_t i = 0; i < p_ && i < t_.size(); ++i) {
            if (t_[i] == '\n') {
                ++line;
                col = 0;
            } else if ((static_cast<unsigned char>(t_[i]) & 0xC0) != 0x80) {
                ++col;
            }
        }
        throw std::runtime_error(msg + ": line " + std::to_string(line) + ", column " + std::to_string(col));
    }

    static bool isWs(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }
    static bool isNameChar(char c) {
        return !(isWs(c) || c == '<' || c == '>' || c == '/' || c == '=' || c == '"' || c == '\'' || c == '&' || c == '\0');
    }
    void skipWs() {
        while (p_ < t_.size() && isWs(t_[p_])) ++p_;
    }

    // Prolog/epilog content: whitespace, comments, PIs, DOCTYPE. Text other than whitespace is an error.
    void misc(std::string&) {
        for (;;) {
            skipWs();
            if (t_.substr(p_, 4) == "<!--") {
                comment();
            } else if (t_.substr(p_, 2) == "<?") {
                pi();
            } else if (t_.substr(p_, 9) == "<!DOCTYPE") {
                int depth = 0;
                while (p_ < t_.size()) {
                    const char c = t_[p_++];
                    if (c == '[') ++depth;
                    else if (c == ']') --depth;
                    else if (c == '>' && depth <= 0) break;
                }
            } else {
                if (p_ < t_.size() && t_[p_] != '<') fail("syntax error");
                return;
            }
        }
    }
    void comment() {
        const auto end = t_.find("-->", p_ + 4);
        if (end == std::string_view::npos) fail("unclosed token");
        p_ = end + 3;
    }
    void pi() {
        const auto end = t_.find("?>", p_ + 2);
        if (end == std::string_view::npos) fail("unclosed token");
        p_ = end + 2;
    }

    std::string name() {
        const std::size_t b = p_;
        while (p_ < t_.size() && isNameChar(t_[p_])) ++p_;
        if (p_ == b) fail("not well-formed (invalid token)");
        return std::string(t_.substr(b, p_ - b));
    }

    // Decodes entity and character references; attr = true also normalises whitespace characters to spaces.
    std::string decode(std::string_view raw, bool attr) {
        std::string out;
        for (std::size_t i = 0; i < raw.size(); ++i) {
            char c = raw[i];
            if (c == '\r') {
                if (i + 1 < raw.size() && raw[i + 1] == '\n') ++i;
                c = '\n';
            }
            if (c == '&') {
                const auto semi = raw.find(';', i);
                if (semi == std::string_view::npos) fail("not well-formed (invalid token)");
                const std::string_view ent = raw.substr(i + 1, semi - i - 1);
                if (ent == "lt") out += '<';
                else if (ent == "gt") out += '>';
                else if (ent == "amp") out += '&';
                else if (ent == "quot") out += '"';
                else if (ent == "apos") out += '\'';
                else if (!ent.empty() && ent[0] == '#') {
                    long cp = 0;
                    try {
                        cp = ent.size() > 1 && (ent[1] == 'x' || ent[1] == 'X')
                                 ? std::stol(std::string(ent.substr(2)), nullptr, 16)
                                 : std::stol(std::string(ent.substr(1)), nullptr, 10);
                    } catch (...) {
                        fail("not well-formed (invalid token)");
                    }
                    py::appendUtf8(out, static_cast<char32_t>(cp));
                } else {
                    fail("undefined entity");
                }
                i = semi;
                continue;
            }
            if (attr && (c == '\n' || c == '\t')) c = ' ';
            out += c;
        }
        return out;
    }

    static std::string resolve(const std::string& qname, const std::vector<std::map<std::string, std::string>>& scopes,
                               bool isAttr, bool* ok) {
        *ok = true;
        const auto colon = qname.find(':');
        std::string prefix = colon == std::string::npos ? std::string() : qname.substr(0, colon);
        const std::string local = colon == std::string::npos ? qname : qname.substr(colon + 1);
        if (prefix.empty() && isAttr) return qname;
        for (auto it = scopes.rbegin(); it != scopes.rend(); ++it) {
            const auto f = it->find(prefix);
            if (f != it->end()) return f->second.empty() ? local : "{" + f->second + "}" + local;
        }
        if (prefix.empty()) return qname;
        *ok = false;
        return qname;
    }

    Node element(std::vector<std::map<std::string, std::string>>& scopes) {
        ++p_;  // '<'
        const std::string qname = name();
        std::vector<std::pair<std::string, std::string>> raw;
        std::map<std::string, std::string> decl;
        bool selfClose = false;
        for (;;) {
            const bool hadWs = p_ < t_.size() && isWs(t_[p_]);
            skipWs();
            if (p_ >= t_.size()) fail("unclosed token");
            if (t_[p_] == '>') {
                ++p_;
                break;
            }
            if (t_.substr(p_, 2) == "/>") {
                p_ += 2;
                selfClose = true;
                break;
            }
            if (!hadWs) fail("not well-formed (invalid token)");
            const std::string an = name();
            skipWs();
            if (p_ >= t_.size() || t_[p_] != '=') fail("not well-formed (invalid token)");
            ++p_;
            skipWs();
            if (p_ >= t_.size() || (t_[p_] != '"' && t_[p_] != '\'')) fail("not well-formed (invalid token)");
            const char q = t_[p_++];
            const auto end = t_.find(q, p_);
            if (end == std::string_view::npos) fail("unclosed token");
            const std::string_view rv = t_.substr(p_, end - p_);
            if (rv.find('<') != std::string_view::npos) fail("not well-formed (invalid token)");
            const std::string val = decode(rv, true);
            p_ = end + 1;
            for (const auto& r : raw)
                if (r.first == an) fail("duplicate attribute");
            if (an == "xmlns") decl[""] = val;
            else if (an.rfind("xmlns:", 0) == 0) decl[an.substr(6)] = val;
            raw.emplace_back(an, val);
        }
        scopes.push_back(decl);
        Node n;
        bool ok = true;
        n.tag = resolve(qname, scopes, false, &ok);
        if (!ok) fail("unbound prefix");
        for (const auto& [an, val] : raw) {
            if (an == "xmlns" || an.rfind("xmlns:", 0) == 0) continue;
            const std::string key = resolve(an, scopes, true, &ok);
            if (!ok) fail("unbound prefix");
            n.attrs.emplace_back(key, val);
        }
        if (!selfClose) content(n, qname, scopes);
        scopes.pop_back();
        return n;
    }

    void content(Node& n, const std::string& qname, std::vector<std::map<std::string, std::string>>& scopes) {
        std::string* sink = &n.text;
        for (;;) {
            if (p_ >= t_.size()) fail("no element found");
            if (t_[p_] != '<') {
                const auto lt = t_.find('<', p_);
                const std::size_t end = lt == std::string_view::npos ? t_.size() : lt;
                const std::string_view rawText = t_.substr(p_, end - p_);
                *sink += decode(rawText, false);
                p_ = end;
                continue;
            }
            if (t_.substr(p_, 4) == "<!--") {
                comment();
            } else if (t_.substr(p_, 9) == "<![CDATA[") {
                const auto end = t_.find("]]>", p_ + 9);
                if (end == std::string_view::npos) fail("unclosed CDATA section");
                *sink += std::string(t_.substr(p_ + 9, end - p_ - 9));
                p_ = end + 3;
            } else if (t_.substr(p_, 2) == "<?") {
                pi();
            } else if (t_.substr(p_, 2) == "</") {
                p_ += 2;
                const std::string close = name();
                skipWs();
                if (close != qname) fail("mismatched tag");
                if (p_ >= t_.size() || t_[p_] != '>') fail("not well-formed (invalid token)");
                ++p_;
                return;
            } else {
                n.children.push_back(element(scopes));
                sink = &n.children.back().tail;
            }
        }
    }
};

inline std::optional<Node> parse(std::string_view text, std::string* err) { return Reader(text).run(err); }

}  // namespace mg::repo_check::xml
