// The reproducibility lint scanner (MG-959b): studio.py lint_experiment / lint_file / dotted read from a Python token
// stream instead of the ast. See op_lint.h.
//
// Tokenizer (T010): names, numbers, operators, strings (prefixes r/u/b/f, triple quotes, escapes decoded for the
// constant value), comments, line continuations and logical newlines (only outside brackets). The expressions inside an
// f-string's replacement fields (and its nested format specs) are tokenized too, between FOpen and FClose, because
// ast.walk visits them.
// Shapes (T011): import statements (the modules, as ast.Import / ast.ImportFrom), calls with the dotted name of their
// function (studio.py `dotted`: a Name, or attributes over a Name; any other base gives "" so `f().x` is ".x"), their
// positional argument count (ast.Call.args, starred included) and whether the first one is a str constant (with its
// value), and the iterables of `for` statements and comprehensions.
// Rules (T012) and the repository domain (T013) follow lint_file line by line.
#include "op_lint.h"

#include "files.h"
#include "run.h"

#include "midigenesis/core/platform.h"

#include <algorithm>
#include <set>
#include <stdexcept>

namespace mgevidence::op {

namespace {

// ----------------------------------------------------------------------------------------------------- tokenizer

enum class T { Name, Op, Str, Num, Newline, FOpen, FClose };

struct Tok {
    T type;
    std::string text;
    int line = 0;
    bool strConst = false;  // a str literal (not f, not bytes)
    std::string value;      // the decoded value of a str literal
};

bool identStart(unsigned char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c >= 0x80; }
bool identChar(unsigned char c) { return identStart(c) || (c >= '0' && c <= '9'); }
bool digit(unsigned char c) { return c >= '0' && c <= '9'; }

void appendUtf8(std::string& out, unsigned long cp) {
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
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

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// The value of a non-raw str literal body (Python's escape sequences; an unknown escape keeps its backslash).
std::string decodeEscapes(const std::string& b) {
    std::string out;
    for (std::size_t i = 0; i < b.size(); ++i) {
        if (b[i] != '\\' || i + 1 >= b.size()) {
            out.push_back(b[i]);
            continue;
        }
        const char c = b[++i];
        switch (c) {
            case '\n': break;
            case '\\': out.push_back('\\'); break;
            case '\'': out.push_back('\''); break;
            case '"': out.push_back('"'); break;
            case 'a': out.push_back('\a'); break;
            case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break;
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            case 'v': out.push_back('\v'); break;
            case 'x':
            case 'u':
            case 'U': {
                const std::size_t want = c == 'x' ? 2 : c == 'u' ? 4 : 8;
                unsigned long cp = 0;
                std::size_t k = 0;
                for (; k < want && i + 1 + k < b.size() && hexValue(b[i + 1 + k]) >= 0; ++k)
                    cp = cp * 16 + static_cast<unsigned long>(hexValue(b[i + 1 + k]));
                if (k != want) throw std::runtime_error("truncated \\" + std::string(1, c) + " escape");
                appendUtf8(out, cp);
                i += want;
                break;
            }
            default:
                if (c >= '0' && c <= '7') {
                    unsigned long cp = static_cast<unsigned long>(c - '0');
                    for (int k = 0; k < 2 && i + 1 < b.size() && b[i + 1] >= '0' && b[i + 1] <= '7'; ++k)
                        cp = cp * 8 + static_cast<unsigned long>(b[++i] - '0');
                    appendUtf8(out, cp);
                } else {
                    out.push_back('\\');
                    out.push_back(c);
                }
        }
    }
    return out;
}

int countNewlines(const std::string& s, std::size_t from, std::size_t to) {
    return static_cast<int>(std::count(s.begin() + static_cast<std::ptrdiff_t>(from),
                                       s.begin() + static_cast<std::ptrdiff_t>(std::min(to, s.size())), '\n'));
}

class Tokenizer {
public:
    Tokenizer(const std::string& src, int firstLine, bool nested, std::vector<Tok>& out)
        : s_(src), line_(firstLine), nested_(nested), out_(out) {}

    void run() {
        if (s_.compare(0, 3, "\xEF\xBB\xBF") == 0) i_ = 3;
        while (i_ < s_.size()) {
            const unsigned char c = static_cast<unsigned char>(s_[i_]);
            if (c == '\n') {
                if (depth_ == 0 && !nested_ && !out_.empty() && out_.back().type != T::Newline)
                    out_.push_back({T::Newline, "", line_});
                ++line_;
                ++i_;
            } else if (c == '#') {
                while (i_ < s_.size() && s_[i_] != '\n') ++i_;
            } else if (c == '\\' && i_ + 1 < s_.size() && s_[i_ + 1] == '\n') {
                i_ += 2;
                ++line_;
            } else if (c == ' ' || c == '\t' || c == '\f' || c == '\v' || c == '\r') {
                ++i_;
            } else if (identStart(c)) {
                const std::size_t b = i_;
                while (i_ < s_.size() && identChar(static_cast<unsigned char>(s_[i_]))) ++i_;
                std::string word = s_.substr(b, i_ - b);
                if (i_ < s_.size() && (s_[i_] == '\'' || s_[i_] == '"') && stringPrefix(word)) str(word);
                else out_.push_back({T::Name, word, line_});
            } else if (digit(c) || (c == '.' && i_ + 1 < s_.size() && digit(static_cast<unsigned char>(s_[i_ + 1])))) {
                const std::size_t b = i_;
                const bool hex = c == '0' && i_ + 1 < s_.size() && (s_[i_ + 1] == 'x' || s_[i_ + 1] == 'X');
                while (i_ < s_.size()) {
                    const unsigned char d = static_cast<unsigned char>(s_[i_]);
                    if (identChar(d) || d == '.') ++i_;
                    else if ((d == '+' || d == '-') && !hex && (s_[i_ - 1] == 'e' || s_[i_ - 1] == 'E')) ++i_;
                    else break;
                }
                out_.push_back({T::Num, s_.substr(b, i_ - b), line_});
            } else if (c == '\'' || c == '"') {
                str("");
            } else {
                op();
            }
        }
        if (depth_ != 0) throw std::runtime_error("unbalanced brackets");
    }

private:
    static bool stringPrefix(const std::string& w) {
        std::string l;
        for (char ch : w) l.push_back(static_cast<char>(ch >= 'A' && ch <= 'Z' ? ch - 'A' + 'a' : ch));
        static const std::set<std::string> prefixes = {"r", "u", "b", "f", "br", "rb", "fr", "rf"};
        return prefixes.count(l) > 0;
    }

    void op() {
        static const char* const three[] = {"**=", "//=", ">>=", "<<=", "..."};
        static const char* const two[] = {"**", "//", "<<", ">>", "<=", ">=", "==", "!=", "->", ":=", "+=", "-=",
                                          "*=", "/=", "%=", "&=", "|=", "^=", "@="};
        for (const char* t : three)
            if (s_.compare(i_, 3, t) == 0) {
                out_.push_back({T::Op, t, line_});
                i_ += 3;
                return;
            }
        for (const char* t : two)
            if (s_.compare(i_, 2, t) == 0) {
                out_.push_back({T::Op, t, line_});
                i_ += 2;
                return;
            }
        const char c = s_[i_++];
        if (c == '(' || c == '[' || c == '{') ++depth_;
        if (c == ')' || c == ']' || c == '}') {
            if (--depth_ < 0) throw std::runtime_error("unbalanced brackets");
        }
        out_.push_back({T::Op, std::string(1, c), line_});
    }

    void str(const std::string& prefix) {
        bool raw = false, bytes = false, f = false;
        for (char ch : prefix) {
            raw = raw || ch == 'r' || ch == 'R';
            bytes = bytes || ch == 'b' || ch == 'B';
            f = f || ch == 'f' || ch == 'F';
        }
        const char q = s_[i_];
        const bool triple = s_.compare(i_, 3, std::string(3, q)) == 0;
        const std::size_t open = triple ? 3 : 1;
        const int startLine = line_;
        std::size_t j = i_ + open;
        const std::size_t bodyStart = j;
        for (;;) {
            if (j >= s_.size()) throw std::runtime_error("unterminated string literal (line " + std::to_string(startLine) + ")");
            const char ch = s_[j];
            if (ch == '\\') {
                if (j + 1 < s_.size() && s_[j + 1] == '\n') ++line_;
                j += 2;
                continue;
            }
            if (ch == '\n') {
                if (!triple) throw std::runtime_error("unterminated string literal (line " + std::to_string(startLine) + ")");
                ++line_;
            }
            if (ch == q && (!triple || s_.compare(j, 3, std::string(3, q)) == 0)) break;
            ++j;
        }
        const std::string body = s_.substr(bodyStart, j - bodyStart);
        i_ = j + open;
        Tok t{T::Str, prefix + std::string(open, q) + body + std::string(open, q), startLine};
        t.strConst = !bytes && !f;
        if (t.strConst) t.value = raw ? body : decodeEscapes(body);
        out_.push_back(t);
        if (f) fields(body, 0, body.size(), startLine);
    }

    // The replacement fields of an f-string body (or of a nested format spec) in [from, to).
    void fields(const std::string& body, std::size_t from, std::size_t to, int startLine) {
        std::size_t j = from;
        while (j < to) {
            if (body[j] == '{' && j + 1 < to && body[j + 1] == '{') {
                j += 2;
            } else if (body[j] == '{') {
                j = field(body, j + 1, to, startLine);
            } else {
                ++j;
            }
        }
    }

    static std::size_t skipQuoted(const std::string& b, std::size_t k, std::size_t to) {
        const char q = b[k];
        const bool triple = b.compare(k, 3, std::string(3, q)) == 0;
        std::size_t j = k + (triple ? 3 : 1);
        while (j < to) {
            if (b[j] == '\\') {
                j += 2;
                continue;
            }
            if (b[j] == q && (!triple || b.compare(j, 3, std::string(3, q)) == 0)) return j + (triple ? 3 : 1);
            ++j;
        }
        return to;
    }

    // One replacement field starting after its '{'; returns the index after its closing '}'.
    std::size_t field(const std::string& b, std::size_t k, std::size_t to, int startLine) {
        int depth = 0;
        std::size_t j = k, exprEnd = std::string::npos;
        while (j < to) {
            const char c = b[j];
            if (c == '\'' || c == '"') {
                j = skipQuoted(b, j, to);
                continue;
            }
            if (c == '(' || c == '[' || c == '{') ++depth;
            else if ((c == ')' || c == ']') && depth > 0) --depth;
            else if (c == '}' && depth > 0) --depth;
            else if (depth == 0 && (c == '}' || c == ':' || (c == '!' && (j + 1 >= to || b[j + 1] != '=')))) break;
            else if (depth == 0 && c == '=' && exprEnd == std::string::npos && (j + 1 >= to || b[j + 1] != '=') &&
                     j > k && b[j - 1] != '=' && b[j - 1] != '!' && b[j - 1] != '<' && b[j - 1] != '>')
                exprEnd = j;  // self-documenting `expr=`
            ++j;
        }
        if (exprEnd == std::string::npos) exprEnd = j;
        out_.push_back({T::FOpen, "{", startLine + countNewlines(b, 0, k)});
        // a named string: Tokenizer keeps a reference to its source, so a temporary would dangle in run()
        const std::string expr = b.substr(k, exprEnd - k);
        Tokenizer sub(expr, startLine + countNewlines(b, 0, k), true, out_);
        sub.run();
        out_.push_back({T::FClose, "}", startLine + countNewlines(b, 0, j)});
        if (j < to && b[j] == '!') {
            while (j < to && b[j] != ':' && b[j] != '}') ++j;
        }
        if (j < to && b[j] == ':') {  // the format spec, which may hold nested fields
            const std::size_t spec = j + 1;
            int d = 0;
            for (++j; j < to; ++j) {
                if (b[j] == '{') ++d;
                else if (b[j] == '}' && d-- == 0) break;
            }
            fields(b, spec, j, startLine);
        }
        return j + 1;
    }

    const std::string& s_;
    std::size_t i_ = 0;
    int line_;
    int depth_ = 0;
    bool nested_;
    std::vector<Tok>& out_;
};

std::string universalNewlines(const std::string& in) {
    std::string out;
    out.reserve(in.size());
    for (std::size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '\r') {
            out.push_back('\n');
            if (i + 1 < in.size() && in[i + 1] == '\n') ++i;
        } else {
            out.push_back(in[i]);
        }
    }
    return out;
}

std::vector<Tok> tokenize(const std::string& text) {
    std::vector<Tok> toks;
    const std::string src = universalNewlines(text);
    Tokenizer(src, 1, false, toks).run();
    return toks;
}

// -------------------------------------------------------------------------------------------------------- shapes

const std::set<std::string>& keywords() {
    static const std::set<std::string> k = {"and",    "as",     "assert", "async",  "await",  "break",    "class",
                                            "continue", "def",  "del",    "elif",   "else",   "except",   "finally",
                                            "for",    "from",   "global", "if",     "import", "in",       "is",
                                            "lambda", "nonlocal", "not",  "or",     "pass",   "raise",    "return",
                                            "try",    "while",  "with",   "yield"};
    return k;
}

bool isName(const Tok& t, const char* s) { return t.type == T::Name && t.text == s; }
bool isOp(const Tok& t, const char* s) { return t.type == T::Op && t.text == s; }
bool opener(const Tok& t) { return t.type == T::FOpen || (t.type == T::Op && (t.text == "(" || t.text == "[" || t.text == "{")); }
bool closer(const Tok& t) { return t.type == T::FClose || (t.type == T::Op && (t.text == ")" || t.text == "]" || t.text == "}")); }

struct Call {
    std::string name;  // studio.py dotted(n.func)
    int line = 0;
    int positional = 0;
    bool firstStrConst = false;
    std::string firstValue;
};

struct Import {
    int line = 0;
    bool from = false;
    std::vector<std::string> modules;  // ast.Import names; ImportFrom: [module or ""]
};

struct Shapes {
    std::vector<Call> calls;
    std::vector<Import> imports;
    std::vector<int> setIterLines;  // `for` / comprehension over a set display, set comprehension, set() or frozenset()
};

class ShapeReader {
public:
    explicit ShapeReader(const std::vector<Tok>& t) : t_(t), match_(t.size(), 0), depth_(t.size(), 0) {
        std::vector<std::size_t> stack;
        for (std::size_t i = 0; i < t_.size(); ++i) {
            depth_[i] = static_cast<int>(stack.size());
            if (opener(t_[i])) {
                stack.push_back(i);
            } else if (closer(t_[i])) {
                if (stack.empty()) throw std::runtime_error("unbalanced brackets");
                match_[stack.back()] = i;
                match_[i] = stack.back();
                stack.pop_back();
                depth_[i] = static_cast<int>(stack.size());
            }
        }
        if (!stack.empty()) throw std::runtime_error("unbalanced brackets");
    }

