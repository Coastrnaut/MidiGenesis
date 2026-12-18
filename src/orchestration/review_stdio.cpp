// MG-3698: the review stdio adapter's tool listing and argument checks, moved from scripts/experiments/review/morph_stdio.py.
// Every reply text and the listing must stay byte-identical to the old adapter (spec FR-001..FR-004), so this file reads
// JSON in Python's own json.dumps form with an order-preserving reader: key order, int versus float tokens, NaN and
// Infinity, code points with lone surrogates kept. The rules below follow the old Python line by line.
#include "midigenesis/orchestration/review_stdio.h"

#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <initializer_list>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

namespace mg::orch::reviewstdio {
namespace {

// ---------------------------------------------------------------------------------------------------------------------
// Order-preserving reader.
struct Node {
    enum Kind { Null, Bool, Int, Float, Str, Arr, Obj } kind = Null;
    bool b = false;
    std::string token;                                  // number token as written
    std::u32string str;                                 // string code points (lone surrogates kept)
    std::vector<Node> items;                            // array items (only above the build depth)
    std::vector<std::pair<std::u32string, Node>> pairs;  // object pairs in order (only above the build depth)
    std::size_t begin = 0, end = 0;                     // raw span in the input
};

constexpr int kBuildDepth = 5;  // deeper values are skipped: the rules never look below edits[i]'s keys

class Reader {
public:
    explicit Reader(std::string_view s) : s_(s) {}
    bool parse(Node& out) {
        ws();
        if (!value(out, 1)) return false;
        ws();
        return p_ == s_.size();
    }

private:
    std::string_view s_;
    std::size_t p_ = 0;

