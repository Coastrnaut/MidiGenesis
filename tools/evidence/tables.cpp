// See tables.h. Wording, order and bytes follow evidence.py (MG-821, MG-824). Half-even rounding at the declared
// places works on the decimal digits of Python's repr of the value, as decimal.Decimal(repr(v)).quantize does; the
// drift patterns are matched by hand on code points with Python's Unicode \d, \s and \w classes.
#include "tables.h"

#include "canonjson.h"
#include "claims.h"
#include "cli.h"
#include "entries.h"
#include "experiments.h"
#include "pyfmt.h"
#include "results.h"

#include <algorithm>
#include <cmath>
#include <set>
#include <utility>
#include <vector>

namespace mgevidence {

namespace {

using mg::Json;

const std::set<std::string> kTableFields = {"id", "title", "weight", "family", "outcome", "n", "estimate", "interval",
                                            "mde", "p_raw", "adjusted_p", "reason", "label"};
const std::set<std::string> kNumericFields = {"estimate", "interval", "mde", "p_raw", "adjusted_p"};
const std::set<std::string> kNumberFields = {"estimate", "interval", "mde", "p_raw", "adjusted_p", "n", "outcome"};
constexpr const char* kTableSpecSchema = "midigenesis.r6.table_spec.v1";
constexpr const char* kReanalysisLabel = "re-analysis of units X8 already examined";

[[noreturn]] void internal(const std::string& what) { throw EvidenceError(kExitInternal, "evidence.internal.tables", what); }
[[noreturn]] void invalid(const std::string& what) { throw EvidenceError(kExitValidation, "evidence.validation.tables", what); }

bool isNum(const Json& v) { return v.isNumber(); }  // isinstance(v, (int, float)) and not a bool

// Decimal(repr(v)).quantize(Decimal(1).scaleb(-places), ROUND_HALF_EVEN), formatted with "f".
std::string quantize(const Json& v, int places) {
    const std::string r = v.isInt() ? std::to_string(v.asInt()) : pyFloatRepr(v.asDouble());
    bool neg = false;
    std::size_t i = 0;
    if (r[i] == '-') {
        neg = true;
        ++i;
    }
    std::string digits;
    int exp = 0;
    bool frac = false;
    for (; i < r.size() && r[i] != 'e'; ++i) {
        if (r[i] == '.') {
            frac = true;
            continue;
        }
        digits.push_back(r[i]);
        if (frac) --exp;
    }
    if (i < r.size()) exp += std::stoi(r.substr(i + 1));
    const int target = -places;
    if (exp >= target) {
        digits.append(static_cast<std::size_t>(exp - target), '0');
    } else {
        const auto k = static_cast<std::size_t>(target - exp);
        std::string kept, dropped;
        if (digits.size() > k) {
            kept = digits.substr(0, digits.size() - k);
            dropped = digits.substr(digits.size() - k);
        } else {
            kept = "0";
            dropped = std::string(k - digits.size(), '0') + digits;
        }
        const std::string half = "5" + std::string(k - 1, '0');
        const int cmp = dropped.compare(half);
        const bool odd = ((kept.back() - '0') % 2) == 1;
        if (cmp > 0 || (cmp == 0 && odd)) {
            std::size_t j = kept.size();
            while (j > 0) {
                --j;
                if (kept[j] == '9') {
                    kept[j] = '0';
                    if (j == 0) kept.insert(kept.begin(), '1');
                } else {
                    ++kept[j];
                    break;
                }
            }
        }
        digits = kept;
    }
    std::size_t z = 0;
    while (z + 1 < digits.size() && digits[z] == '0') ++z;
    digits = digits.substr(z);
    if (digits.size() > 28) internal("decimal.InvalidOperation: quantize result has too many digits");
    std::string out;
    const auto p = static_cast<std::size_t>(places);
    if (p == 0) out = digits;
    else if (digits.size() <= p) out = "0." + std::string(p - digits.size(), '0') + digits;
    else out = digits.substr(0, digits.size() - p) + "." + digits.substr(digits.size() - p);
    return (neg ? "-" : "") + out;
}

std::string joinWords(const std::string& s) {
    std::string out;
    for (const auto& w : pySplit(s)) out += (out.empty() ? "" : " ") + w;
    return out;
}

struct Spec {
    std::string id, title;
    Json entries;  // "all" or a list of ids
    std::vector<Json> columns;
    std::vector<std::string> numbers;
    std::map<std::string, Json> places;
};

std::string nameKey(const std::string& n) {
#if defined(_WIN32)
    return asciiLower(n);
#else
    return n;
#endif
}

std::vector<std::string> globNames(const fs::path& dir, const std::string& suffix) {
    std::vector<std::pair<std::string, std::string>> v;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        std::error_code e2;
        const std::string name = pathToUtf8(it->path().filename());
        if (endsWith(name, suffix) && it->is_regular_file(e2)) v.emplace_back(nameKey(name), name);
    }
    std::sort(v.begin(), v.end());
    std::vector<std::string> out;
    for (auto& p : v) out.push_back(p.second);
    return out;
}

std::string stem(const std::string& name) {
    const auto dot = name.rfind('.');
    return dot == std::string::npos || dot == 0 ? name : name.substr(0, dot);
}

std::vector<Spec> tableSpecs(const fs::path& root, const Entries& entries) {
    const fs::path folder = root / kTableSpecsDir;
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) throw EvidenceError(kExitIo, "evidence.io.table_specs", std::string(kTableSpecsDir) + " missing");
    std::vector<Spec> specs;
    for (const auto& name : globNames(folder, ".json")) {
        const auto s = readJson(folder / pathFromUtf8(name));
        const std::string where = "table spec " + name, st = stem(name);
        if (!s || !s->isObject() || !pyEqual((*s)["schema"], Json(kTableSpecSchema)))
            invalid(where + ": not JSON with schema " + kTableSpecSchema);
        if (s->contains("id") && !pyEqual((*s)["id"], Json(st))) invalid(where + ": id " + pyStr((*s)["id"]) + " is not the file name");
        const Json& ids = (*s)["entries"];
        if (!pyEqual(ids, Json("all"))) {
            bool bad = !ids.isArray() || ids.asArray().empty();
            if (!bad)
                for (const auto& i : ids.asArray()) {
                    if (i.isArray() || i.isObject()) internal("TypeError: unhashable type: '" + pyTypeName(i) + "'");
                    if (!i.isString() || !entries.find(i.asString())) bad = true;
                    if (bad) break;
                }
            if (bad) invalid(where + ": entries must be \"all\" or ids of the experiments file (" + pyStr(ids) + ")");
        }
        const Json& cols = (*s)["columns"];
        if (!cols.isArray() || cols.asArray().empty()) invalid(where + ": no columns");
        Spec sp;
        for (const auto& c : cols.asArray()) {
            const Json f = c.isObject() ? c["field"] : Json();
            if (!(f.isString() && kTableFields.count(f.asString())) || !c["heading"].isString())
                invalid(where + ": column " + pyStr(c) + " has an unknown field or no heading");
            const std::string fs_ = f.asString();
            const Json& pl = c["places"];
            const bool intLike = pl.isInt() || pl.isBool();
            const std::int64_t pv = pl.isBool() ? (pl.asBool() ? 1 : 0) : pl.asInt();
            if (kNumericFields.count(fs_) && !(intLike && pv >= 0 && pv <= 6))
                invalid(where + ": numeric column " + fs_ + " needs places 0..6");
            sp.places[fs_] = pl;
        }
        const Json& nums = (*s)["numbers"];
        std::vector<Json> numList;
        try {
            if (pyTruthy(nums)) numList = pyIter(nums);
        } catch (const PyError& e) {
            internal(e.type + ": " + e.text);
        }
        for (const auto& f : numList) {
            const bool ok = f.isString() && kNumberFields.count(f.asString()) && sp.places.count(f.asString());
            if (!ok) invalid(where + ": published number " + pyStr(f) + " is not a number field and column");
            sp.numbers.push_back(f.asString());
        }
        sp.id = st;
        const Json& title = (*s)["title"];
        sp.title = pyTruthy(title) ? pyStr(title) : st;
        sp.entries = ids;
        sp.columns = cols.asArray();
        specs.push_back(std::move(sp));
    }
    if (specs.empty()) throw EvidenceError(kExitIo, "evidence.io.table_specs", std::string(kTableSpecsDir) + " holds no table spec");
    return specs;
}

