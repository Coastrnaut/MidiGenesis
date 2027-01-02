// MGL lexer (MG-148): hand-written, single pass, bounded, with error recovery.
#include "midigenesis/mgl/lexer.h"

#include <algorithm>
#include <charconv>
#include <cstdio>

#include "midigenesis/core/json.h"
#include "midigenesis/mgl/ast.h"

namespace mg::mgl {
namespace {

// Sorted (binary search). MG-152 adds CADENCE, LOCK, MODULATE, VOICING; MG-153 adds INTERVALS, PHRASE, REST, TRANSFORM;
// MG-154 adds DENSITY, IN, INSTRUMENT, MUTE, TO; MG-155 adds ARTICULATION, BEND, CC, CLEAR, LENGTH, NOTE, PATCH, VELOCITY.
const std::vector<std::string> kKeywords = {
    "ARTICULATION", "AT",     "BAR",      "BARS",      "BEAT",     "BEND",     "BPM",       "CADENCE",     "CC",
    "CHANNEL",   "CLEAR",    "COMPOSITION", "DENSITY", "DEVELOPMENT", "ENERGY", "ENGINE",  "FOLLOW",      "FROM",
    "HARMONY",   "IN",       "INSTRUMENT", "INTERVALS", "KEY",    "LENGTH",   "LOCK",      "METER",       "MGL",
    "MODULATE",  "MOTIF",    "MUTE",     "NOTE",      "PARAM",    "PATCH",    "PHRASE",    "PICKUP",      "PPQ",
    "PROGRAM",   "REGISTER", "REST",     "RHYTHM",    "ROLE",     "SECTION",  "SECTIONS",  "TEMPO",       "TENSION",
    "THEME",     "TO",       "TRACK",    "TRANSFORM", "TYPE",     "VARIATION", "VELOCITY", "VOICING"};

bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isAlpha(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
bool isWordStart(char c) { return isAlpha(c) || c == '_'; }
bool isNoteLetter(char c) { return c >= 'A' && c <= 'G'; }
bool isRomanLetter(char c) { return c == 'I' || c == 'V' || c == 'i' || c == 'v'; }  // MG-152: #iv, V7/V

std::string describeByte(unsigned char c) {
    if (c >= 0x21 && c < 0x7F) return std::string("'") + static_cast<char>(c) + "'";
    char buf[16];
    std::snprintf(buf, sizeof buf, "byte 0x%02X", c);
    return buf;
}

class Lexer {
public:
    Lexer(std::string_view src, const LexLimits& limits) : s_(src), limits_(limits), sink_(limits.maxDiagnostics) {}

    LexResult run() {
        if (s_.size() > limits_.maxBytes) {
            sink_.error("mgl.lex.too_large", "source is " + std::to_string(s_.size()) + " bytes; limit is " + std::to_string(limits_.maxBytes),
                        {}, SourceLocation{1, 1, 0}, "split the plan or raise the limit explicitly");
            return finish();
        }
        if (!validateUtf8()) return finish();
        if (s_.substr(0, 3) == "\xEF\xBB\xBF") i_ = 3;  // BOM: not part of any column
        while (!stopped_ && !sink_.full()) {
            skipTrivia();
            if (stopped_ || sink_.full() || i_ >= s_.size()) break;
            token();
        }
        return finish();
    }

private:
    std::string_view s_;
    const LexLimits& limits_;
    DiagnosticSink sink_;
    std::vector<Token> tokens_;
    std::size_t i_ = 0;
    int line_ = 1;
    int col_ = 1;
    bool stopped_ = false;
    std::size_t comments_ = 0;  // MG-156

    SourceLocation here() const { return SourceLocation{line_, col_, i_}; }
    char peek(std::size_t k = 0) const { return i_ + k < s_.size() ? s_[i_ + k] : '\0'; }

    void advance() {
        const auto c = static_cast<unsigned char>(s_[i_]);
        ++i_;
        if (c == '\n') { ++line_; col_ = 1; }
        else if (c == '\r') { if (peek() != '\n') { ++line_; col_ = 1; } }
        else if ((c & 0xC0) != 0x80) { ++col_; }
    }
    void advance(std::size_t n) { while (n-- > 0 && i_ < s_.size()) advance(); }
    void advanceCodePoint() {
        advance();
        while (i_ < s_.size() && (static_cast<unsigned char>(s_[i_]) & 0xC0) == 0x80) advance();
    }

    // MG-2695: source text from `from` for a message, at most `cap` bytes, cut on a code-point boundary, "..." when cut.
    std::string excerpt(std::size_t from, std::size_t to, std::size_t cap) const {
        if (to > s_.size()) to = s_.size();
        if (from > to) from = to;
        std::size_t end = to;
        if (end - from > cap) {
            end = from + cap;
            while (end > from && (static_cast<unsigned char>(s_[end]) & 0xC0) == 0x80) --end;
        }
        return std::string(s_.substr(from, end - from)) + (end < to ? "..." : "");
    }

    LexResult finish() {
        Token eof;
        eof.kind = TokenKind::EndOfInput;
        eof.loc = here();
        tokens_.push_back(eof);
        LexResult r;
        r.tokens = std::move(tokens_);
        r.diagnostics = sink_.take();
        r.comments = comments_;
        return r;
    }

    // Reports every invalid UTF-8 sequence (bounded by the sink) and refuses to tokenize such input.
    bool validateUtf8() {
        bool ok = true;
        int line = 1, col = 1;
        std::size_t i = 0;
        while (i < s_.size()) {
            const auto c = static_cast<unsigned char>(s_[i]);
            std::size_t len = 1;
            if (c >= 0x80) {
                if ((c & 0xE0) == 0xC0) len = 2;
                else if ((c & 0xF0) == 0xE0) len = 3;
                else if ((c & 0xF8) == 0xF0) len = 4;
                else len = 0;
                if (len == 0 || i + len > s_.size() || !isValidUtf8(s_.substr(i, len))) {
                    ok = false;
                    sink_.error("mgl.lex.invalid_utf8", "invalid UTF-8 sequence starting with " + describeByte(c), {}, SourceLocation{line, col, i},
                                "save the file as UTF-8");
                    if (sink_.full()) return false;
                    len = 1;
                }
            }
            if (c == '\n' || (c == '\r' && (i + 1 >= s_.size() || s_[i + 1] != '\n'))) { ++line; col = 1; }
            else if (c != '\r') ++col;
            i += len;
        }
        return ok;
    }

    void skipTrivia() {
        while (i_ < s_.size()) {
            const char c = peek();
            if (c == ' ' || c == '\t' || c == '\n' || c == '\r') { advance(); continue; }
            if (c == '/' && peek(1) == '/') {
                ++comments_;
                while (i_ < s_.size() && peek() != '\n' && peek() != '\r') advance();
                continue;
            }
            if (c == '/' && peek(1) == '*') {
                ++comments_;
                const SourceLocation start = here();
                advance(2);
                bool closed = false;
                while (i_ < s_.size()) {
                    if (peek() == '*' && peek(1) == '/') { advance(2); closed = true; break; }
                    advance();
                }
                if (!closed) {
                    sink_.error("mgl.lex.unterminated_comment", "block comment is not closed", {}, start, "add */ (block comments do not nest)");
                }
                continue;
            }
            break;
        }
    }

    bool push(Token t) {
        if (tokens_.size() >= limits_.maxTokens) {
            sink_.error("mgl.lex.too_many_tokens", "more than " + std::to_string(limits_.maxTokens) + " tokens", {}, t.loc,
                        "split the plan into smaller documents");
            stopped_ = true;
            return false;
        }
        tokens_.push_back(std::move(t));
        return true;
    }

    void simple(TokenKind k, std::size_t len) {
        Token t;
        t.kind = k;
        t.loc = here();
        t.text = std::string(s_.substr(i_, len));
        advance(len);
        push(std::move(t));
    }

    void token() {
        const char c = peek();
        switch (c) {
            case '{': simple(TokenKind::LBrace, 1); return;
            case '}': simple(TokenKind::RBrace, 1); return;
            case '[': simple(TokenKind::LBracket, 1); return;
            case ']': simple(TokenKind::RBracket, 1); return;
            case ';': simple(TokenKind::Semicolon, 1); return;
            case ',': simple(TokenKind::Comma, 1); return;
            case '|': simple(TokenKind::Pipe, 1); return;
            case '=': simple(TokenKind::Equals, 1); return;
            case '"': stringLiteral(); return;
            default: break;
        }
        if (c == '.' && peek(1) == '.') { simple(TokenKind::DotDot, 2); return; }
        if (isDigit(c) || (c == '-' && isDigit(peek(1)))) { numberLiteral(); return; }
        if (isWordStart(c) || (c == '#' && isRomanLetter(peek(1)))) { word(); return; }
        const auto uc = static_cast<unsigned char>(c);
        if (uc >= 0x80) {  // MG-2695: the message quotes the character and its code point
            const SourceLocation at = here();
            advanceCodePoint();
            const std::string ch(s_.substr(at.offset, i_ - at.offset));
            std::uint32_t cp = 0;
            const std::size_t n = ch.size();
            if (n >= 2 && n <= 4) {
                cp = static_cast<unsigned char>(ch[0]) & (n == 2 ? 0x1F : n == 3 ? 0x0F : 0x07);
                for (std::size_t k = 1; k < n; ++k) cp = (cp << 6) | (static_cast<unsigned char>(ch[k]) & 0x3F);
            }
            char code[16];
            std::snprintf(code, sizeof code, "U+%04X", static_cast<unsigned>(cp));
            // MG-2348: a pasted sharp, flat or natural sign gets its ASCII spelling as the hint; code, message and place stay.
            const char* hint = cp == 0x266F   ? "write the sharp as '#', as in F#4"
                               : cp == 0x266D ? "write the flat as 'b', as in Bb3"
                               : cp == 0x266E ? "MGL has no natural sign; write the plain letter, as in F4"
                                              : "names and keywords are ASCII; put free text in a quoted string";
            sink_.error("mgl.lex.non_ascii", "non-ASCII character '" + ch + "' (" + code + ") outside a string or comment", {}, at, hint);
            return;
        }
        std::string hint = "remove it";
        if (c == '$' || c == '`' || c == '\\' || c == '&' || c == '<' || c == '>' || c == '!') hint = "MGL has no expressions, paths or shell syntax";
        else if (c == '#') hint = "comments start with // ; '#' is only valid inside a pitch or chord such as F#4";
        else if (c == '/') hint = "use // for comments; '/' appears only inside fractions (1/4) and slash chords (C/E)";
        sink_.error("mgl.lex.unexpected_char", "unexpected character " + describeByte(uc), {}, here(), hint);
        advance();
    }

    // Consumes up to 18 digits; reports more (keeps consuming). Returns digit count.
    std::size_t digits(std::string& out, bool& tooLong) {
        std::size_t n = 0;
        while (isDigit(peek())) {
            if (n < 18) out.push_back(peek());
            else tooLong = true;
            ++n;
            advance();
        }
        return n;
    }

    void numberLiteral() {
        Token t;
        t.loc = here();
        const std::size_t start = i_;
        bool tooLong = false;
        std::string intPart;
        const bool negative = peek() == '-';
        if (negative) advance();
        digits(intPart, tooLong);
        t.kind = TokenKind::Integer;
        if (peek() == '/' && isDigit(peek(1))) {
            t.kind = TokenKind::Fraction;
            advance();
            std::string den;
            digits(den, tooLong);
            std::size_t dots = 0;
            while (peek(dots) == '.') ++dots;
            if (dots > 0 && !isDigit(peek(dots))) advance(dots);
            if (peek() == 't') {
                advance();
                std::string a, b;
                digits(a, tooLong);
                if (!a.empty() && peek() == ':' && isDigit(peek(1))) { advance(); digits(b, tooLong); }
            }
        } else if (peek() == '.' && isDigit(peek(1))) {
            t.kind = TokenKind::Decimal;
            advance();
            std::string frac;
            digits(frac, tooLong);
        }
        t.text = std::string(s_.substr(start, i_ - start));
        // A number glued to letters or more punctuation-free characters is malformed (e.g. 12abc, 1/4x).
        if (isWordStart(peek()) || isDigit(peek()) || peek() == ':' || (peek() == '/' && t.kind == TokenKind::Fraction)) {
            const SourceLocation loc = t.loc;
            while (isWordStart(peek()) || isDigit(peek()) || peek() == ':' || peek() == '/' || peek() == '.') advance();
            sink_.error("mgl.lex.malformed_number", "malformed number '" + clip(s_.substr(start, i_ - start)) + "'", {}, loc,
                        "numbers are 128, 0.35, 4/4 or durations like 1/8. and 1/8t3:2");
            return;
        }
        if (tooLong) {
            sink_.error("mgl.lex.number_too_long", "number '" + clip(t.text) + "' has more than 18 digits", {}, t.loc);
            return;
        }
        if (negative && t.kind == TokenKind::Fraction) {
            sink_.error("mgl.lex.malformed_number", "fractions cannot be negative", {}, t.loc);
            return;
        }
        if (t.kind == TokenKind::Integer) {
            std::from_chars(t.text.data(), t.text.data() + t.text.size(), t.intValue);
            t.number = static_cast<double>(t.intValue);
        } else if (t.kind == TokenKind::Decimal) {
            std::from_chars(t.text.data(), t.text.data() + t.text.size(), t.number);
        }
        push(std::move(t));
    }

    void word() {
        Token t;
        t.loc = here();
        const std::size_t start = i_;
        bool symbol = false;
        while (i_ < s_.size()) {
            const char c = peek();
            if (isAlpha(c) || isDigit(c) || c == '_') { advance(); continue; }
            if (c == '#' || c == '+' || c == '(' || c == ')') { symbol = true; advance(); continue; }
            if (c == '/' && (isNoteLetter(peek(1)) || isRomanLetter(peek(1)))) { symbol = true; advance(); continue; }
            if (c == '-' && isDigit(peek(1))) { symbol = true; advance(); continue; }
            break;
        }
        t.text = std::string(s_.substr(start, i_ - start));
        if (t.text.size() > limits_.maxWordLength) {
            sink_.error("mgl.lex.word_too_long", "word '" + excerpt(start, i_, 256) + "' is " + std::to_string(t.text.size()) + " characters; limit is " +
                                                     std::to_string(limits_.maxWordLength), {}, t.loc);
            return;
        }
        if (!symbol && isKeyword(t.text)) t.kind = TokenKind::Keyword;
        else if (symbol) t.kind = TokenKind::Symbol;
        else t.kind = TokenKind::Identifier;
        push(std::move(t));
    }

    static int hexValue(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }

    static void appendUtf8(std::string& out, std::uint32_t cp) {
        if (cp < 0x80) out.push_back(static_cast<char>(cp));
        else if (cp < 0x800) { out.push_back(static_cast<char>(0xC0 | (cp >> 6))); out.push_back(static_cast<char>(0x80 | (cp & 0x3F))); }
        else if (cp < 0x10000) {
            out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }

    void stringLiteral() {
        Token t;
        t.kind = TokenKind::String;
        t.loc = here();
        advance();  // opening quote
        bool bad = false, tooLongReported = false;
        while (true) {
            if (i_ >= s_.size() || peek() == '\n' || peek() == '\r') {
                sink_.error("mgl.lex.unterminated_string", "string literal '" + excerpt(t.loc.offset, i_, 64) + "' is not closed on this line", {}, t.loc,
                            "add the closing \" (strings cannot span lines; use \\n)");
                return;
            }
            const char c = peek();
            if (c == '"') { advance(); break; }
            const SourceLocation at = here();
            // MG-2695: the escape as written, from the backslash to its closing brace when that is near on the line
            const auto escapeText = [&] {
                std::size_t e = i_;
                for (std::size_t k = i_; k < s_.size() && k < i_ + 8 && s_[k] != '\n' && s_[k] != '\r' && s_[k] != '"'; ++k)
                    if (s_[k] == '}') { e = k + 1; break; }
                return excerpt(at.offset, e, 32);
            };
            const auto escapeEnd = [&] {  // one code point after the backslash
                std::size_t e = i_ < s_.size() && s_[i_] != '\n' && s_[i_] != '\r' ? i_ + 1 : i_;
                while (e < s_.size() && (static_cast<unsigned char>(s_[e]) & 0xC0) == 0x80) ++e;
                return e;
            };
            if (c == '\\') {
                advance();
                const char e = peek();
                if (e == 'n') { t.text.push_back('\n'); advance(); }
                else if (e == 't') { t.text.push_back('\t'); advance(); }
                else if (e == 'r') { t.text.push_back('\r'); advance(); }
                else if (e == '"') { t.text.push_back('"'); advance(); }
                else if (e == '\\') { t.text.push_back('\\'); advance(); }
                else if (e == 'u' && peek(1) == '{') {
                    advance(2);
                    std::uint32_t cp = 0;
                    int n = 0;
                    while (hexValue(peek()) >= 0 && n < 7) { cp = cp * 16 + static_cast<std::uint32_t>(hexValue(peek())); ++n; advance(); }
                    if (peek() == '}' && n >= 1 && n <= 6 && cp != 0 && cp <= 0x10FFFF && !(cp >= 0xD800 && cp <= 0xDFFF)) {
                        advance();
                        appendUtf8(t.text, cp);
                    } else {
                        bad = true;
                        sink_.error("mgl.lex.invalid_escape", "invalid unicode escape '" + escapeText() + "'", {}, at, "use \\u{XXXX} with 1-6 hex digits naming a non-zero scalar value");
                        if (peek() == '}') advance();
                    }
                } else {
                    bad = true;
                    sink_.error("mgl.lex.invalid_escape", "unknown escape sequence '" + excerpt(at.offset, escapeEnd(), 8) + "'", {}, at, "valid escapes: \\n \\t \\r \\\" \\\\ \\u{XXXX}");
                    if (i_ < s_.size() && peek() != '\n' && peek() != '\r') advanceCodePoint();
                }
            } else if (static_cast<unsigned char>(c) < 0x20 || c == 0x7F) {
                bad = true;
                sink_.error("mgl.lex.control_char", "control character inside string", {}, at, "use an escape such as \\t");
                advance();
            } else {
                const std::size_t from = i_;
                advanceCodePoint();
                t.text.append(s_.substr(from, i_ - from));
            }
            if (t.text.size() > limits_.maxStringBytes && !tooLongReported) {
                tooLongReported = true;
                bad = true;
                sink_.error("mgl.lex.string_too_long", "string literal exceeds " + std::to_string(limits_.maxStringBytes) + " bytes", {}, t.loc);
            }
            if (sink_.full()) return;
        }
        if (!bad) push(std::move(t));
    }

    static std::string clip(std::string_view s) { return s.size() > 40 ? std::string(s.substr(0, 40)) + "..." : std::string(s); }
};

}  // namespace

LexResult lex(std::string_view source, const LexLimits& limits) { return Lexer(source, limits).run(); }

const std::vector<std::string>& keywords() { return kKeywords; }

bool isKeyword(std::string_view word) { return std::binary_search(kKeywords.begin(), kKeywords.end(), word); }

const char* tokenKindName(TokenKind k) {
    switch (k) {
        case TokenKind::Keyword: return "Keyword";
        case TokenKind::Identifier: return "Identifier";
        case TokenKind::Symbol: return "Symbol";
        case TokenKind::Integer: return "Integer";
        case TokenKind::Decimal: return "Decimal";
        case TokenKind::Fraction: return "Fraction";
        case TokenKind::String: return "String";
        case TokenKind::LBrace: return "LBrace";
        case TokenKind::RBrace: return "RBrace";
        case TokenKind::LBracket: return "LBracket";
        case TokenKind::RBracket: return "RBracket";
        case TokenKind::Semicolon: return "Semicolon";
        case TokenKind::Comma: return "Comma";
        case TokenKind::Pipe: return "Pipe";
        case TokenKind::Equals: return "Equals";
        case TokenKind::DotDot: return "DotDot";
        case TokenKind::EndOfInput: return "EndOfInput";
    }
    return "?";
}

std::string dumpTokens(const std::vector<Token>& tokens) {
    std::string out;
    for (const auto& t : tokens) {
        out += std::to_string(t.loc.line) + ":" + std::to_string(t.loc.column) + " " + tokenKindName(t.kind);
        if (t.kind == TokenKind::String) out += " " + Json(t.text).dump();
        else if (t.kind != TokenKind::EndOfInput) out += " " + t.text;
        out += "\n";
    }
    return out;
}

}  // namespace mg::mgl