    void ws() {
        while (p_ < s_.size() && (s_[p_] == ' ' || s_[p_] == '\t' || s_[p_] == '\n' || s_[p_] == '\r')) ++p_;
    }
    bool lit(std::string_view w) {
        if (s_.substr(p_, w.size()) != w) return false;
        p_ += w.size();
        return true;
    }
    static int hex(char c) {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }
    bool u4(std::uint32_t& cp) {
        if (p_ + 4 > s_.size()) return false;
        cp = 0;
        for (int i = 0; i < 4; ++i) {
            const int h = hex(s_[p_ + i]);
            if (h < 0) return false;
            cp = cp * 16 + static_cast<std::uint32_t>(h);
        }
        p_ += 4;
        return true;
    }
    // A JSON string as Python's json.loads reads it: a high surrogate escape followed by a low one is one code point.
    bool string(std::u32string* out) {
        if (p_ >= s_.size() || s_[p_] != '"') return false;
        ++p_;
        while (p_ < s_.size()) {
            const unsigned char c = static_cast<unsigned char>(s_[p_]);
            if (c == '"') {
                ++p_;
                return true;
            }
            if (c == '\\') {
                if (++p_ >= s_.size()) return false;
                const char e = s_[p_++];
                std::uint32_t cp = 0;
                switch (e) {
                    case '"': cp = '"'; break;
                    case '\\': cp = '\\'; break;
                    case '/': cp = '/'; break;
                    case 'b': cp = '\b'; break;
                    case 'f': cp = '\f'; break;
                    case 'n': cp = '\n'; break;
                    case 'r': cp = '\r'; break;
                    case 't': cp = '\t'; break;
                    case 'u': {
                        if (!u4(cp)) return false;
                        if (cp >= 0xD800 && cp <= 0xDBFF && s_.substr(p_, 2) == "\\u") {
                            const std::size_t save = p_;
                            p_ += 2;
                            std::uint32_t lo = 0;
                            if (u4(lo) && lo >= 0xDC00 && lo <= 0xDFFF)
                                cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                            else
                                p_ = save;
                        }
                        break;
                    }
                    default: return false;
                }
                if (out) out->push_back(cp);
                continue;
            }
            // raw UTF-8 (json.dumps with ensure_ascii never writes it; read leniently for robustness)
            std::uint32_t cp = c;
            int more = 0;
            if (c >= 0xF0) cp = c & 0x07, more = 3;
            else if (c >= 0xE0) cp = c & 0x0F, more = 2;
            else if (c >= 0xC0) cp = c & 0x1F, more = 1;
            ++p_;
            for (; more > 0 && p_ < s_.size(); --more, ++p_) cp = (cp << 6) | (static_cast<unsigned char>(s_[p_]) & 0x3F);
            if (out) out->push_back(cp);
        }
        return false;
    }
    bool number(Node& n) {
        const std::size_t b = p_;
        if (lit("-Infinity")) {
            n.kind = Node::Float;
        } else {
            if (p_ < s_.size() && s_[p_] == '-') ++p_;
            const std::size_t digits = p_;
            while (p_ < s_.size() && s_[p_] >= '0' && s_[p_] <= '9') ++p_;
            if (p_ == digits) return false;
            n.kind = Node::Int;
            if (p_ < s_.size() && s_[p_] == '.') {
                n.kind = Node::Float;
                ++p_;
                while (p_ < s_.size() && s_[p_] >= '0' && s_[p_] <= '9') ++p_;
            }
            if (p_ < s_.size() && (s_[p_] == 'e' || s_[p_] == 'E')) {
                n.kind = Node::Float;
                ++p_;
                if (p_ < s_.size() && (s_[p_] == '+' || s_[p_] == '-')) ++p_;
                while (p_ < s_.size() && s_[p_] >= '0' && s_[p_] <= '9') ++p_;
            }
        }
        n.token = std::string(s_.substr(b, p_ - b));
        return true;
    }
    // Skips one value without recursion (only its kind is kept).
    bool skip(Node& n) {
        const char c = s_[p_];
        if (c == '"') {
            n.kind = Node::Str;
            return string(nullptr);
        }
        if (c != '[' && c != '{') return scalar(n);
        n.kind = c == '[' ? Node::Arr : Node::Obj;
        int depth = 0;
        while (p_ < s_.size()) {
            const char d = s_[p_];
            if (d == '"') {
                if (!string(nullptr)) return false;
                continue;
            }
            ++p_;
            if (d == '[' || d == '{') ++depth;
            else if (d == ']' || d == '}') {
                if (--depth == 0) return true;
            }
        }
        return false;
    }
    bool scalar(Node& n) {
        if (lit("null")) n.kind = Node::Null;
        else if (lit("true")) n.kind = Node::Bool, n.b = true;
        else if (lit("false")) n.kind = Node::Bool, n.b = false;
        else if (lit("NaN")) n.kind = Node::Float, n.token = "NaN";
        else if (lit("Infinity")) n.kind = Node::Float, n.token = "Infinity";
        else return number(n);
        return true;
    }
    bool value(Node& n, int depth) {
        if (p_ >= s_.size()) return false;
        n.begin = p_;
        bool ok = true;
        const char c = s_[p_];
        if (depth > kBuildDepth) {
            ok = skip(n);
        } else if (c == '"') {
            n.kind = Node::Str;
            ok = string(&n.str);
        } else if (c == '[') {
            n.kind = Node::Arr;
            ++p_;
            ws();
            if (p_ < s_.size() && s_[p_] == ']') {
                ++p_;
            } else {
                for (;;) {
                    Node item;
                    ws();
                    if (!value(item, depth + 1)) return false;
                    n.items.push_back(std::move(item));
                    ws();
                    if (p_ < s_.size() && s_[p_] == ',') {
                        ++p_;
                        continue;
                    }
                    if (p_ < s_.size() && s_[p_] == ']') {
                        ++p_;
                        break;
                    }
                    return false;
                }
            }
        } else if (c == '{') {
            n.kind = Node::Obj;
            ++p_;
            ws();
            if (p_ < s_.size() && s_[p_] == '}') {
                ++p_;
            } else {
                for (;;) {
                    ws();
                    std::u32string key;
                    if (!string(&key)) return false;
                    ws();
                    if (p_ >= s_.size() || s_[p_] != ':') return false;
                    ++p_;
                    ws();
                    Node v;
                    if (!value(v, depth + 1)) return false;
                    n.pairs.emplace_back(std::move(key), std::move(v));
                    ws();
                    if (p_ < s_.size() && s_[p_] == ',') {
                        ++p_;
                        continue;
                    }
                    if (p_ < s_.size() && s_[p_] == '}') {
                        ++p_;
                        break;
                    }
                    return false;
                }
            }
        } else {
            ok = scalar(n);
        }
        n.end = p_;
        return ok;
    }
};

std::u32string u32(std::string_view ascii) { return {ascii.begin(), ascii.end()}; }

const Node* get(const Node& obj, std::string_view key) {
    const auto k = u32(key);
    for (const auto& [name, v] : obj.pairs)
        if (name == k) return &v;
    return nullptr;
}
bool has(const Node& obj, std::string_view key) { return get(obj, key) != nullptr; }

// set(obj) - allowed is non-empty
bool extraKey(const Node& obj, std::initializer_list<std::string_view> allowed) {
    for (const auto& [name, v] : obj.pairs) {
        bool ok = false;
        for (auto a : allowed) ok = ok || name == u32(a);
        if (!ok) return true;
    }
    return false;
}
// set(required) - obj.keys() is non-empty
bool missingKey(const Node& obj, std::initializer_list<std::string_view> required) {
    for (auto r : required)
        if (!has(obj, r)) return true;
    return false;
}
bool sameKeys(const Node& obj, std::initializer_list<std::string_view> keys) {
    return obj.pairs.size() == keys.size() && !extraKey(obj, keys) && !missingKey(obj, keys);
}

// Python int comparison helpers on a token. An int token that overflows int64 is far outside every bound used here.
bool intToken(const Node& n, long long& v, bool& overflow) {
    if (n.kind != Node::Int) return false;
    errno = 0;
    v = std::strtoll(n.token.c_str(), nullptr, 10);
    overflow = errno == ERANGE;
    return true;
}
// Python: type(v) is int and v >= 1
bool intAtLeastOne(const Node& n) {
    long long v = 0;
    bool overflow = false;
    if (!intToken(n, v, overflow)) return false;
    if (overflow) return n.token[0] != '-';
    return v >= 1;
}
// Python: lo <= v <= hi for an int or float v (NaN and infinities fail; bounds are small)
bool inRange(const Node& n, double lo, double hi) {
    if (n.kind == Node::Int) {
        long long v = 0;
        bool overflow = false;
        intToken(n, v, overflow);
        if (overflow) return false;
        return static_cast<double>(lo) <= static_cast<double>(v) && static_cast<double>(v) <= hi;
    }
    if (n.kind != Node::Float) return false;
    if (n.token == "NaN" || n.token == "Infinity" || n.token == "-Infinity") return false;
    const double v = std::strtod(n.token.c_str(), nullptr);
    return lo <= v && v <= hi;
}

std::string hex4(std::uint32_t cp) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%04x", static_cast<unsigned>(cp));
    return buf;
}

Outcome ok() { return {0, {}}; }
Outcome refuse(std::string text) { return {2, std::move(text)}; }
Outcome usage(std::string text) { return {1, std::move(text)}; }

bool isSurrogate(std::uint32_t cp) { return cp >= 0xD800 && cp <= 0xDFFF; }

// Python: not isinstance(text,str) or not 0<len(text.encode())<=limit, with text.encode()'s UnicodeEncodeError for
// lone surrogates (research R2).
bool sourceSize(const Node& n, std::size_t limit, std::string& error) {
    if (n.kind != Node::Str) return false;
    const auto& s = n.str;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (!isSurrogate(s[i])) continue;
        std::size_t j = i;
        while (j < s.size() && isSurrogate(s[j])) ++j;
        if (j - i == 1)
            error = "'utf-8' codec can't encode character '\\u" + hex4(s[i]) + "' in position " + std::to_string(i) +
                    ": surrogates not allowed";
        else
            error = "'utf-8' codec can't encode characters in position " + std::to_string(i) + "-" +
                    std::to_string(j - 1) + ": surrogates not allowed";
        return false;
    }
    std::size_t bytes = 0;
    for (auto cp : s) bytes += cp < 0x80 ? 1 : cp < 0x800 ? 2 : cp < 0x10000 ? 3 : 4;
    return bytes > 0 && bytes <= limit;
}