struct Rows {
    std::vector<std::string> order;  // registry entry order
    std::map<std::string, Json> byId;
};

Rows tableRows(const fs::path& root, const Entries& entries, const Json& family) {
    const Json reg = resultsBuild(root);
    if (!reg["problems"].asArray().empty()) {
        std::string j;
        for (const auto& p : reg["problems"].asArray()) j += (j.empty() ? "" : "; ") + p.asString();
        invalid("results registry problem: " + j);
    }
    if (!family.isObject() || !pyEqual(family["schema"], Json(kFamilySchema)))
        invalid(std::string("family table is not ") + kFamilySchema);
    std::map<std::string, Json> adjusted;
    try {
        for (const auto& fam : pyIter(family.contains("families") ? family["families"] : Json::array()))
            for (const auto& m : pyIter(pyGet(fam, "members").isNull() && !fam.contains("members") ? Json::array() : fam["members"])) {
                const Json& id = pyItem(m, "id");
                if (id.isString()) adjusted[id.asString()] = m;
            }
    } catch (const PyError& e) {
        internal(e.type + ": " + e.text);
    }
    Rows rows;
    for (const auto& r : reg["entries"].asArray()) {
        const std::string id = r["id"].asString();
        const Entry& e = *entries.find(id);
        const auto resOpt = readJson(root / kResultsDir / pathFromUtf8("E-" + e.number) / "result.json");
        const Json res = resOpt && pyTruthy(*resOpt) ? *resOpt : Json::object();
        const auto it = adjusted.find(id);
        const Json* m = it != adjusted.end() ? &it->second : nullptr;
        if (m && !pyEqual((*m)["p_raw"], r["p_raw"]))
            invalid(id + ": family table p_raw " + pyStr((*m)["p_raw"]) + " is not the result's " + pyStr(r["p_raw"]) +
                    "; run claims holm again");
        Json row = r;
        row["folder"] = Json("E-" + e.number);
        row["outcome"] = pyTruthy(r["outcome"]) ? r["outcome"] : Json("not_run");
        row["reason"] = pyTruthy(r["outcome"]) ? r["reason"] : Json("not_run");
        const Json& prim = res.isObject() ? res["primary"] : Json();
        row["n"] = pyTruthy(prim) && prim.isObject() ? prim["n_units"] : Json();
        row["adjusted_p"] = m && pyTruthy(*m) ? (*m)["adjusted_p"] : Json();
        row["interval"] = (e.weight == "contrast" || e.weight == "reanalysis") ? r["interval"] : Json();
        row["label"] = e.weight == "reanalysis" ? Json(kReanalysisLabel) : Json();
        rows.order.push_back(id);
        rows.byId[id] = row;
    }
    return rows;
}

