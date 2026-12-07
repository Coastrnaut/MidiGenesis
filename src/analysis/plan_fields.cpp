// MG-928: see include/midigenesis/analysis/plan_fields.h.
#include "midigenesis/analysis/plan_fields.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <set>
#include <sstream>
#include <utility>

#include "midigenesis/analysis/paraphrase_audit.h"
#include "midigenesis/analysis/py_json.h"

namespace mg::analysis::planfields {

namespace {

bool ws(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v'; }
char up(char c) { return (c >= 'a' && c <= 'z') ? static_cast<char>(c - 'a' + 'A') : c; }
char low(char c) { return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c; }
bool alpha(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }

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

std::vector<std::string> words(std::string_view line) {
    std::vector<std::string> w;
    std::size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && ws(line[i])) ++i;
        std::size_t e = i;
        while (e < line.size() && !ws(line[e])) ++e;
        if (e > i) w.emplace_back(line.substr(i, e - i));
        i = e;
    }
    return w;
}

// Python int(text) for a decimal integer literal (optional sign, surrounding whitespace already split away).
bool parseInt(const std::string& s, std::int64_t& out) {
    std::string t = s;
    std::size_t k = 0;
    if (!t.empty() && (t[0] == '+' || t[0] == '-')) k = 1;
    if (k >= t.size()) return false;
    for (std::size_t i = k; i < t.size(); ++i)
        if (!(t[i] >= '0' && t[i] <= '9') && t[i] != '_') return false;
    std::string digits;
    for (char c : t)
        if (c != '_') digits.push_back(c);
    if (digits[0] == '+') digits.erase(0, 1);
    auto r = std::from_chars(digits.data(), digits.data() + digits.size(), out);
    return r.ec == std::errc() && r.ptr == digits.data() + digits.size();
}

}  // namespace

const std::vector<std::string>& fieldNames() {
    static const std::vector<std::string> f = {"tempo", "metre", "key", "length_bars", "section_count", "section_names", "genre"};
    return f;
}

Json keyParts(std::string_view text) {
    std::size_t i = 0;
    while (i < text.size() && ws(text[i])) ++i;
    if (i >= text.size()) return Json();
    const char L = up(text[i]);
    if (L < 'A' || L > 'G') return Json();
    ++i;
    // [#b]? is greedy but backtracks: try with the accidental, then without.
    for (int withAcc : {1, 0}) {
        std::size_t j = i;
        int acc = 0;
        if (withAcc) {
            if (j < text.size() && text[j] == '#') acc = 1;
            else if (j < text.size() && text[j] == 'b') acc = -1;
            else continue;
            ++j;
        }
        std::size_t k = j;
        while (k < text.size() && (ws(text[k]) || text[k] == '_')) ++k;
        if (k == j) continue;
        std::size_t m = k;
        while (m < text.size() && alpha(text[m])) ++m;
        if (m == k) continue;
        std::size_t e = m;
        while (e < text.size() && ws(text[e])) ++e;
        if (e != text.size()) continue;
        static const int pcs[] = {9, 11, 0, 2, 4, 5, 7};  // A..G
        const int pc = ((pcs[L - 'A'] + acc) % 12 + 12) % 12;
        std::string mode;
        for (std::size_t q = k; q < m; ++q) mode.push_back(low(text[q]));
        Json j2 = Json::array();
        j2.push(Json(static_cast<std::int64_t>(pc)));
        j2.push(Json(mode));
        return j2;
    }
    return Json();
}

std::string sectionName(std::string_view label) {
    std::string n;
    bool inRun = false;
    for (char c : label) {
        const char u = up(c);
        if ((u >= 'A' && u <= 'Z') || (u >= '0' && u <= '9')) {
            n.push_back(u);
            inRun = false;
        } else if (!inRun) {
            n.push_back('_');
            inRun = true;
        }
    }
    std::size_t b = 0, e = n.size();
    while (b < e && n[b] == '_') ++b;
    while (e > b && n[e - 1] == '_') --e;
    n = n.substr(b, e - b);
    return (!n.empty() && !(n[0] >= '0' && n[0] <= '9')) ? n : "S_" + n;
}

Result<Json> planFields(std::string_view mgl, const Json& genre) {
    using R = Result<Json>;
    Json f = Json::object();
    f["tempo"] = Json();
    f["metre"] = Json();
    f["key"] = Json();
    f["genre"] = genre;
    Json names = Json::array();
    std::int64_t count = 0, length = 0;
    std::size_t i = 0;
    while (i <= mgl.size()) {
        std::size_t e = i;
        while (e < mgl.size() && mgl[e] != '\n' && mgl[e] != '\r') ++e;
        const auto w = words(mgl.substr(i, e - i));
        if (w.size() >= 2 && w[0] == "TEMPO") {
            const char* b = w[1].c_str();
            char* end = nullptr;
            const double x = std::strtod(b, &end);
            if (end != b + w[1].size() || !std::isfinite(x)) return R::fail("plan_fields.parse", "TEMPO value '" + w[1] + "' is not a number");
            f["tempo"] = Json(static_cast<std::int64_t>(std::nearbyint(x)));  // round half to even (Python round)
        } else if (w.size() >= 2 && w[0] == "METER") {
            f["metre"] = Json(w[1]);
        } else if (w.size() >= 2 && w[0] == "KEY") {
            f["key"] = keyParts(w[1]);
        } else if (w.size() >= 4 && w[0] == "SECTION" && w[3] == "BARS") {
            std::int64_t bars = 0;
            if (!parseInt(w[2], bars)) return R::fail("plan_fields.parse", "SECTION " + w[1] + " bar count '" + w[2] + "' is not an integer");
            names.push(Json(w[1]));
            ++count;
            length += bars;
        }
        if (e >= mgl.size()) break;
        i = e + ((mgl[e] == '\r' && e + 1 < mgl.size() && mgl[e + 1] == '\n') ? 2 : 1);
    }
    f["section_names"] = names;
    f["section_count"] = Json(count);
    f["length_bars"] = Json(length);
    return f;
}