struct Facts {
    std::vector<std::u32string> alnum;
    bool alnumOf(std::string_view key) const {
        for (const auto& a : alnum)
            if (a == u32(key)) return true;
        return false;
    }
};

// Python: not isinstance(v,str) or not v.replace("_","").isalnum() or len(v)>64 (isalnum comes from Python as a fact)
bool badSelector(const Node& args, std::string_view key, const Facts& facts) {
    const Node* v = get(args, key);
    return !v || v->kind != Node::Str || !facts.alnumOf(key) || v->str.size() > 64;
}
// Python: key in args and (type(args[key]) is not int or args[key] < 1)
bool badSection(const Node& args, std::string_view key) {
    const Node* v = get(args, key);
    return v && !intAtLeastOne(*v);
}

// ---------------------------------------------------------------------------------------------------------------------
// Rules (contract "Moved rules").
Outcome checkMorph(const Node& a, const Facts& f) {
    if (a.kind != Node::Obj ||
        extraKey(a, {"source", "sha256", "dialect", "weights", "lane", "lead", "section", "lead_section", "strategy",
                     "seconds", "headroom_only", "input_policy", "policy", "max_strength", "grid_tolerance_ticks",
                     "focus", "pins", "plan", "credit", "indices"}) ||
        missingKey(a, {"source", "sha256", "dialect", "weights", "lane", "lead", "section"}))
        return refuse("Only the declared inline arguments are accepted");
    std::string encodeError;
    if (!sourceSize(*get(a, "source"), 262144, encodeError))
        return refuse(encodeError.empty() ? "Invalid source size" : encodeError);
    for (auto key : {"lane", "lead", "weights", "dialect"})
        if (badSelector(a, key, f)) return refuse("Invalid selector");
    for (auto key : {"section", "lead_section"})
        if (badSection(a, key)) return refuse("Invalid section");
    const auto& dialect = get(a, "dialect")->str;
    if (dialect != u32("funk") && dialect != u32("industrial")) return refuse("Invalid dialect");
    if (const Node* idx = get(a, "indices"); idx && (idx->kind != Node::Arr || idx->items.size() > 4096))
        return refuse("Invalid selection");
    if (const Node* plan = get(a, "plan");
        plan && (plan->kind != Node::Obj ||
                 extraKey(*plan, {"locks", "all_lanes", "stops", "goal", "velocity_limits", "lane_ranges", "motion"})))
        return refuse("Use inline protections only");
    return ok();
}