    Shapes read() {
        Shapes s;
        imports(s);
        calls(s);
        iters(s);
        return s;
    }

private:
    bool statementStart(std::size_t i) const {
        if (i == 0) return true;
        const Tok& p = t_[i - 1];
        return p.type == T::Newline || isOp(p, ";") || (isOp(p, ":") && depth_[i - 1] == 0);
    }

    // a dotted name Name(.Name)* at j; returns it and moves j past it ("" when there is none)
    std::string dottedName(std::size_t& j) const {
        std::string m;
        if (j >= t_.size() || t_[j].type != T::Name) return m;
        m = t_[j++].text;
        while (j + 1 < t_.size() && isOp(t_[j], ".") && t_[j + 1].type == T::Name) {
            m += "." + t_[j + 1].text;
            j += 2;
        }
        return m;
    }

    void imports(Shapes& s) const {
        for (std::size_t i = 0; i < t_.size(); ++i) {
            if (!statementStart(i)) continue;
            if (isName(t_[i], "import")) {
                Import im{t_[i].line, false, {}};
                std::size_t j = i + 1;
                for (;;) {
                    const std::string m = dottedName(j);
                    if (m.empty()) break;
                    im.modules.push_back(m);
                    if (j + 1 < t_.size() && isName(t_[j], "as")) j += 2;
                    if (j < t_.size() && isOp(t_[j], ",")) ++j;
                    else break;
                }
                s.imports.push_back(im);
            } else if (isName(t_[i], "from")) {
                std::size_t j = i + 1;
                while (j < t_.size() && (isOp(t_[j], ".") || isOp(t_[j], "..."))) ++j;
                std::string m;
                if (j < t_.size() && !isName(t_[j], "import")) m = dottedName(j);
                if (j < t_.size() && isName(t_[j], "import")) s.imports.push_back({t_[i].line, true, {m}});
            }
        }
    }