bool same(const std::string& field, const Json& a, const Json& b) {
    if (a.isNull() || b.isNull()) return a.isNull() && b.isNull();
    if (field == "length_bars") {
        const double d = (a.type() == Json::Type::Int && b.type() == Json::Type::Int) ? static_cast<double>(a.asInt() - b.asInt())
                                                                                    : a.asDouble() - b.asDouble();
        return std::fabs(d) <= 1.0;
    }
    if (field == "genre") {
        auto norm = [](const Json& v) {
            std::string s = pyjson::str(v);
            for (auto& c : s) c = c == ' ' ? '_' : low(c);
            return s;
        };
        return norm(a) == norm(b);
    }
    return paraphrase::jsonEqual(a, b);
}

Json compare(const Json& orig, const Json& para, const Json& targets, const std::string& text, const Json& defaults,
             const std::vector<std::string>& announced) {
    auto tv = [&](const char* name) -> std::pair<Json, bool> {
        const Json& t = targets[name];
        if (!truthy(t) || !t.isObject()) return {Json(), false};
        return {t["value"], truthy(t["stated_in_text"])};
    };
    auto [tempo, stTempo] = tv("tempo_bpm");
    auto [metre, stMetre] = tv("metre");
    auto [key, stKey] = tv("key");
    auto [length, stLength] = tv("length_bars");
    auto [sections, stSections] = tv("sections");
    Json genre;
    if (truthy(targets["hints"]) && targets["hints"].isObject()) genre = targets["hints"]["genre"];
    Json names, count;
    if (truthy(sections) && sections.isArray()) {
        names = Json::array();
        for (const auto& s : sections.asArray()) names.push(Json(sectionName(s["name"].asString())));
        count = Json(static_cast<std::int64_t>(sections.size()));
    }
    bool genreStated = false;
    if (truthy(genre)) {
        std::string g = pyjson::str(genre), tl = text;
        for (auto& c : g) c = low(c);
        for (auto& c : tl) c = low(c);
        genreStated = tl.find(g) != std::string::npos;
    }
    const Json keyTarget = (truthy(key) && key.isString()) ? keyParts(key.asString()) : Json();
    const std::vector<std::pair<Json, bool>> tf = {{tempo, stTempo},   {metre, stMetre}, {keyTarget, stKey}, {length, stLength},
                                                   {count, stSections}, {names, stSections}, {genre, genreStated}};
    Json out = Json::object();
    const auto& fields = fieldNames();
    for (std::size_t k = 0; k < fields.size(); ++k) {
        const std::string& field = fields[k];
        const Json& target = tf[k].first;
        const bool stated = tf[k].second;
        const Json& o = orig[field];
        const Json& p = para[field];
        const Json d = defaults.isObject() ? defaults[field] : Json();
        std::string check;
        const bool ann = std::find(announced.begin(), announced.end(), field) != announced.end();
        if (!stated || target.isNull()) check = "not_stated";
        else if (same(field, p, target)) check = "match";
        else if (same(field, p, d) && !ann) check = "silent_default";
        else check = "miss";
        Json b = Json::object();
        b["original"] = o;
        b["paraphrase"] = p;
        b["target"] = target;
        b["stated"] = stated;
        b["verdict"] = same(field, o, p) ? "same" : "flip";
        b["target_check"] = check;
        out[field] = b;
    }
    return out;
}

bool acceptableHit(const Json& key, const Json& tiedKeys, bool tied, const Json& acceptable) {
    std::set<std::pair<std::int64_t, std::string>> acc;
    if (acceptable.isArray())
        for (const auto& a : acceptable.asArray())
            acc.insert({((a["tonic_pc"].asInt() % 12) + 12) % 12, a["mode"].asString()});
    auto asKey = [](const Json& k) -> std::pair<std::int64_t, std::string> {
        return {((k["tonic"].asInt() % 12) + 12) % 12, k["mode"].asString()};
    };
    if (acc.empty()) return key.isNull();
    if (key.isObject() && acc.count(asKey(key))) return true;
    if (tied && tiedKeys.isArray())
        for (const auto& t : tiedKeys.asArray())
            if (t.isObject() && acc.count(asKey(t))) return true;
    return false;
}

}  // namespace mg::analysis::planfields