Outcome checkOpportunities(const Node& a) {
    if (a.kind != Node::Obj ||
        extraKey(a, {"source", "sha256", "dialect", "lead", "scopes", "plan", "filters", "compact"}))
        return refuse("Expected inline source, SHA, dialect, lead and scopes only");
    return ok();
}

struct Field {
    std::string_view name;
    enum Type { String, Integer, Number, Object } type;
    double minimum = 0, maximum = 100000;  // numbers: Python's field.get("maximum",100000)
    std::size_t maxLength = 128;           // strings: Python's field.get("maxLength",128)
};
const std::vector<Field>& suggestFields() {
    static const std::vector<Field> fields = {
        {"source", Field::String, 0, 0, 262144},
        {"sha256", Field::String, 0, 0, 64},
        {"dialect", Field::String, 0, 0, 128},
        {"weights", Field::String, 0, 0, 64},
        {"lead", Field::String, 0, 0, 32},
        {"lane", Field::String, 0, 0, 32},
        {"reference_base64", Field::String, 0, 0, 44739244},
        {"midi_sha256", Field::String, 0, 0, 64},
        {"bar", Field::Integer, 1, 100000},
        {"limit", Field::Integer, 1, 3},
        {"prior", Field::Object},
        {"plan", Field::Object},
        {"require_above", Field::Number, 0, 1},
    };
    return fields;
}