std::vector<std::string> idsOf(const Spec& s, const Rows& rows) {
    if (s.entries.isString()) return rows.order;
    std::vector<std::string> ids;
    for (const auto& i : s.entries.asArray()) ids.push_back(i.asString());
    return ids;
}

std::string fragment(const Spec& s, const Rows& rows) {
    std::string head = "|", rule = "|";
    for (const auto& c : s.columns) head += " " + c["heading"].asString() + " |";
    for (std::size_t i = 0; i < s.columns.size(); ++i) rule += "---|";
    std::string content = "**" + s.title + "**\n\n" + head + "\n" + rule;
    for (const auto& id : idsOf(s, rows)) {
        std::string line = "|";
        for (const auto& c : s.columns) {
            const std::string f = c["field"].asString();
            line += " " + renderValue(rows.byId.at(id)[f], f, c["places"]) + " |";
        }
        content += "\n" + line;
    }
    content += "\n";
    return "<!-- r6:table " + s.id + " sha256=" + sha256(content) + " lineage=r6:table/" + s.id + " -->\n" + content +
           "<!-- /r6:table " + s.id + " -->\n";
}

}  // namespace

std::string renderValue(const Json& v, const std::string& field, const Json& places) {
    if (v.isNull() || (v.isArray() && v.asArray().empty())) return "-";
    if (field == "interval") {
        if (!v.isArray() || v.asArray().size() != 2) return "-";
        return "[" + renderValue(v.asArray()[0], "estimate", places) + ", " + renderValue(v.asArray()[1], "estimate", places) + "]";
    }
    if (kNumericFields.count(field) && isNum(v)) {
        if ((field == "p_raw" || field == "adjusted_p") && v.asDouble() < 0.001) return "< 0.001";
        if (!(places.isInt() || places.isBool())) internal("TypeError: bad places for a numeric column");
        if (v.type() == Json::Type::Double && !std::isfinite(v.asDouble())) internal("decimal: a non-finite value cannot be quantized");
        return quantize(v, places.isBool() ? (places.asBool() ? 1 : 0) : static_cast<int>(places.asInt()));
    }
    return replaceAll(joinWords(pyStr(v)), "|", "\\|");
}

