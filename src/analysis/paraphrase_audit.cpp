// MG-928: see include/midigenesis/analysis/paraphrase_audit.h.
#include "midigenesis/analysis/paraphrase_audit.h"

#include <algorithm>
#include <cmath>
#include <set>

#include "midigenesis/core/project.h"

namespace mg::analysis::paraphrase {

namespace {

const char* kOnes[] = {"zero",    "one",     "two",       "three",    "four",     "five",    "six",
                       "seven",   "eight",   "nine",      "ten",      "eleven",   "twelve",  "thirteen",
                       "fourteen", "fifteen", "sixteen",  "seventeen", "eighteen", "nineteen"};
const char* kTens[] = {"", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"};

bool isWord(char c) {
    const auto u = static_cast<unsigned char>(c);
    return u >= 0x80 || (u >= '0' && u <= '9') || (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') || u == '_';
}
char lower(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }
std::string lowered(std::string_view s) {
    std::string o(s);
    for (auto& c : o) c = lower(c);
    return o;
}
bool isDigit(char c) { return c >= '0' && c <= '9'; }
// s[i..] starts with w (case-insensitive when icase).
bool startsAt(std::string_view s, std::size_t i, std::string_view w, bool icase) {
    if (i + w.size() > s.size()) return false;
    for (std::size_t k = 0; k < w.size(); ++k)
        if (icase ? lower(s[i + k]) != lower(w[k]) : s[i + k] != w[k]) return false;
    return true;
}
// Python \b at position i.
bool boundary(std::string_view s, std::size_t i) {
    const bool before = i > 0 && isWord(s[i - 1]);
    const bool after = i < s.size() && isWord(s[i]);
    return before != after;
}

// Non-overlapping left-to-right matches of `match(s, i) -> length or npos`; returns (count, text with each match
// replaced by `rep`).
template <class F>
std::pair<std::size_t, std::string> scan(std::string_view s, F&& match, std::string_view rep) {
    std::size_t count = 0;
    std::string out;
    std::size_t i = 0;
    while (i <= s.size()) {
        const std::size_t n = i < s.size() ? match(s, i) : std::string_view::npos;
        if (n != std::string_view::npos && n > 0) {
            ++count;
            out += rep;
            i += n;
        } else {
            if (i < s.size()) out.push_back(s[i]);
            ++i;
        }
    }
    return {count, out};
}

const std::vector<std::pair<std::string, std::vector<std::string>>>& metreForms() {
    static const std::vector<std::pair<std::string, std::vector<std::string>>> f = {
        {"4/4", {"4/4", "four-four time", "common time", "four beats to the bar", "four beats per bar"}},
        {"3/4", {"3/4", "three-four time", "three beats to the bar", "three beats per bar"}},
        {"6/8", {"6/8", "six-eight time"}}};
    return f;
}

// _KEY_RE at i: \b([A-G])(#|b|-sharp| sharp|-flat| flat)?(m\b| (?:major|minor|dorian|mixolydian)\b)
struct KeyHit {
    std::size_t len = 0;
    std::string token;
};
bool keyAt(std::string_view s, std::size_t i, KeyHit& hit) {
    if (i >= s.size() || s[i] < 'A' || s[i] > 'G' || (i > 0 && isWord(s[i - 1]))) return false;
    static const char* accs[] = {"#", "b", "-sharp", " sharp", "-flat", " flat", ""};
    for (const char* acc : accs) {
        const std::string_view a(acc);
        if (!startsAt(s, i + 1, a, false)) continue;
        const std::size_t j = i + 1 + a.size();
        auto endsWord = [&](std::size_t e) { return e >= s.size() || !isWord(s[e]); };
        std::string mode;
        std::size_t len = 0;
        if (startsAt(s, j, "m", false) && endsWord(j + 1)) {
            mode = "minor";
            len = 1;
        } else {
            for (const char* m : {" major", " minor", " dorian", " mixolydian"}) {
                const std::string_view mv(m);
                if (startsAt(s, j, mv, false) && endsWord(j + mv.size())) {
                    mode = std::string(mv.substr(1));
                    len = mv.size();
                    break;
                }
            }
        }
        if (len == 0) continue;
        const std::string norm = (a == "#" || a == "-sharp" || a == " sharp") ? "#" : (a == "b" || a == "-flat" || a == " flat") ? "b" : "";
        hit.len = 1 + a.size() + len;
        hit.token = "key:" + std::string(1, s[i]) + norm + " " + mode;
        return true;
    }
    return false;
}

const std::vector<std::pair<std::string, int>>& numberWordList() {
    static const std::vector<std::pair<std::string, int>> list = [] {
        std::vector<std::pair<std::string, int>> v;
        for (int n = 0; n <= 200; ++n) v.emplace_back(numberWords(n), n);
        std::stable_sort(v.begin(), v.end(), [](const auto& a, const auto& b) { return a.first.size() > b.first.size(); });
        return v;
    }();
    return list;
}

void sortedJoin(std::string& out, const std::set<std::string>& s) {
    bool first = true;
    for (const auto& x : s) {
        if (!first) out += ",";
        first = false;
        out += x;
    }
}

bool truthy(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return false;
        case Json::Type::Bool: return v.asBool();
        case Json::Type::Int: return v.asInt() != 0;
        case Json::Type::Double: return v.asDouble() != 0.0;
        case Json::Type::String: return !v.asString().empty();
        default: return v.size() > 0;
    }
}

}  // namespace

std::string numberWords(int n) {
    if (n < 20) return kOnes[n];
    if (n < 100) return std::string(kTens[n / 10]) + (n % 10 ? std::string("-") + kOnes[n % 10] : std::string());
    if (n == 200) return "two hundred";
    return std::string("one hundred") + (n % 100 ? " " + numberWords(n % 100) : std::string());
}

std::vector<std::string> mentions(std::string_view text) {
    std::vector<std::string> out;
    std::string t(text);
    for (const auto& [value, forms] : metreForms()) {
        std::vector<std::string> sorted = forms;
        std::stable_sort(sorted.begin(), sorted.end(), [](const std::string& a, const std::string& b) { return a.size() > b.size(); });
        for (const auto& form : sorted) {
            auto r = scan(
                t,
                [&](std::string_view s, std::size_t i) -> std::size_t {
                    if (i > 0 && (isWord(s[i - 1]) || s[i - 1] == '/')) return std::string_view::npos;
                    if (!startsAt(s, i, form, true)) return std::string_view::npos;
                    const std::size_t e = i + form.size();
                    if (e < s.size() && (isWord(s[e]) || s[e] == '/')) return std::string_view::npos;
                    return form.size();
                },
                " ");
            for (std::size_t k = 0; k < r.first; ++k) out.push_back("metre:" + value);
            t = r.second;
        }
    }
    {
        std::vector<std::string> keys;
        auto r = scan(
            t,
            [&](std::string_view s, std::size_t i) -> std::size_t {
                KeyHit h;
                if (!keyAt(s, i, h)) return std::string_view::npos;
                keys.push_back(h.token);
                return h.len;
            },
            " ");
        for (auto& k : keys) out.push_back(k);
        t = r.second;
    }
    // number words (case-insensitive, longest first, word bounded)
    for (std::size_t i = 0; i < t.size();) {
        bool hit = false;
        if (isWord(t[i]) && (i == 0 || !isWord(t[i - 1]))) {
            for (const auto& [w, n] : numberWordList()) {
                if (startsAt(t, i, w, true) && (i + w.size() >= t.size() || !isWord(t[i + w.size()]))) {
                    out.push_back("num:" + std::to_string(n));
                    i += w.size();
                    hit = true;
                    break;
                }
            }
        }
        if (!hit) ++i;
    }
    // digit runs \b\d+\b
    for (std::size_t i = 0; i < t.size();) {
        if (isDigit(t[i]) && (i == 0 || !isWord(t[i - 1]))) {
            std::size_t e = i;
            while (e < t.size() && isDigit(t[e])) ++e;
            if (e >= t.size() || !isWord(t[e])) {
                out.push_back("num:" + t.substr(i, e - i));
                i = e;
                continue;
            }
        }
        ++i;
    }
    std::string low = lowered(t);
    for (std::size_t p; (p = low.find("hip hop")) != std::string::npos;) low.replace(p, 7, "hip-hop");
    for (const char* w : {"pop", "rock", "jazz", "folk", "ambient", "house", "hip-hop", "chamber"}) {
        const std::string_view wv(w);
        auto r = scan(
            low,
            [&](std::string_view s, std::size_t i) -> std::size_t {
                if (i > 0 && (isWord(s[i - 1]) || s[i - 1] == '-')) return std::string_view::npos;
                if (!startsAt(s, i, wv, false)) return std::string_view::npos;
                const std::size_t e = i + wv.size();
                if (e < s.size() && (isWord(s[e]) || s[e] == '-')) return std::string_view::npos;
                return wv.size();
            },
            "");
        for (std::size_t k = 0; k < r.first; ++k) out.push_back("genre:" + std::string(wv));
    }
    for (const char* w : {"intro", "verse", "chorus", "outro", "refrain", "head", "solo", "hook", "break", "drift", "bloom",
                          "groove", "exposition", "episode", "return", "coda", "bridge"}) {
        const std::string_view wv(w);
        auto r = scan(
            low,
            [&](std::string_view s, std::size_t i) -> std::size_t {
                if (!boundary(s, i) || !startsAt(s, i, wv, false) || !boundary(s, i + wv.size())) return std::string_view::npos;
                return wv.size();
            },
            "");
        for (std::size_t k = 0; k < r.first; ++k) out.push_back("section:" + std::string(wv));
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::string briefText(std::string_view lfBytes) {
    const auto nl = lfBytes.find('\n');
    std::string_view rest = nl == std::string_view::npos ? std::string_view() : lfBytes.substr(nl + 1);
    auto ws = [](char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; };
    while (!rest.empty() && ws(rest.front())) rest.remove_prefix(1);
    while (!rest.empty() && ws(rest.back())) rest.remove_suffix(1);
    return std::string(rest);
}

bool jsonEqual(const Json& a, const Json& b) {
    const bool an = a.type() == Json::Type::Int || a.type() == Json::Type::Double;
    const bool bn = b.type() == Json::Type::Int || b.type() == Json::Type::Double;
    if (an && bn) {
        if (a.type() == Json::Type::Int && b.type() == Json::Type::Int) return a.asInt() == b.asInt();
        return a.asDouble() == b.asDouble();
    }
    if (a.type() != b.type()) return false;
    switch (a.type()) {
        case Json::Type::Null: return true;
        case Json::Type::Bool: return a.asBool() == b.asBool();
        case Json::Type::String: return a.asString() == b.asString();
        case Json::Type::Array: {
            if (a.size() != b.size()) return false;
            for (std::size_t i = 0; i < a.size(); ++i)
                if (!jsonEqual(a.asArray()[i], b.asArray()[i])) return false;
            return true;
        }
        case Json::Type::Object: {
            const auto& x = a.asObject();
            const auto& y = b.asObject();
            if (x.size() != y.size()) return false;
            for (const auto& [k, v] : x) {
                auto it = y.find(k);
                if (it == y.end() || !jsonEqual(v, it->second)) return false;
            }
            return true;
        }
        default: return false;
    }
}

Result<std::vector<std::string>> auditParaphrase(const std::string& original, const std::string& text, const Json& sidecar,
                                                 const Json& targets) {
    using R = Result<std::vector<std::string>>;
    const Json& tb = sidecar["tempo_bpm"];
    if (!tb.isObject() || tb["value"].type() != Json::Type::Int)
        return R::fail("paraphrase.input", "the sidecar has no integer tempo_bpm.value");
    std::vector<std::string> probs;
    if (!jsonEqual(targets, sidecar)) probs.push_back("targets differ from the sidecar");
    if (text == original) probs.push_back("text equals the original");
    const auto a = mentions(original), b = mentions(text);
    if (a != b) {
        std::set<std::string> sa(a.begin(), a.end()), sb(b.begin(), b.end()), lost, added;
        for (const auto& x : sa)
            if (!sb.count(x)) lost.insert(x);
        for (const auto& x : sb)
            if (!sa.count(x)) added.insert(x);
        std::string m = "explicit mentions differ: lost ";
        if (lost.empty()) m += "(counts)";
        else sortedJoin(m, lost);
        m += ", added ";
        if (added.empty()) m += "(counts)";
        else sortedJoin(m, added);
        probs.push_back(m);
    }
    const auto v = tb["value"].asInt();
    const std::string vs = std::to_string(v), vw = (v >= 0 && v <= 200) ? numberWords(static_cast<int>(v)) : std::string();
    // \b(V|words) ?(BPM|bpm|beats per minute)\b|\btempo (of )?V\b, case-insensitive (re.I)
    auto endB = [&](std::size_t e) { return e >= text.size() || !isWord(text[e]); };
    auto unitAt = [&](std::size_t j) {
        for (std::size_t sp : {std::size_t{1}, std::size_t{0}}) {
            if (sp && !startsAt(text, j, " ", false)) continue;
            for (const char* u : {"bpm", "beats per minute"}) {
                const std::string_view uv(u);
                if (startsAt(text, j + sp, uv, true) && endB(j + sp + uv.size())) return true;
            }
        }
        return false;
    };
    bool stated = false;
    for (std::size_t i = 0; i < text.size() && !stated; ++i) {
        if (!boundary(text, i)) continue;
        for (const std::string& n : {vs, vw}) {
            if (!n.empty() && startsAt(text, i, n, true) && unitAt(i + n.size())) stated = true;
        }
        if (!stated && startsAt(text, i, "tempo ", true)) {
            for (std::size_t of : {std::size_t{3}, std::size_t{0}}) {
                const std::size_t j = i + 6;
                if (of && !startsAt(text, j, "of ", true)) continue;
                if (startsAt(text, j + of, vs, true) && endB(j + of + vs.size())) stated = true;
            }
        }
    }
    if (truthy(tb["stated_in_text"]) && !stated) probs.push_back("tempo " + vs + " no longer stated");
    return probs;
}

Result<DocAudit> auditDoc(const Json& doc, const std::string& original, const Json& sidecar) {
    using R = Result<DocAudit>;
    DocAudit d;
    if (!doc.isObject() || !doc["brief_id"].isString() || !doc["paraphrases"].isArray() || !doc["original"].isString())
        return R::fail("paraphrase.input", "not a midigenesis.r6.paraphrase_set.v1 document");
    d.briefId = doc["brief_id"].asString();
    std::set<std::string> texts;
    const auto& ps = doc["paraphrases"].asArray();
    for (const auto& p : ps) texts.insert(p["text"].asString());
    if (ps.size() != 10 || texts.size() != ps.size()) d.docProblems.push_back(d.briefId + ": needs 10 distinct paraphrases");
    if (doc["original"].asString() != original) d.docProblems.push_back(d.briefId + ": original text differs from the brief");
    d.problems = d.docProblems;
    for (const auto& p : ps) {
        if (!p["id"].isString() || !p["text"].isString()) return R::fail("paraphrase.input", d.briefId + ": a paraphrase lacks id or text");
        const std::string id = p["id"].asString();
        std::vector<std::string> mine;
        const std::size_t nt = p["templates"].isArray() ? p["templates"].size() : 0;
        if (nt < 1 || nt > 3) mine.push_back("1 to 3 templates");
        auto a = auditParaphrase(original, p["text"].asString(), sidecar, p["targets"]);
        if (!a.ok()) return R(a.error());
        for (auto& m : a.value()) mine.push_back(std::move(m));
        for (const auto& m : mine) d.problems.push_back(id + ": " + m);
        d.rows.emplace_back(id, std::move(mine));
    }
    return d;
}

SetCheck setCheck(const Json& manifest, const std::map<std::string, std::string>& present) {
    SetCheck c;
    c.manifestSetSha256 = manifest["set_sha256"].isString() ? manifest["set_sha256"].asString() : std::string();
    std::string lines;
    if (manifest["files"].isObject()) {
        for (const auto& [name, want] : manifest["files"].asObject()) {
            auto it = present.find(name);
            if (it == present.end()) {
                c.problems.push_back("missing " + name);
                continue;
            }
            const std::string h = sha256Hex(it->second);
            c.files[name] = h;
            lines += name + " " + h + "\n";
            if (!want.isString() || want.asString() != h) c.problems.push_back("manifest hash of " + name + " does not match");
        }
    } else {
        c.problems.push_back("manifest has no files map");
    }
    c.setSha256 = sha256Hex(lines);
    if (c.setSha256 != c.manifestSetSha256 && c.problems.empty()) c.problems.push_back("set sha256 differs from the manifest");
    c.matches = c.problems.empty();
    return c;
}

}  // namespace mg::analysis::paraphrase