Outcome checkSuggest(const Node& a) {
    const auto& fields = suggestFields();
    bool unknown = a.kind != Node::Obj;
    if (!unknown)
        for (const auto& [name, v] : a.pairs) {
            bool known = false;
            for (const auto& fl : fields) known = known || name == u32(fl.name);
            unknown = unknown || !known;
        }
    if (unknown ||
        missingKey(a, {"source", "sha256", "reference_base64", "midi_sha256", "dialect", "weights", "lead"}))
        return refuse("Expected inline chart, reference MIDI, both hashes and selectors");
    for (const auto& [name, v] : a.pairs) {
        const Field* fl = nullptr;
        for (const auto& x : fields)
            if (name == u32(x.name)) fl = &x;
        const std::string key(fl->name);
        if (fl->type == Field::String && (v.kind != Node::Str || v.str.empty() || v.str.size() > fl->maxLength))
            return refuse("Invalid " + key);
        if (fl->type == Field::Integer && (v.kind != Node::Int || !inRange(v, fl->minimum, fl->maximum)))
            return refuse("Invalid " + key);
        if (fl->type == Field::Number &&
            ((v.kind != Node::Int && v.kind != Node::Float) || !inRange(v, fl->minimum, fl->maximum)))
            return refuse("Invalid " + key);
        if (key == "plan" && v.kind != Node::Obj) return refuse("Expected inline protections");
    }
    return ok();
}

Outcome checkReview(const Node& a, bool write, bool handoff, const Facts& f) {
    if (a.kind != Node::Obj ||
        extraKey(a, {"source", "sha256", "dialect", "weights", "lane", "lead", "section", "lead_section", "seconds",
                     "diagnostics", "diagnostic_rows", "compact", "reference_base64", "midi_sha256", "edits", "plan",
                     "roles", "patches", "require_above"}) ||
        missingKey(a, {"source", "sha256", "dialect", "weights", "lane", "lead", "section", "reference_base64",
                       "midi_sha256", "edits"}))
        return refuse("Supply the listed inline fields only");
    if (write && !handoff) return refuse("No private delivery root configured");
    const Node& edits = *get(a, "edits");
    bool badEdits = edits.kind != Node::Arr || edits.items.empty() || edits.items.size() > 256;
    if (!badEdits)
        for (const auto& x : edits.items)
            badEdits = badEdits || x.kind != Node::Obj || !(sameKeys(x, {"bundle"}) || sameKeys(x, {"morph"}));
    if (badEdits) return refuse("Only inline bundles and selected existing-note controls are accepted");
    for (auto key : {"weights", "dialect", "lane", "lead"})
        if (badSelector(a, key, f)) return refuse("Invalid selector");
    for (auto key : {"section", "lead_section"})
        if (badSection(a, key)) return refuse("Invalid section");
    return ok();
}

bool hex32(const std::u32string& s) {
    if (s.size() != 32) return false;
    for (auto c : s)
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    return true;
}