namespace {

// MG-933 T022 (research ruling on the E29 ties, 2026-12-07): result.json stays byte-identical, so the tie count and the
// effective n of the E29 primary come from its raw table (mg.multiverse.raw/1, reference O: per brief and seed the L
// minus O AUC difference). Per brief the seed mean of the ok, known rows is the paired difference the Wilcoxon reads;
// zeros are dropped and nonzero differences of equal magnitude share mid-ranks. Adds three numbers and returns the line
// naming the source path; nothing when the raw table is absent.
std::string e29Ties(const fs::path& root, std::vector<std::tuple<std::string, std::string, std::string>>& nums) {
    const std::string rel = std::string(kResultsDir) + "/E-29/raw.json";
    const auto doc = readJson(root / pathFromUtf8(rel));
    if (!doc || !doc->isObject() || !(*doc)["rows"].isArray()) return {};
    const std::string ref = (*doc)["reference"].isString() ? (*doc)["reference"].asString() : "O";
    std::vector<std::string> order;
    std::map<std::string, std::vector<double>> byUnit;
    for (const auto& r : (*doc)["rows"].asArray()) {
        if (!r.isObject() || !r["unit"].isString()) continue;
        const std::string u = r["unit"].asString();
        if (!byUnit.count(u)) order.push_back(u);
        auto& vals = byUnit[u];
        const Json v = r["values"].isObject() ? r["values"][ref] : Json();
        if (r["status"].isString() && r["status"].asString() == "ok" && isNum(v)) vals.push_back(v.asDouble());
    }
    std::vector<double> d;
    for (const auto& u : order) {
        const auto& vals = byUnit[u];
        if (vals.empty()) continue;
        double total = 0.0;
        for (double x : vals) total += x;  // stats.mean: left to right
        d.push_back(total / static_cast<double>(vals.size()));
    }
    std::size_t zeros = 0, tied = 0;
    std::vector<double> mags;
    for (double x : d) {
        if (x == 0.0) ++zeros;
        else mags.push_back(std::fabs(x));
    }
    for (double m : mags)
        if (std::count(mags.begin(), mags.end(), m) > 1) ++tied;
    nums.emplace_back("E-29", "ties_zeros", std::to_string(zeros));
    nums.emplace_back("E-29", "ties_tied_magnitudes", std::to_string(tied));
    nums.emplace_back("E-29", "ties_n_effective", std::to_string(mags.size()));
    return "\nE-29 ties (MG-933): computed from " + rel + " (" + std::to_string(d.size()) +
           " briefs with a known difference; zeros dropped, tied magnitudes share mid-ranks).\n";
}

}  // namespace