    struct Chain {
        bool active = false;
        std::string d;
        int start = 0;
    };
    struct Frame {
        char kind;  // c call, s subscript, g group/list/display, f f-string field
        Chain saved;
        int startLine;
        std::size_t call;      // index into calls (kind c)
        std::size_t segStart;  // first token of the current argument (kind c)
        std::size_t prev;      // kind f: the token before the field
    };

    void segment(Call& c, std::size_t a, std::size_t b) const {
        if (a >= b) return;
        if (isOp(t_[a], "**")) return;
        if (t_[a].type == T::Name && a + 1 < b && isOp(t_[a + 1], "=")) return;  // keyword argument
        if (++c.positional != 1) return;
        while (b - a >= 2 && isOp(t_[a], "(") && match_[a] == b - 1) {  // ("text") is still the constant
            ++a;
            --b;
        }
        if (a >= b) return;
        std::string v;
        for (std::size_t k = a; k < b; ++k) {
            if (t_[k].type != T::Str || !t_[k].strConst) return;
            v += t_[k].value;
        }
        c.firstStrConst = true;
        c.firstValue = v;
    }

    void calls(Shapes& s) const {
        std::vector<Frame> frames;
        Chain cur;
        std::size_t prev = static_cast<std::size_t>(-1);
        auto prevIs = [&](auto pred) { return prev != static_cast<std::size_t>(-1) && pred(t_[prev]); };
        for (std::size_t i = 0; i < t_.size(); ++i) {
            const Tok& tk = t_[i];
            switch (tk.type) {
                case T::Name:
                    if (tk.text == "True" || tk.text == "False" || tk.text == "None") {
                        cur = {true, "", tk.line};
                    } else if (keywords().count(tk.text)) {
                        cur.active = false;
                    } else if (cur.active && prevIs([](const Tok& p) { return isOp(p, "."); })) {
                        cur.d += "." + tk.text;
                    } else if (prevIs([](const Tok& p) { return isName(p, "def") || isName(p, "class"); })) {
                        cur.active = false;
                    } else {
                        cur = {true, tk.text, tk.line};
                    }
                    break;
                case T::Num: cur = {true, "", tk.line}; break;
                case T::Str:
                    if (!(cur.active && prevIs([](const Tok& p) { return p.type == T::Str; }))) cur = {true, "", tk.line};
                    break;
                case T::Newline: cur.active = false; break;
                case T::FOpen:
                    frames.push_back({'f', cur, tk.line, 0, 0, prev});
                    cur.active = false;
                    break;
                case T::FClose: {
                    if (frames.empty()) break;
                    const Frame f = frames.back();
                    frames.pop_back();
                    cur = f.saved;
                    prev = f.prev;
                    continue;  // the string stays the previous token
                }
                case T::Op: {
                    const bool trailer = cur.active && !prevIs([](const Tok& p) { return isOp(p, "."); });
                    if (tk.text == "(" && trailer) {
                        s.calls.push_back({cur.d, cur.start, 0, false, {}});
                        frames.push_back({'c', cur, tk.line, s.calls.size() - 1, i + 1, 0});
                        cur.active = false;
                    } else if (tk.text == "[" && trailer) {
                        frames.push_back({'s', cur, tk.line, 0, 0, 0});
                        cur.active = false;
                    } else if (tk.text == "(" || tk.text == "[" || tk.text == "{") {
                        frames.push_back({'g', cur, tk.line, 0, 0, 0});
                        cur.active = false;
                    } else if (tk.text == ")" || tk.text == "]" || tk.text == "}") {
                        if (frames.empty()) break;
                        const Frame f = frames.back();
                        frames.pop_back();
                        if (f.kind == 'c') segment(s.calls[f.call], f.segStart, i);
                        cur = {true, "", f.kind == 'g' ? f.startLine : f.saved.start};
                    } else if (tk.text == ",") {
                        if (!frames.empty() && frames.back().kind == 'c') {
                            segment(s.calls[frames.back().call], frames.back().segStart, i);
                            frames.back().segStart = i + 1;
                        }
                        cur.active = false;
                    } else if (tk.text != ".") {
                        cur.active = false;
                    }
                    break;
                }
            }
            prev = i;
        }
    }