Outcome checkExperiment(const Node& a, bool handoff) {
    if (!handoff) return refuse("configure --handoff-root to use chart.experiment");
    if (a.kind != Node::Obj || extraKey(a, {"action", "run_id", "plan", "inputs", "budget"}))
        return refuse("unsupported experiment arguments");
    const Node* action = get(a, "action");
    const std::u32string name = !action ? u32("run") : action->kind == Node::Str ? action->str : std::u32string();
    const bool isString = !action || action->kind == Node::Str;
    if (isString && (name == u32("run") || name == u32("start"))) {
        if (has(a, "run_id")) return refuse("new run needs no ID");
        return ok();
    }
    if (isString && (name == u32("resume") || name == u32("status") || name == u32("cancel"))) {
        if (!sameKeys(a, {"action", "run_id"})) return refuse("supply only action and opaque run_id");
        const Node& id = *get(a, "run_id");
        // A non-string run_id passes here: the adapter's own regex call raises Python's TypeError text (kept in Python).
        if (id.kind == Node::Str && !hex32(id.str)) return refuse("supply only action and opaque run_id");
        return ok();
    }
    return refuse("invalid action");
}

// ---------------------------------------------------------------------------------------------------------------------
// The listing, in the old adapter's key order (json.dumps(public_tools()) of morph_stdio.py before MG-3698).
constexpr const char* kMorph =
    R"({"name":"morph","description":"Inspect a baseline, compare performance profiles, or verify up to 50 supplied linked edits with original MIDI.","inputSchema":{"type":"object","properties":{"source":{"type":"string","maxLength":262144},"sha256":{"type":"string","minLength":64,"maxLength":64},"dialect":{"type":"string","enum":["funk","industrial"]},"weights":{"type":"string","maxLength":64},"lane":{"type":"string","maxLength":32},"lead":{"type":"string","maxLength":32},"section":{"type":"integer","minimum":1},"lead_section":{"type":"integer","minimum":1},"strategy":{"type":"string","description":"both, all, or registry ID. Only existing performance controls edit. Other IDs inspect."},"seconds":{"type":"number","exclusiveMinimum":0,"maximum":90},"headroom_only":{"type":"boolean"},"input_policy":{"type":"object","description":"Filter or adjust supplied notes before running the performance editor."},"policy":{"type":"object","description":"Fixed pitch and cleanup rules. Scope selection or changed."},"max_strength":{"type":"number","exclusiveMinimum":0,"maximum":1},"grid_tolerance_ticks":{"type":"integer","minimum":0,"maximum":30},"focus":{"type":"array","items":{"type":"string"},"minItems":1,"maxItems":50},"pins":{"type":"array","items":{"type":"object","required":["strategy","strength"],"properties":{"strategy":{"type":"string"},"strength":{"type":"number","exclusiveMinimum":0,"maximum":1}},"additionalProperties":false},"maxItems":50},"plan":{"type":"object","description":"Inline protections only. No paths."},"credit":{"type":"string","maxLength":4096},"indices":{"type":"array","maxItems":4096,"items":{"type":"integer","minimum":1}},"diagnostics":{"type":"string","enum":["primary","groups","full"]},"diagnostic_rows":{"type":"array","minItems":1,"uniqueItems":true,"items":{"type":"integer","minimum":1}},"compact":{"type":"boolean"},"reference_base64":{"type":"string","description":"Base64 original credited MIDI"},"midi_sha256":{"type":"string","maxLength":64},"edits":{"type":"array","items":{"type":"object"},"minItems":1,"maxItems":256},"roles":{"type":"object"},"patches":{"type":"object","description":"Inline profiles by lane"},"require_above":{"type":"number","minimum":0,"maximum":1}},"required":["source","sha256","dialect","weights","lane","lead","section"],"additionalProperties":false},"annotations":{"readOnlyHint":true,"openWorldHint":false}})";