std::vector<std::pair<std::string, Json>> tableSpecEntries(const fs::path& root) {
    std::vector<std::pair<std::string, Json>> out;
    for (const auto& s : tableSpecs(root, loadEntries(root))) out.emplace_back(s.id, s.entries);
    return out;
}

Rendered tablesRender(const fs::path& root, const Json& family) {
    const Entries entries = loadEntries(root);
    const auto specs = tableSpecs(root, entries);
    const Rows rows = tableRows(root, entries, family);
    Rendered out;
    for (const auto& s : specs) out.files[s.id + ".md"] = fragment(s, rows);
    std::vector<std::pair<std::pair<std::string, std::string>, std::string>> found;  // (folder, field) -> value
    for (const auto& s : specs)
        for (const auto& id : idsOf(s, rows)) {
            const Json& row = rows.byId.at(id);
            const Json& oc = row["outcome"];
            if (!(oc.isString() && (oc.asString() == "support" || oc.asString() == "null" || oc.asString() == "contrary")))
                continue;
            for (const auto& f : s.numbers) {
                const std::string value = renderValue(row[f], f, s.places.at(f));
                const std::pair<std::string, std::string> key{row["folder"].asString(), f};
                const auto it = std::find_if(found.begin(), found.end(), [&](const auto& x) { return x.first == key; });
                if (it == found.end()) found.push_back({key, value});
                else if (it->second != value) invalid(key.first + "/" + f + ": two table specs publish it with different places");
            }
        }
    std::vector<std::tuple<std::string, std::string, std::string>> nums;
    for (const auto& [k, v] : found) nums.emplace_back(k.first, k.second, v);
    const std::string ties = e29Ties(root, nums);
    std::sort(nums.begin(), nums.end());
    std::string text = "# Round 6 inline numbers\n\nRendered by `python -I scripts/experiments/evidence.py tables` from the "
                       "result files. Do not edit.\n";
    for (const auto& [d, f, v] : nums) text += "\n- " + d + "/" + f + ": <!-- r6:num " + d + "/" + f + " -->" + v;
    out.files["numbers.md"] = text + "\n" + ties;
    out.tables = specs.size();
    out.numbers = nums.size();
    return out;
}