    void iters(Shapes& s) const {
        const std::size_t n = t_.size();
        for (std::size_t i = 0; i < n; ++i) {
            if (!isName(t_[i], "for")) continue;
            const bool statement = depth_[i] == 0;
            if (statement && i > 0 && isName(t_[i - 1], "async")) continue;  // ast.AsyncFor is not ast.For
            std::size_t k = i + 1;
            while (k < n && !isName(t_[k], "in")) {
                if (closer(t_[k]) || t_[k].type == T::Newline) break;
                k = opener(t_[k]) ? match_[k] + 1 : k + 1;
            }
            if (k >= n || !isName(t_[k], "in")) continue;
            const std::size_t j = k + 1;
            std::size_t e = j;
            while (e < n) {
                const Tok& x = t_[e];
                if (closer(x) || x.type == T::Newline) break;
                if (statement && isOp(x, ":")) break;
                if (!statement && (isName(x, "for") || isName(x, "if") || isName(x, "async"))) break;
                e = opener(x) ? match_[e] + 1 : e + 1;
            }
            if (j >= e) continue;
            bool set = false;
            if (isOp(t_[j], "{") && match_[j] == e - 1 && e - j > 2) {
                set = !isOp(t_[j + 1], "**");
                for (std::size_t q = j + 1; set && q < e - 1; q = opener(t_[q]) ? match_[q] + 1 : q + 1)
                    if (isOp(t_[q], ":")) set = false;  // a dict display or comprehension
            } else if (t_[j].type == T::Name && (t_[j].text == "set" || t_[j].text == "frozenset") && j + 1 < e &&
                       isOp(t_[j + 1], "(") && match_[j + 1] == e - 1) {
                set = true;
            }
            if (set) s.setIterLines.push_back(statement ? t_[i].line : t_[j].line);
        }
    }