constexpr const char* kOpportunities =
    R"({"name":"morph.opportunities","description":"Read-only analysis of supplied scopes. Reports all registry entries grouped by measured effect.","inputSchema":{"type":"object","properties":{"source":{"type":"string","maxLength":262144},"sha256":{"type":"string","minLength":64,"maxLength":64},"dialect":{"type":"string","enum":["funk","industrial"]},"lead":{"type":"string","maxLength":32},"scopes":{"type":"array","minItems":1,"maxItems":12,"items":{"type":"object"}},"plan":{"type":"object"},"filters":{"type":"object"},"compact":{"type":"boolean"}},"required":["source","sha256","dialect","lead","scopes"],"additionalProperties":false},"annotations":{"readOnlyHint":true,"openWorldHint":false}})";
constexpr const char* kSuggest =
    R"({"name":"chart.suggest","description":"Read-only questions from a verified chart and credited MIDI, with conditional score limits. No writing or adoption.","annotations":{"readOnlyHint":true,"destructiveHint":false,"openWorldHint":false},"inputSchema":{"type":"object","properties":{"source":{"type":"string","maxLength":262144},"sha256":{"type":"string","minLength":64,"maxLength":64},"dialect":{"type":"string","enum":["funk","industrial"]},"weights":{"type":"string","maxLength":64},"lead":{"type":"string","maxLength":32},"lane":{"type":"string","maxLength":32},"reference_base64":{"type":"string","maxLength":44739244},"midi_sha256":{"type":"string","minLength":64,"maxLength":64},"bar":{"type":"integer","minimum":1},"limit":{"type":"integer","minimum":1,"maximum":3},"prior":{"type":"object"},"plan":{"type":"object"},"require_above":{"type":"number","minimum":0,"maximum":1}},"required":["source","sha256","reference_base64","midi_sha256","dialect","weights","lead"],"additionalProperties":false}})";
constexpr const char* kDescribeDescription = R"("Registry metadata only. No seed or musical probes.")";
constexpr const char* kDescribeSchema =
    R"({"type":"object","required":["strategy"],"additionalProperties":false,"properties":{"strategy":{"type":"string","maxLength":128}}})";
// chart.review and chart.deliver share these properties and required keys.
constexpr const char* kReviewSchema =
    R"({"type":"object","properties":{"source":{"type":"string","maxLength":262144},"sha256":{"type":"string","minLength":64,"maxLength":64},"dialect":{"type":"string","enum":["funk","industrial"]},"weights":{"type":"string","maxLength":64},"lane":{"type":"string","maxLength":32},"lead":{"type":"string","maxLength":32},"section":{"type":"integer","minimum":1},"lead_section":{"type":"integer","minimum":1},"seconds":{"type":"number","exclusiveMinimum":0,"maximum":90},"diagnostics":{"type":"string","enum":["primary","groups","full"]},"diagnostic_rows":{"type":"array","minItems":1,"uniqueItems":true,"items":{"type":"integer","minimum":1}},"compact":{"type":"boolean"},"reference_base64":{"type":"string","description":"Base64 original credited MIDI"},"midi_sha256":{"type":"string","maxLength":64},"edits":{"type":"array","items":{"type":"object"},"minItems":1,"maxItems":256},"plan":{"type":"object","description":"Inline protections only. No paths."},"roles":{"type":"object"},"patches":{"type":"object","description":"Inline profiles by lane"},"require_above":{"type":"number","minimum":0,"maximum":1}},"additionalProperties":false,"required":["source","sha256","dialect","weights","lane","lead","section","reference_base64","midi_sha256","edits"]})";
constexpr const char* kReviewHead =
    R"({"name":"chart.review","description":"Compare supplied edits or selected performance controls at a fixed lead. No files retained.","annotations":{"readOnlyHint":true,"destructiveHint":false,"openWorldHint":false},"inputSchema":)";
constexpr const char* kDeliverHead =
    R"({"name":"chart.deliver","description":"Save a new verified pair handoff under the configured root.","annotations":{"readOnlyHint":false,"destructiveHint":false,"openWorldHint":false},"inputSchema":)";