// ---------------------------------------------------------------------------------------------------- drift check
namespace {

struct Line {
    std::string s;
    std::vector<std::uint32_t> cp;
    std::vector<std::size_t> at;  // byte offset per code point, plus the end
    explicit Line(std::string text) : s(std::move(text)) { cp = utf8CodePoints(s, &at); }
};

std::string rstripPy(const std::string& s) {
    std::vector<std::size_t> at;
    const auto cp = utf8CodePoints(s, &at);
    std::size_t e = cp.size();
    while (e > 0 && pyIsSpaceCp(cp[e - 1])) --e;
    return s.substr(0, at[e]);
}

// `E-\d\d/\w+` at code point k: the end, or 0.
std::size_t numIdAt(const Line& l, std::size_t k) {
    const auto& c = l.cp;
    if (k + 5 > c.size() || c[k] != 'E' || c[k + 1] != '-' || !pyIsDigitCp(c[k + 2]) || !pyIsDigitCp(c[k + 3]) || c[k + 4] != '/')
        return 0;
    std::size_t e = k + 5;
    while (e < c.size() && pyIsWordCp(c[e])) ++e;
    return e > k + 5 ? e : 0;
}

bool hasAt(const Line& l, std::size_t k, const std::string& lit) {  // ASCII literal at code point k
    if (k + lit.size() > l.cp.size()) return false;
    for (std::size_t i = 0; i < lit.size(); ++i)
        if (l.cp[k + i] != static_cast<unsigned char>(lit[i])) return false;
    return true;
}

// DRIFT_TOKEN `\[[^\]]*\]|<\s*\d+(?:\.\d+)?|-?\d+(?:\.\d+)?|[A-Za-z_]+|-` matched at code point k: the end, or k.
std::size_t tokenAt(const Line& l, std::size_t k) {
    const auto& c = l.cp;
    const std::size_t n = c.size();
    auto number = [&](std::size_t j) -> std::size_t {  // \d+(?:\.\d+)? at j: end or j
        std::size_t e = j;
        while (e < n && pyIsDigitCp(c[e])) ++e;
        if (e == j) return j;
        if (e + 1 < n && c[e] == '.' && pyIsDigitCp(c[e + 1])) {
            e += 1;
            while (e < n && pyIsDigitCp(c[e])) ++e;
        }
        return e;
    };
    if (k >= n) return k;
    if (c[k] == '[') {
        std::size_t e = k + 1;
        while (e < n && c[e] != ']') ++e;
        if (e < n) return e + 1;
    }
    if (c[k] == '<') {
        std::size_t j = k + 1;
        while (j < n && pyIsSpaceCp(c[j])) ++j;
        const std::size_t e = number(j);
        if (e > j) return e;
    }
    {
        const std::size_t j = c[k] == '-' ? k + 1 : k;
        const std::size_t e = number(j);
        if (e > j) return e;
    }
    {
        std::size_t e = k;
        while (e < n && ((c[e] >= 'A' && c[e] <= 'Z') || (c[e] >= 'a' && c[e] <= 'z') || c[e] == '_')) ++e;
        if (e > k) return e;
    }
    if (c[k] == '-') return k + 1;
    return k;
}

// DRIFT_NUMERAL `(?<![\w.\-])-?\d+(?:\.\d+)?`: every match (non-overlapping, left to right) as text.
std::vector<std::string> numerals(const std::string& text) {
    const Line l(text);
    const auto& c = l.cp;
    std::vector<std::string> out;
    std::size_t i = 0;
    while (i < c.size()) {
        const bool okBefore = i == 0 || !(pyIsWordCp(c[i - 1]) || c[i - 1] == '.' || c[i - 1] == '-');
        if (okBefore) {
            std::size_t j = c[i] == '-' ? i + 1 : i;
            std::size_t e = j;
            while (e < c.size() && pyIsDigitCp(c[e])) ++e;
            if (e > j) {
                if (e + 1 < c.size() && c[e] == '.' && pyIsDigitCp(c[e + 1])) {
                    e += 1;
                    while (e < c.size() && pyIsDigitCp(c[e])) ++e;
                }
                out.push_back(text.substr(l.at[i], l.at[e] - l.at[i]));
                i = e;
                continue;
            }
        }
        ++i;
    }
    return out;
}

// DRIFT_COMMENT `<!--.*?-->` replaced by one space.
std::string stripComments(const std::string& s) {
    std::string out;
    std::size_t i = 0;
    for (;;) {
        const auto open = s.find("<!--", i);
        if (open == std::string::npos) break;
        const auto close = s.find("-->", open + 4);
        if (close == std::string::npos) break;
        out += s.substr(i, open - i) + " ";
        i = close + 3;
    }
    return out + s.substr(i);
}

bool headingLine(const Line& l) {  // ^#{1,6}\s
    std::size_t h = 0;
    while (h < l.cp.size() && l.cp[h] == '#') ++h;
    return h >= 1 && h <= 6 && h < l.cp.size() && pyIsSpaceCp(l.cp[h]);
}

// DRIFT_OPEN `^<!-- r6:table (\S+)(?: [^>]*)? -->$`: the table id, or empty.
std::string openId(const Line& l) {
    const std::string pre = "<!-- r6:table ", post = " -->";
    const std::size_t n = l.cp.size();
    if (n < pre.size() + post.size() + 1 || !hasAt(l, 0, pre) || !hasAt(l, n - post.size(), post)) return {};
    std::size_t k = pre.size();
    const std::size_t end = n - post.size();
    while (k < end && !pyIsSpaceCp(l.cp[k])) ++k;
    if (k == pre.size()) return {};
    if (k < end) {
        if (l.cp[k] != ' ') return {};
        for (std::size_t j = k + 1; j < end; ++j)
            if (l.cp[j] == '>') return {};
    }
    return l.s.substr(l.at[pre.size()], l.at[k] - l.at[pre.size()]);
}

Json item(const char* kind, std::size_t line, const Json& marker, const Json& ms, const Json& rendered) {
    Json o = Json::object();
    o["kind"] = Json(kind);
    o["line"] = Json(static_cast<std::int64_t>(line));
    o["marker"] = marker;
    o["manuscript"] = ms;
    o["rendered"] = rendered;
    return o;
}

}  // namespace