    const std::vector<Tok>& t_;
    std::vector<std::size_t> match_;
    std::vector<int> depth_;
};

// ------------------------------------------------------------------------------------------ repository domain

std::string fold(const std::string& s) {
    std::string o = s;
    if constexpr (mg::platform::kCaseInsensitiveFileNames) {
        for (char& c : o)
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return o;
}

// PurePath.is_relative_to: component prefix (case-insensitive where file names are)
bool relativeTo(const fs::path& p, const fs::path& base) {
    std::vector<std::string> a, b;
    for (const auto& c : p)
        if (!c.empty()) a.push_back(fold(pathToUtf8(c)));
    for (const auto& c : base)
        if (!c.empty()) b.push_back(fold(pathToUtf8(c)));
    return b.size() <= a.size() && std::equal(b.begin(), b.end(), a.begin());
}

bool inListed(const fs::path& p, const std::vector<fs::path>& listed) {
    return std::any_of(listed.begin(), listed.end(), [&](const fs::path& l) { return run::samePath(p, l); });
}

std::vector<std::string> splitDots(const std::string& s) {
    std::vector<std::string> parts;
    std::size_t b = 0;
    for (;;) {
        const std::size_t d = s.find('.', b);
        parts.push_back(s.substr(b, d == std::string::npos ? std::string::npos : d - b));
        if (d == std::string::npos) return parts;
        b = d + 1;
    }
}

std::string firstPart(const std::string& m) { return m.substr(0, m.find('.')); }

}  // namespace

std::vector<fs::path> lintListed(const fs::path& root, const std::vector<std::string>& listedFixtures) {
    std::vector<fs::path> out;
    for (const auto& p : listedFixtures) out.push_back(run::resolvePath(root / pathFromUtf8(p)));
    return out;
}

std::vector<LintHit> lintSource(const std::string& text, const fs::path& folder, const std::vector<fs::path>& listed) {
    static const std::set<std::pair<std::string, std::string>> wallClock = {
        {"time", "time"}, {"time", "time_ns"}, {"datetime", "now"}, {"datetime", "utcnow"}, {"date", "today"}};
    static const std::set<std::string> network = {"subprocess", "socket", "urllib", "http", "ftplib", "smtplib", "requests"};
    const std::vector<Tok> toks = tokenize(text);
    const Shapes sh = ShapeReader(toks).read();
    std::vector<LintHit> hits;
    const bool seeded = std::any_of(sh.calls.begin(), sh.calls.end(),
                                    [](const Call& c) { return c.name == "random.seed" && c.positional > 0; });
    for (const auto& im : sh.imports)
        if (std::any_of(im.modules.begin(), im.modules.end(), [&](const std::string& m) { return network.count(firstPart(m)) > 0; }))
            hits.push_back({"subprocess-or-socket", im.line});
    for (int line : sh.setIterLines) hits.push_back({"hash-order", line});
    const fs::path base = run::resolvePath(folder);
    for (const auto& c : sh.calls) {
        const std::string& name = c.name;
        const auto parts = splitDots(name);
        if ((name.rfind("random.", 0) == 0 && name != "random.seed" && name != "random.Random" && !seeded) ||
            (name == "random.Random" && c.positional == 0))
            hits.push_back({"unseeded-random", c.line});
        if (parts.size() >= 2 && wallClock.count({parts[parts.size() - 2], parts.back()}))
            hits.push_back({"wall-clock", c.line});
        if (name == "os.system" || name == "os.popen") hits.push_back({"subprocess-or-socket", c.line});
        if (name == "hash") hits.push_back({"hash-order", c.line});
        if ((name == "open" || name == "Path" || name == "pathlib.Path") && c.firstStrConst) {
            const fs::path target = run::resolvePath(folder / pathFromUtf8(c.firstValue));
            if (!inListed(target, listed) && !relativeTo(target, base)) hits.push_back({"unlisted-read", c.line});
        }
    }
    return hits;
}

mg::Json lintExperiment(const fs::path& folder, const fs::path& root, const std::vector<std::string>& listedFixtures) {
    struct Finding {
        std::string file;
        int line;
        std::string rule;
    };
    const std::vector<fs::path> listed = lintListed(root, listedFixtures);
    std::vector<std::string> files, todo = {"run.py"};
    std::vector<Finding> found;
    while (!todo.empty()) {  // run.py and the modules of the experiment folder it imports
        const std::string name = todo.back();
        todo.pop_back();
        std::error_code ec;
        if (std::find(files.begin(), files.end(), name) != files.end() ||
            !fs::is_regular_file(folder / pathFromUtf8(name), ec))
            continue;
        files.push_back(name);
        const std::string text = readBytes(folder / pathFromUtf8(name)).value_or("");
        const Shapes sh = ShapeReader(tokenize(text)).read();
        for (const auto& im : sh.imports)
            for (const auto& m : im.modules)
                if (!(im.from && m.empty())) todo.push_back(firstPart(m) + ".py");
        for (const auto& h : lintSource(text, folder, listed)) found.push_back({name, h.line, h.rule});
    }
    std::stable_sort(found.begin(), found.end(), [](const Finding& a, const Finding& b) {
        if (a.file != b.file) return a.file < b.file;
        if (a.line != b.line) return a.line < b.line;
        return a.rule < b.rule;
    });
    mg::Json out = mg::Json::array();
    for (const auto& f : found) {
        mg::Json o = mg::Json::object();
        o["rule"] = f.rule;
        o["file"] = f.file;
        o["line"] = static_cast<std::int64_t>(f.line);
        out.push(o);
    }
    return out;
}

}  // namespace mgevidence::op