constexpr const char* kExperiment =
    R"({"name":"chart.experiment","description":"Offline comparison of inline supplied choices. Use action start for asynchronous work. No client paths or installation.","annotations":{"readOnlyHint":false,"destructiveHint":false,"openWorldHint":false},"inputSchema":{"type":"object","additionalProperties":false,"properties":{"action":{"enum":["run","start","status","cancel","resume"]},"run_id":{"type":"string","pattern":"^[0-9a-f]{32}$"},"plan":{"type":"object","description":"mg.experiment/1, omit reference when using inputs"},"inputs":{"type":"object","description":"Inline reference, sha256, reference_base64 and midi_sha256"},"budget":{"type":"object"}}}})";

constexpr std::string_view kNative[] = {"engines.search", "generator.describe", "chart.check", "chart.extract",
                                        "chart.analyze"};

}  // namespace

Outcome tools(std::string_view nativeTools, bool handoff) {
    Node list;
    if (!Reader(nativeTools).parse(list) || list.kind != Node::Arr) return usage("native tools: not a JSON array");
    // Python: {s["name"]: s for s in tools if s["name"] in NATIVE} (the last of a repeated name wins)
    const Node* found[std::size(kNative)] = {};
    for (const auto& t : list.items) {
        if (t.kind != Node::Obj) return usage("native tools: an entry is not an object");
        const Node* name = get(t, "name");
        if (!name) return usage("native tools: an entry has no name");
        for (std::size_t i = 0; i < std::size(kNative); ++i)
            if (name->kind == Node::Str && name->str == u32(kNative[i])) found[i] = &t;
    }
    for (const Node* f : found)
        if (!f) return refuse("native tool discovery incomplete");
    auto raw = [&](const Node& n) { return std::string(nativeTools.substr(n.begin, n.end - n.begin)); };
    std::string out = "[";
    out += kMorph;
    out += ",";
    out += kOpportunities;
    out += ",";
    out += kSuggest;
    for (std::size_t i = 0; i < std::size(kNative); ++i) {
        const Node& t = *found[i];
        const Node* description = get(t, "description");
        const Node* schema = get(t, "inputSchema");
        const bool describe = kNative[i] == "generator.describe";
        if ((!describe && !description) || (!describe && !schema))
            return usage("native tools: " + std::string(kNative[i]) + " lacks description or inputSchema");
        out += ",{\"name\":" + raw(*get(t, "name")) + ",\"description\":" +
               (describe ? std::string(kDescribeDescription) : raw(*description)) +
               ",\"inputSchema\":" + (describe ? std::string(kDescribeSchema) : raw(*schema)) + "}";
    }
    out += ",";
    out += kReviewHead;
    out += kReviewSchema;
    out += "}";
    if (handoff) {
        out += ",";
        out += kDeliverHead;
        out += kReviewSchema;
        out += "},";
        out += kExperiment;
    }
    out += "]";
    return {0, std::move(out)};
}

Outcome check(std::string_view tool, std::string_view request, bool handoff) {
    Node req;
    if (!Reader(request).parse(req) || req.kind != Node::Obj) return usage("check: the request is not a JSON object");
    const Node* args = get(req, "arguments");
    const Node* alnum = get(req, "alnum");
    if (!args || !alnum || alnum->kind != Node::Arr) return usage("check: the request needs arguments and alnum");
    Facts facts;
    for (const auto& a : alnum->items)
        if (a.kind == Node::Str) facts.alnum.push_back(a.str);
    if (tool == "morph") return checkMorph(*args, facts);
    if (tool == "morph.opportunities") return checkOpportunities(*args);
    if (tool == "chart.suggest") return checkSuggest(*args);
    if (tool == "chart.review") return checkReview(*args, false, handoff, facts);
    if (tool == "chart.deliver") return checkReview(*args, true, handoff, facts);
    if (tool == "chart.experiment") return checkExperiment(*args, handoff);
    return usage("check: unknown tool " + std::string(tool));
}

}  // namespace mg::orch::reviewstdio