Json driftCheck(const std::string& manuscript, const fs::path& tables) {
    // drift_fragments
    std::map<std::string, std::vector<std::string>> frags;
    std::map<std::string, std::string> nums;
    for (const auto& name : globNames(tables, ".md")) {
        const std::string raw = readBytes(tables / pathFromUtf8(name)).value_or("");
        if (!validUtf8(raw)) internal("UnicodeDecodeError in " + name);
        std::vector<std::string> lines;
        for (const auto& ln : splitLf(replaceAll(replaceAll(raw, "\r\n", "\n"), "\r", "\n"))) lines.push_back(rstripPy(ln));
        if (name == "numbers.md") {
            for (const auto& ln : lines) {
                const Line l(ln);
                if (!hasAt(l, 0, "- ")) continue;
                const std::size_t e = numIdAt(l, 2);
                if (!e) continue;
                const std::string id = ln.substr(l.at[2], l.at[e] - l.at[2]);
                const std::string mid = ": <!-- r6:num " + id + " -->";
                if (ln.compare(l.at[e], mid.size(), mid) != 0) continue;
                nums[id] = ln.substr(l.at[e] + mid.size());
            }
        } else {
            if (!lines.empty() && lines.back().empty()) lines.pop_back();
            frags[stem(name)] = lines;
        }
    }
    if (!validUtf8(manuscript)) internal("UnicodeDecodeError in the manuscript");
    std::vector<std::string> lines;
    for (const auto& ln : splitLf(replaceAll(manuscript, "\r\n", "\n"))) lines.push_back(rstripPy(ln));
    Json items = Json::array();
    std::int64_t marked = 0, total = 0, nTables = 0, nNumbers = 0;
    bool seen = false, inResults = false;
    std::size_t i = 0;
    auto lastIsUnclosedAt = [&](std::size_t no) {
        const auto& a = items.asArray();
        return !a.empty() && a.back()["kind"].asString() == "unclosed" && a.back()["line"].asInt() == static_cast<std::int64_t>(no);
    };
    while (i < lines.size()) {
        const Line l(lines[i]);
        const std::size_t no = i + 1;
        const std::string tid = openId(l);
        if (!tid.empty()) {
            seen = true;
            ++nTables;
            const auto fit = frags.find(tid);
            if (fit == frags.end())
                throw EvidenceError(kExitIo, "evidence.io.fragment", "line " + std::to_string(no) + ": table " + tid + " has no rendered fragment");
            const std::string close = "<!-- /r6:table " + tid + " -->";
            std::size_t end = lines.size();
            for (std::size_t j = i + 1; j < lines.size(); ++j)
                if (lines[j] == close) {
                    end = j;
                    break;
                }
            if (end == lines.size()) {
                items.push(item("unclosed", no, Json(tid), Json(lines[i]), Json(close)));
                end = lines.size() - 1;
            }
            const std::vector<std::string> region(lines.begin() + static_cast<std::ptrdiff_t>(i),
                                                  lines.begin() + static_cast<std::ptrdiff_t>(end + 1));
            const auto& frag = fit->second;
            std::optional<std::size_t> diff;
            for (std::size_t k = 0; k < std::max(region.size(), frag.size()); ++k)
                if (k >= region.size() || k >= frag.size() || region[k] != frag[k]) {
                    diff = k;
                    break;
                }
            if (diff && !lastIsUnclosedAt(no))
                items.push(item("table", no + std::min(*diff, region.size() - 1), Json(tid),
                                *diff < region.size() ? Json(region[*diff]) : Json(),
                                *diff < frag.size() ? Json(frag[*diff]) : Json()));
            if (inResults) {
                std::int64_t n = 0;
                for (const auto& r : region) n += static_cast<std::int64_t>(numerals(stripComments(r)).size());
                marked += n;
                total += n;
            }
            i = end + 1;
            continue;
        }
        if (lines[i] == "<!-- r6:results-section -->") {
            seen = true;
            inResults = true;
            ++i;
            continue;
        }
        const bool heading = headingLine(l);
        if (lines[i] == "<!-- /r6:results-section -->" || heading) {
            seen = seen || !heading;
            inResults = false;
            ++i;
            continue;
        }
        std::vector<std::string> rest;
        std::size_t pos = 0;  // byte offset
        const std::string& ln = lines[i];
        const std::string open = "<!-- r6:num ";
        std::size_t k = 0;  // code point scan position
        while (k < l.cp.size()) {
            if (!hasAt(l, k, open)) {
                ++k;
                continue;
            }
            const std::size_t e = numIdAt(l, k + open.size());
            if (!e || !hasAt(l, e, " -->")) {
                ++k;
                continue;
            }
            const std::size_t mEnd = e + 4;
            seen = true;
            ++nNumbers;
            const std::string nid = ln.substr(l.at[k + open.size()], l.at[e] - l.at[k + open.size()]);
            const auto nit = nums.find(nid);
            if (nit == nums.end())
                throw EvidenceError(kExitIo, "evidence.io.number", "line " + std::to_string(no) + ": number " + nid + " has no rendered value");
            const std::size_t tEnd = tokenAt(l, mEnd);
            const std::string value = ln.substr(l.at[mEnd], l.at[tEnd] - l.at[mEnd]);
            if (value != nit->second) items.push(item("number", no, Json(nid), Json(value), Json(nit->second)));
            if (inResults) {
                const auto n = static_cast<std::int64_t>(numerals(value).size());
                marked += n;
                total += n;
            }
            rest.push_back(ln.substr(pos, l.at[k] - pos));
            pos = l.at[mEnd] + value.size();
            k = mEnd;
        }
        rest.push_back(pos <= ln.size() ? ln.substr(pos) : std::string());
        if (inResults) {
            std::string joined;
            for (std::size_t r = 0; r < rest.size(); ++r) joined += (r ? " " : "") + rest[r];
            for (const auto& um : numerals(stripComments(joined))) {
                ++total;
                items.push(item("unmarked", no, Json(), Json(um), Json()));
            }
        }
        ++i;
    }
    Json cov = Json::object();
    cov["marked"] = Json(marked);
    cov["total"] = Json(total);
    cov["ratio"] = total ? Json(pyRound(static_cast<double>(marked) / static_cast<double>(total), 4)) : Json(static_cast<std::int64_t>(0));
    Json regions = Json::object();
    regions["numbers"] = Json(nNumbers);
    regions["tables"] = Json(nTables);
    Json warnings = Json::array();
    if (!seen) warnings.push(Json("no r6 marker in the manuscript"));
    Json r = Json::object();
    r["schema"] = Json("midigenesis.r6.drift_check.v1");
    r["outcome"] = Json(items.asArray().empty() ? "clean" : "drift");
    r["items"] = items;
    r["coverage"] = cov;
    r["regions"] = regions;
    r["warnings"] = warnings;
    return r;
}

}  // namespace mgevidence
