// See cards.h. Wording, order and the JSON forms follow evidence.py (MG-807) exactly; the fold raises the Python
// exception text for the malformed side-file shapes the pipeline can meet (a missing key, a short or non-list matrix,
// a non-number cell, a non-object row), so a refused entry names the same reason.
#include "cards.h"

#include "canonjson.h"
#include "cli.h"
#include "entries.h"
#include "experiments.h"
#include "frozen_paths.h"
#include "proc.h"
#include "pyfmt.h"
#include "results.h"

#include "midigenesis/analysis/experiment_stats.h"
#include "midigenesis/core/platform.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <utility>

#if defined(_WIN32)
// The CRT's <process.h> is shadowed by tools/ledger/process.h on the include path; declare the one function needed.
extern "C" int __cdecl _getpid(void);
#define MG_GETPID _getpid
#else
#include <unistd.h>
#define MG_GETPID getpid
#endif

namespace mgevidence {

namespace {

using mg::Json;

const Json kNull;
const std::vector<std::pair<std::string, std::string>> kSources = {
    {"E41", "pairs.json"}, {"E43", "metrics.json"}, {"E44", "matrix.json"}};
const std::string kValidityDir = std::string(kResultsDir) + "/validity";
// MG-3587 (research ruling 255; owner approved 2026-12-14 10:13 EST, decision 89): results run on the RC1 frozen build, which the owner made
// exploratory on 2026-12-09, carry this standing in the index and the summary, never "confirmatory". RC1 means the
// result's manifest.json evidence_source_commit is the RC1 source commit: the fixed kRc1SourceCommit, or the source_commit
// of the MG-769 evidence-build record, whether that record is live in kRc1BuildRecord or named in the `supersedes` of a
// newer record there (so a later record, such as MG-3585, cannot drop the label). Any other folded entry gets no
// standing. The frozen result.json files are not changed.
const std::string kRc1BuildRecord =  // evidence-build.json beside the results folder
    pathToUtf8(fs::path(pathFromUtf8(kResultsDir)).parent_path() / "evidence-build.json");
const std::string kRc1SourceCommit = "3190b5597e03c27e7654af6060f7b9c455e4675c";  // MG-769 freeze build
const std::string kRc1Standing = "exploratory RC1 result (owner 2026-12-09; not confirmatory evidence)";
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

// A dict key the fold stores: strings (the metric registry's ids). Python accepts other hashables here but then fails
// outside the fold when it compares them with the registry; mg_evidence reports that as an internal error.
std::string keyOf(const Json& v) {
    hashable(v);
    if (!v.isString())
        throw EvidenceError(kExitInternal, "evidence.internal.metric_key",
                            "a side-file metric or relation is a " + pyTypeName(v) + ", not a string");
    return v.asString();
}

bool isNumberLike(const Json& v) { return v.isNumber() || v.isBool(); }  // isinstance(x, (int, float))
double num(const Json& v) { return v.isBool() ? (v.asBool() ? 1.0 : 0.0) : v.asDouble(); }

Json support(const std::string& verdict, const Json& estimate = kNull, const Json& interval = kNull) {
    Json out = Json::object();
    out["verdict"] = Json(verdict);
    if (estimate.isNumber() && std::isfinite(estimate.asDouble())) out["estimate"] = estimate;
    if (interval.isArray() && interval.asArray().size() == 2) {
        const auto& iv = interval.asArray();
        bool ok = true;
        for (const auto& x : iv) ok = ok && isNumberLike(x) && std::isfinite(num(x));
        if (ok && num(iv[0]) <= num(iv[1])) out["interval"] = interval;
    }
    return out;
}

int supportRank(const std::string& v) { return v == "not_supported" ? 0 : v == "undetermined" ? 1 : 2; }

Json toObject(std::map<std::string, Json>& rows) {
    Json out = Json::object();
    for (auto& [k, v] : rows) out[k] = v;
    return out;
}

Json foldE41(const Json& side) {
    std::map<std::string, Json> rows;
    for (const auto& p : pyTruthy(side) ? pyIter(side) : std::vector<Json>{}) {
        const Json& state = pyGet(p, "state");
        hashable(state);
        const std::string s = state.isString() ? state.asString() : std::string();
        const std::string word = s == "held" ? "holds" : s == "violated" ? "fails" : "";
        if (word.empty()) continue;
        const std::string metric = keyOf(pyItem(p, "metric"));
        auto it = rows.find(metric);
        if (it == rows.end()) {
            Json row = Json::object();
            row["metric"] = Json(metric);
            row["relations"] = Json::object();
            it = rows.emplace(metric, row).first;
        }
        const std::string relation = keyOf(pyItem(p, "relation"));
        it->second["relations"][relation] = Json(word);
    }
    return toObject(rows);
}

Json foldE43(const Json& res, const Json& side) {
    std::map<std::string, Json> rows;
    if (pyEqual(pyGet(res, "outcome"), Json("not_estimable")) || !pyTruthy(side)) {
        const Json& sec = pyGet(res, "secondary");
        const Json secd = pyTruthy(sec) ? sec : Json::object();
        const Json& cm = pyGet(secd, "construct_map");
        const Json cmap = pyTruthy(cm) ? cm : Json::object();
        if (!cmap.isObject()) raise("AttributeError", "'" + pyTypeName(cmap) + "' object has no attribute 'values'");
        std::set<std::string> metrics;
        for (const auto& kv : cmap.asObject()) {
            for (const auto& pair : pyIter(kv.second)) {
                const auto parts = pyIter(pair);
                if (parts.size() < 2)
                    raise("ValueError", "not enough values to unpack (expected 2, got " + std::to_string(parts.size()) + ")");
                if (parts.size() > 2) raise("ValueError", "too many values to unpack (expected 2)");
                metrics.insert(keyOf(parts[0]));
            }
        }
        for (const auto& r : pyTruthy(side) ? pyIter(side) : std::vector<Json>{})
            if (!pyTruthy(pyGet(r, "control"))) metrics.insert(keyOf(pyItem(r, "metric")));
        Json out = Json::object();
        for (const auto& m : metrics) {
            Json row = Json::object();
            row["metric"] = Json(m);
            row["known_groups"] = support("undetermined");
            row["monotonicity"] = support("undetermined");
            out[m] = row;
        }
        return out;
    }
    for (const auto& r : pyIter(side)) {
        if (!pyEqual(pyGet(r, "stratum"), Json("H")) || pyTruthy(pyGet(r, "control"))) continue;
        const Json& verdict = pyGet(r, "verdict");
        hashable(verdict);
        const std::string vs = verdict.isString() ? verdict.asString() : std::string();
        const std::string mv = vs == "holds" ? "supported" : vs == "fails" ? "not_supported" : "undetermined";
        const Json mono = support(mv, pyGet(r, "median_song_rho"), pyGet(r, "median_interval"));
        const Json& a = pyGet(r, "auc");
        const Json auc = pyTruthy(a) ? a : Json::object();
        const Json& i = pyGet(auc, "interval");
        Json iv = i;
        if (!pyTruthy(i)) {
            iv = Json::array();
            iv.push(Json());
            iv.push(Json());
        }
        const Json lo = pyIndex(iv, 0);
        std::string kv;
        if (isNumberLike(lo) && num(lo) > 0.5) {
            kv = "supported";
        } else {
            const Json hi = pyIndex(iv, 1);
            kv = isNumberLike(hi) && num(hi) <= 0.5 ? "not_supported" : "undetermined";
        }
        const Json kg = support(kv, pyGet(auc, "estimate"), iv);
        const std::string metric = keyOf(pyItem(r, "metric"));
        auto it = rows.find(metric);
        if (it != rows.end()) {
            const std::pair<const char*, const Json*> both[] = {{"known_groups", &kg}, {"monotonicity", &mono}};
            for (const auto& [k, v] : both)
                if (supportRank((*v)["verdict"].asString()) < supportRank(std::as_const(it->second)[k]["verdict"].asString()))
                    it->second[k] = *v;
        } else {
            Json row = Json::object();
            row["metric"] = Json(metric);
            row["known_groups"] = kg;
            row["monotonicity"] = mono;
            rows.emplace(metric, row);
        }
    }
    return toObject(rows);
}

Json foldE44(const Json& side) {
    if (!pyTruthy(side)) return Json::object();
    const Json& namesJ = pyItem(side, "metrics");
    // rho = [[nan if v is None else v for v in row] for row in side["rho"]]
    std::vector<std::vector<Json>> cells;
    for (const auto& row : pyIter(pyItem(side, "rho"))) cells.push_back(pyIter(row));
    std::vector<std::string> names;
    for (const auto& m : pyIter(namesJ)) names.push_back(keyOf(m));
    const std::size_t n = names.size();
    auto at = [&](std::size_t i, std::size_t j) {
        if (i >= cells.size() || j >= cells[i].size()) raise("IndexError", "list index out of range");
        const Json& v = cells[i][j];
        if (!v.isNull() && !isNumberLike(v)) raise("TypeError", "bad operand type for abs(): '" + pyTypeName(v) + "'");
    };
    // stats.average_linkage reads rho[a][b] for every pair of sorted singletons first, then other orientations.
    std::map<std::string, std::size_t> ix;
    for (std::size_t i = 0; i < n; ++i) ix[names[i]] = i;  // a repeated name keeps its last index, as a dict does
    std::vector<std::string> sorted = names;
    std::sort(sorted.begin(), sorted.end());
    if (n > 1) {
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = i + 1; j < n; ++j) at(ix[sorted[i]], ix[sorted[j]]);
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < n; ++j)
                if (i != j) at(ix[names[i]], ix[names[j]]);
    }
    std::vector<std::vector<double>> rho(std::max(cells.size(), n));
    for (std::size_t i = 0; i < cells.size(); ++i)
        for (const auto& v : cells[i]) rho[i].push_back(v.isNull() || !isNumberLike(v) ? kNaN : num(v));
    for (auto& r : rho)
        if (r.size() < n) r.resize(n, kNaN);
    Json out = Json::object();
    const Json clusters = mg::xstats::clustersAt(names, rho);  // kept alive for the loop
    for (const auto& c : clusters.asArray()) {
        const auto& members = c.asArray();
        for (const auto& mj : members) {
            const std::string m = mj.asString();
            Json partners = Json::array();
            if (members.size() > 1)
                for (const auto& oj : members) {
                    const std::string o = oj.asString();
                    if (o == m) continue;
                    const Json& v = cells[ix[m]][ix[o]];
                    if (v.isNull() || !std::isfinite(num(v))) continue;
                    Json p = Json::object();
                    p["metric"] = Json(o);
                    if (v.isInt()) p["rho"] = v;  // round(int, 6) stays an int
                    else if (v.isBool()) p["rho"] = Json(static_cast<std::int64_t>(v.asBool() ? 1 : 0));
                    else p["rho"] = Json(pyRound(v.asDouble(), 6));
                    partners.push(p);
                }
            Json red = Json::object();
            red["cluster"] = Json(members.size() > 1 ? members[0].asString() : std::string("none"));
            red["partners"] = partners;
            Json row = Json::object();
            row["metric"] = Json(m);
            row["redundancy"] = red;
            out[m] = row;
        }
    }
    return out;
}

// One call of the shipped renderer; its `result`. Refusal -> exit 5 naming it.
Json cardRender(const fs::path& root, const fs::path& studio, const std::vector<std::string>& files = {},
                const std::string& markdown = {}) {
    static const bool envSet = mg::platform::setEnv("QT_QPA_PLATFORM", "offscreen");
    (void)envSet;
    std::vector<std::string> args = {"studio", "metrics", "card", "--all"};
    if (!files.empty()) {
        std::string joined;
        for (std::size_t i = 0; i < files.size(); ++i) joined += (i ? "," : "") + files[i];
        args.push_back("--results");
        args.push_back(joined);
    }
    if (!markdown.empty()) {
        args.push_back("--markdown");
        args.push_back(markdown);
        args.push_back("--overwrite");
    }
    args.push_back("--json");
    const std::string name = pathToUtf8(studio.filename());
    const ProcResult r = runProgram(pathToUtf8(studio), args, root);
    if (r.rc == -1 && r.out.empty())
        throw EvidenceError(kExitIo, "evidence.io.renderer", "card renderer " + name + " failed: cannot start it");
    std::string why;
    const auto doc = parseJson(r.out, &why);
    if (!doc) throw EvidenceError(kExitIo, "evidence.io.renderer", "card renderer " + name + " failed: " + why);
    if (!doc->isObject() || !pyTruthy((*doc)["ok"])) {
        const Json& err = doc->isObject() ? (*doc)["error"] : kNull;
        const Json msg = err.isObject() ? err["message"] : Json();
        throw EvidenceError(kExitValidation, "evidence.validation.renderer", "card renderer refused: " + pyStr(msg));
    }
    return (*doc)["result"];
}

std::vector<Json> cardsOf(const Json& result) {
    return result["cards"].isArray() ? result["cards"].asArray() : std::vector<Json>{};
}

struct Counts {
    std::int64_t failing = 0, redundant = 0, undetermined = 0, untested = 0;
    Json json() const {
        Json o = Json::object();
        o["failing"] = Json(failing);
        o["redundant"] = Json(redundant);
        o["undetermined"] = Json(undetermined);
        o["untested"] = Json(untested);
        return o;
    }
};

std::string verdictOf(const Json& v) { return v["verdict"].asString(); }

Counts cardCounts(const std::vector<Json>& cards) {
    Counts n;
    for (const auto& c : cards) {
        const Json& r = c["results"];
        std::vector<std::string> vs;
        for (const auto& kv : r["relations"].asObject()) vs.push_back(verdictOf(kv.second));
        vs.push_back(verdictOf(r["known_groups"]));
        vs.push_back(verdictOf(r["monotonicity"]));
        for (const auto& v : vs) {
            n.failing += (v == "fails" || v == "not_supported");
            n.undetermined += v == "undetermined";
            n.untested += v == "untested";
        }
        const Json& red = r["redundancy"];
        n.untested += verdictOf(red) == "untested";
        n.redundant += verdictOf(red) != "untested" && !pyEqual(red["cluster"], Json("none"));
    }
    return n;
}

std::string countsLine(const Counts& n) {
    return "Counts: failing " + std::to_string(n.failing) + ", redundant " + std::to_string(n.redundant) +
           ", undetermined " + std::to_string(n.undetermined) + ", untested " + std::to_string(n.untested) + ".";
}

std::string orDash(const Json& v) { return pyTruthy(v) ? pyStr(v) : std::string("-"); }

std::string summaryMd(const std::vector<Json>& cards, const Json& index) {
    std::map<std::string, Json> src;
    for (const auto& f : index["files"].asArray()) src[f["file"].asString()] = f;
    auto cite = [&](const Json& v) {
        const Json& c = v["citation"];
        const Json f = pyTruthy(c) && c.isObject() ? c["file"] : Json();
        const auto it = f.isString() ? src.find(f.asString()) : src.end();
        return "`" + pyStr(f) + "` | `" + (it != src.end() ? pyStr(std::as_const(it->second)["source_result"]) : std::string("-")) + "`";
    };
    std::vector<std::string> lines = {
        "# Round 6 validity summary", "",
        "Written by `python -I scripts/experiments/evidence.py validity write` (MG-807) from the E41, E43 and E44 "
        "results read through the results registry; the metric cards in metric-cards/ are rendered from the same "
        "card-results files. Do not edit. Null, contrary and not-estimable results are listed like supporting ones; "
        "metric values are diagnostic, not quality.",
        "", countsLine(cardCounts(cards)), "", "## Entries", "", "| entry | state | outcome | card-results file | reason |",
        "|---|---|---|---|---|"};
    for (const auto& e : index["entries"].asArray()) {
        const Json& reason = e["reason"];
        const std::string outcome = orDash(e["outcome"]) + (pyTruthy(e["standing"]) ? ", " + pyStr(e["standing"]) : "");
        lines.push_back("| " + pyStr(e["entry"]) + " | " + pyStr(e["state"]) + " | " + outcome + " | " +
                        (pyTruthy(e["file"]) ? "`" + pyStr(e["file"]) + "`" : std::string("-")) + " | " +
                        cell(pyTruthy(reason) ? reason : Json("-")) + " |");
    }
    std::vector<std::string> fail, und;
    std::map<std::string, std::vector<std::pair<std::string, Json>>> red;
    for (const auto& c : cards) {
        const Json& r = c["results"];
        const std::string id = pyStr(c["id"]);
        std::vector<std::pair<std::string, Json>> fields;
        for (const auto& [k, v] : r["relations"].asObject()) fields.emplace_back("relation " + k, v);
        fields.emplace_back("known groups", r["known_groups"]);
        fields.emplace_back("monotonicity", r["monotonicity"]);
        for (const auto& [name, v] : fields) {
            std::string extra;
            for (const char* k : {"estimate", "interval"})
                if (v.contains(k)) extra += std::string(", ") + k + " " + cell(v[k]);
            const std::string vd = verdictOf(v);
            if (vd == "fails" || vd == "not_supported")
                fail.push_back("| `" + id + "` | " + name + " | " + vd + extra + " | " + cite(v) + " |");
            else if (vd == "undetermined")
                und.push_back("| `" + id + "` | " + name + " | undetermined" + extra + " | " + cite(v) + " |");
        }
        const Json& rd = r["redundancy"];
        if (verdictOf(rd) != "untested" && !pyEqual(rd["cluster"], Json("none")))
            red[pyStr(rd["cluster"])].emplace_back(id, rd);
    }
    const std::vector<std::string> head = {"| metric | field | verdict | card-results file | source result |",
                                           "|---|---|---|---|---|"};
    auto add = [&](const std::vector<std::string>& v) { lines.insert(lines.end(), v.begin(), v.end()); };
    add({"", "## Failing relations and unsupported validity results", ""});
    add(head);
    add(fail.empty() ? std::vector<std::string>{"| - | - | - | - | - |"} : fail);
    add({"", "## Undetermined results", ""});
    add(head);
    add(und.empty() ? std::vector<std::string>{"| - | - | - | - | - |"} : und);
    add({"", "## Redundancy clusters", "", "| cluster | metrics | card-results file | source result |", "|---|---|---|---|"});
    for (const auto& [k, ms] : red) {
        std::string names;
        for (std::size_t i = 0; i < ms.size(); ++i) names += (i ? ", " : "") + ("`" + ms[i].first + "`");
        lines.push_back("| `" + k + "` | " + names + " | " + cite(ms[0].second) + " |");
    }
    if (red.empty()) lines.push_back("| - | - | - | - |");
    std::int64_t uRel = 0, uKg = 0, uMono = 0, uRed = 0;
    for (const auto& c : cards) {
        const Json& r = c["results"];
        for (const auto& kv : r["relations"].asObject()) uRel += verdictOf(kv.second) == "untested";
        uKg += verdictOf(r["known_groups"]) == "untested";
        uMono += verdictOf(r["monotonicity"]) == "untested";
        uRed += verdictOf(r["redundancy"]) == "untested";
    }
    add({"", "## Untested fields", "", "| field | untested |", "|---|---|", "| relations | " + std::to_string(uRel) + " |",
         "| known groups | " + std::to_string(uKg) + " |", "| monotonicity | " + std::to_string(uMono) + " |",
         "| redundancy | " + std::to_string(uRed) + " |"});
    Json found = Json::object();
    for (const auto& e : index["entries"].asArray())
        if (pyEqual(e["entry"], Json("E44"))) {
            found = e;
            break;
        }
    const Json& e44 = found;
    const Json& en = e44["effective_number"];
    const Json p = pyTruthy(en) ? en : Json::object();
    add({"", "## Effective number of metrics (E44)", ""});
    if (pyEqual(e44["state"], Json("folded")) && !p["estimate"].isNull()) {
        lines.push_back("Participation ratio " + cell(p["estimate"]) + ", interval [" + cell(p["interval"]) + "] (" +
                        pyStr(e44["outcome"]) + "; `" + kResultsDir + "/E-44/result.json`).");
    } else {
        const std::string st = e44.contains("state") ? pyStr(e44["state"]) : std::string("not run");
        lines.push_back(st == "not run" ? std::string("not run.") : "not available (" + st + "; " + orDash(e44["outcome"]) + ").");
    }
    std::string out;
    for (std::size_t i = 0; i < lines.size(); ++i) out += (i ? "\n" : "") + lines[i];
    return out + "\n";
}

// Python read_text: universal newlines.
std::string universalNewlines(const std::string& s) { return replaceAll(replaceAll(s, "\r\n", "\n"), "\r", "\n"); }

std::vector<std::string> splitOn(const std::string& s, const std::string& sep) {
    std::vector<std::string> out;
    std::size_t start = 0;
    for (;;) {
        const std::size_t at = s.find(sep, start);
        out.push_back(s.substr(start, at == std::string::npos ? std::string::npos : at - start));
        if (at == std::string::npos) return out;
        start = at + sep.size();
    }
}

Counts indexCounts(const std::string& text) {
    Counts n;
    for (const auto& ln : splitLf(replaceAll(text, "\r\n", "\n"))) {
        std::string t = pyStrip(ln);
        std::size_t b = 0, e = t.size();
        while (b < e && t[b] == '|') ++b;
        while (e > b && t[e - 1] == '|') --e;
        std::vector<std::string> cells;
        for (const auto& c : splitOn(t.substr(b, e - b), " | ")) cells.push_back(pyStrip(c));
        if (!startsWith(ln, "| [`") || cells.size() != 7) continue;
        std::vector<std::int64_t> hfu;
        for (const auto& raw : splitOn(cells[3], " / ")) {
            const std::string part = pyStrip(raw);
            std::size_t used = 0;
            long long v = 0;
            try {
                v = std::stoll(part, &used);
            } catch (const std::exception&) {
                used = 0;
            }
            if (part.empty() || used != part.size())
                throw EvidenceError(kExitInternal, "evidence.internal.index_counts",
                                    "invalid literal for int() with base 10: " + pyReprStr(part));
            hfu.push_back(v);
        }
        if (hfu.size() != 3)
            throw EvidenceError(kExitInternal, "evidence.internal.index_counts",
                                "metric-cards/index.md counts are not three numbers");
        const std::string &kg = cells[4], &mono = cells[5], &red = cells[6];
        n.failing += hfu[1] + (kg == "not_supported") + (mono == "not_supported");
        n.undetermined += (kg == "undetermined") + (mono == "undetermined");
        n.untested += hfu[2] + (kg == "untested") + (mono == "untested") + (red == "untested");
        n.redundant += startsWith(red, "cluster ") && red != "cluster none";
    }
    return n;
}

Json listOf(const std::vector<std::string>& v) {
    Json a = Json::array();
    for (const auto& s : v) a.push(Json(s));
    return a;
}

Json optStr(const std::optional<std::string>& s) { return s ? Json(*s) : Json(); }

// Python sorted() of Path objects in one folder: case-folded names on Windows.
std::string nameKey(const std::string& n) {
#if defined(_WIN32)
    return asciiLower(n);
#else
    return n;
#endif
}

std::vector<std::string> mdNames(const fs::path& dir) {
    std::vector<std::pair<std::string, std::string>> v;
    std::error_code ec;
    if (!fs::is_directory(dir, ec)) return {};
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        if (endsWith(name, ".md")) v.emplace_back(nameKey(name), name);
    }
    std::sort(v.begin(), v.end());
    std::vector<std::string> out;
    for (auto& p : v) out.push_back(p.second);
    return out;
}

}  // namespace

Json foldSide(const std::string& eid, const Json& res, const Json& side) {
    if (eid == "E41") return foldE41(side);
    if (eid == "E43") return foldE43(res, side);
    return foldE44(side);
}

Json validityFold(const fs::path& root, const fs::path& studio) {
    // The index is held at its current main bytes until the owner authorizes MG-3587: refuse before writing anything.
    refuseFrozen(root, kValidityDir + "/index.json");
    const Json reg = resultsBuild(root);
    std::map<std::string, Json> rows;
    for (const auto& r : reg["entries"].asArray()) rows[r["id"].asString()] = r;
    const Entries frozen = loadEntries(root);
    std::set<std::string> known;
    for (const auto& c : cardsOf(cardRender(root, studio))) known.insert(pyStr(c["id"]));
    const fs::path out = root / pathFromUtf8(kValidityDir);
    std::error_code ec;
    fs::create_directories(out, ec);
    std::vector<fs::path> old;
    for (fs::directory_iterator it(out, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = pathToUtf8(it->path().filename());
        if (startsWith(name, "E-") && endsWith(name, ".json")) old.push_back(it->path());
    }
    for (const auto& p : old) fs::remove(p, ec);
    Json files = Json::array(), refused = Json::array(), notRun = Json::array(), ientries = Json::array();
    for (const auto& [eid, sideName] : kSources) {
        const Entry* e = frozen.find(eid);
        const Json row = rows.count(eid) ? rows[eid] : Json::object();
        const fs::path folder = e ? root / kResultsDir / pathFromUtf8("E-" + e->number) : fs::path();
        const std::optional<Json> resOpt = e ? readJson(folder / "result.json") : std::nullopt;
        if (e && !resOpt) {
            notRun.push(Json(eid));
            Json x = Json::object();
            x["entry"] = Json(eid);
            x["state"] = Json("not run");
            ientries.push(x);
            continue;
        }
        std::optional<std::string> why;
        if (!e) why = "not in the experiments file";
        const Json res = (resOpt && pyTruthy(*resOpt)) ? *resOpt : Json::object();
        const std::optional<std::string> disk = e ? sha256File(folder / "result.json") : std::nullopt;
        std::vector<std::string> problems;
        for (const auto& p : reg["problems"].asArray()) {
            const std::string s = p.asString();
            if (startsWith(s, eid + ":") || (e && startsWith(s, "E-" + e->number + ":"))) problems.push_back(s);
        }
        if (!why && !problems.empty()) {
            std::string j;
            for (std::size_t i = 0; i < problems.size(); ++i) j += (i ? "; " : "") + problems[i];
            why = "results registry: " + j;
        } else if (!why && !pyEqual(row["result_sha256"], optStr(disk))) {
            why = "result.json sha256 " + disk.value_or("None") + " differs from the registry's " + pyStr(row["result_sha256"]);
        }
        // Gate-prep fix 2026-12-14 (second reader L1): an outcome that is not a string (JSON null, a missing key, or a result.json that
        // is not an object) is refused; it would otherwise fold as "folded" with no metric cells.
        if (!why && !(resOpt && resOpt->isObject() && (*resOpt)["outcome"].isString()))
            why = "result.json outcome " +
                  (resOpt && resOpt->isObject() ? pyReprAll((*resOpt)["outcome"]) : std::string("missing (not an object)")) +
                  " is not a string";
        // Gate-prep fix 2026-12-14 (research ruling 255, second reader M1): only an explicit "outcome": "not_run" string in result.json
        // (such as the RC1 E44 record of the owner's 12-12 decision) folds as not run, and only once the registry has no
        // problem for the entry and the committed results/registry.json holds this very result.json (same sha256). A null
        // or unknown outcome, or a not_run file that differs from the committed registry, is refused below.
        if (!why && res.isObject() && res["outcome"].isString() && res["outcome"].asString() == "not_run") {
            const std::optional<Json> committed = readJson(root / kResultsDir / "registry.json");
            Json have;
            if (committed && committed->isObject() && (*committed)["entries"].isArray())
                for (const auto& r : (*committed)["entries"].asArray())
                    if (pyEqual(r["id"], Json(eid))) have = r["result_sha256"];
            if (!pyEqual(have, optStr(disk))) {
                why = "not_run result.json sha256 " + disk.value_or("None") + " differs from the committed registry's " +
                      pyStr(have);
            } else {
                notRun.push(Json(eid));
                Json x = Json::object();
                x["entry"] = Json(eid);
                x["state"] = Json("not run");
                ientries.push(x);
                continue;
            }
        }
        const fs::path sidePath = e ? folder / pathFromUtf8(sideName) : fs::path();
        std::optional<Json> side;
        if (!why && fs::is_regular_file(sidePath, ec)) side = readJson(sidePath);
        // Gate-prep fix 2026-12-14 (research ruling 255): an estimated result (support, contrary or null) names its metric cells only
        // in its side file; without that file a fold would claim the entry with no cells and leave every cell untested.
        const Json& outc = res["outcome"];
        if (!why && !side && (pyEqual(outc, Json("support")) || pyEqual(outc, Json("contrary")) || pyEqual(outc, Json("null"))))
            why = sideName + " missing beside the " + pyStr(outc) + " result: its metric cells cannot be folded";
        Json folded = Json::object();
        if (!why) {
            try {
                folded = foldSide(eid, res, side ? *side : Json());
            } catch (const PyError& ex) {
                why = sideName + " malformed (" + ex.type + ": " + ex.text + ")";
            }
        }
        std::set<std::string> unknown;
        for (const auto& kv : folded.asObject()) {
            const Json& r = kv.second;
            if (!known.count(r["metric"].asString())) unknown.insert(r["metric"].asString());
            if (r.contains("redundancy"))
                for (const auto& p : r["redundancy"]["partners"].asArray())
                    if (!known.count(p["metric"].asString())) unknown.insert(p["metric"].asString());
        }
        if (!why && !unknown.empty()) {
            std::string j;
            for (const auto& u : unknown) j += (j.empty() ? "" : ", ") + u;
            why = "metric not in the metric registry: " + j;
        }
        if (why) {
            Json rf = Json::object();
            rf["entry"] = Json(eid);
            rf["reason"] = Json(*why);
            refused.push(rf);
            Json x = Json::object();
            x["entry"] = Json(eid);
            x["state"] = Json("refused");
            x["outcome"] = res["outcome"];
            x["reason"] = Json(*why);
            ientries.push(x);
            continue;
        }
        Json doc = Json::object();
        doc["schema"] = Json(kCardResultsSchema);
        doc["entry"] = Json("E-" + e->number);
        doc["entry_hash"] = Json(e->sha256);
        Json metrics = Json::array();
        for (const auto& kv : folded.asObject()) metrics.push(kv.second);
        doc["metrics"] = metrics;
        const std::string rel = kValidityDir + "/E-" + e->number + ".json";
        const std::string data = dumps(doc, Form::Indent1) + "\n";
        if (!atomicWrite(root / pathFromUtf8(rel), data))
            throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + rel);
        Json f = Json::object();
        f["file"] = Json(rel);
        f["sha256"] = Json(sha256(data));
        f["entry"] = Json(eid);
        f["source_result"] = Json(std::string(kResultsDir) + "/E-" + e->number + "/result.json");
        f["source_result_sha256"] = optStr(disk);
        f["source_side"] = side ? Json(std::string(kResultsDir) + "/E-" + e->number + "/" + sideName) : Json();
        f["source_side_sha256"] = side ? optStr(sha256File(sidePath)) : Json();
        files.push(f);
        const Json& pr = res["primary"];
        const Json prim = pyTruthy(pr) ? pr : Json::object();
        Json x = Json::object();
        x["entry"] = Json(eid);
        x["state"] = Json("folded");
        x["outcome"] = res["outcome"];
        {
            std::set<std::string> rc1Commits = {kRc1SourceCommit};
            const auto addMg769 = [&rc1Commits](const Json& rec) {
                if (rec.isObject() && pyEqual(rec["feature"], Json("MG-769")) && rec["source_commit"].isString())
                    rc1Commits.insert(rec["source_commit"].asString());
            };
            if (const std::optional<Json> build = readJson(root / pathFromUtf8(kRc1BuildRecord)); build && build->isObject()) {
                addMg769(*build);
                const Json& sup = (*build)["supersedes"];
                if (sup.isArray())
                    for (const auto& s : sup.asArray()) addMg769(s);
                else
                    addMg769(sup);
            }
            const std::optional<Json> man = readJson(folder / "manifest.json");
            const Json& esc = man && man->isObject() ? (*man)["evidence_source_commit"] : Json();
            if (esc.isString() && rc1Commits.count(esc.asString())) x["standing"] = Json(kRc1Standing);
        }
        x["file"] = Json(rel);
        x["reason"] = res["reason"];
        x["metrics"] = Json(static_cast<std::int64_t>(folded.size()));
        if (eid == "E44") {
            Json en = Json::object();
            en["estimate"] = prim["estimate"];
            en["interval"] = prim["interval"];
            x["effective_number"] = en;
        } else {
            x["effective_number"] = Json();
        }
        ientries.push(x);
    }
    Json index = Json::object();
    index["schema"] = Json(kValidityIndexSchema);
    index["files"] = files;
    index["refused"] = refused;
    index["not_run"] = notRun;
    index["entries"] = ientries;
    std::vector<std::string> fileList;
    for (const auto& f : files.asArray()) fileList.push_back(f["file"].asString());
    if (!atomicWrite(out / "index.json", dumps(index, Form::Indent1) + "\n"))
        throw EvidenceError(kExitIo, "evidence.io.write", "cannot write " + kValidityDir + "/index.json");
    fs::create_directories(root / kMetricCardsDir, ec);
    const auto cards = cardsOf(cardRender(root, studio, fileList, kMetricCardsDir));
    if (!atomicWrite(root / kValiditySummaryFile, summaryMd(cards, index)))
        throw EvidenceError(kExitIo, "evidence.io.write", std::string("cannot write ") + kValiditySummaryFile);
    Json r = Json::object();
    r["schema"] = Json(kValiditySchema);
    r["outcome"] = Json("complete");
    Json folded = Json::array();
    for (const auto& f : files.asArray()) folded.push(f["entry"]);
    r["folded"] = folded;
    r["refused"] = refused;
    r["not_run"] = notRun;
    r["counts"] = cardCounts(cards).json();
    return r;
}

Json validitySummaryCheck(const fs::path& root) {
    const fs::path idx = root / kMetricCardsDir / "index.md";
    const fs::path summ = root / kValiditySummaryFile;
    std::error_code ec;
    if (!fs::is_regular_file(idx, ec) || !fs::is_regular_file(summ, ec))
        throw EvidenceError(kExitIo, "evidence.io.missing",
                            std::string(kMetricCardsDir) + "/index.md or " + kValiditySummaryFile + " missing");
    const Counts n = indexCounts(universalNewlines(readBytes(idx).value_or("")));
    bool ok = false;
    for (const auto& l : splitLf(universalNewlines(readBytes(summ).value_or(""))))
        if (l == countsLine(n)) ok = true;
    Json r = Json::object();
    r["schema"] = Json(kValiditySchema);
    r["outcome"] = Json(ok ? "ok" : "stale");
    r["counts"] = n.json();
    Json findings = Json::array();
    if (!ok) findings.push(Json(std::string(kValiditySummaryFile) + " does not state `" + countsLine(n) + "`"));
    r["findings"] = findings;
    return r;
}

Json validityCheck(const fs::path& root, const fs::path& studio) {
    std::vector<std::string> broken, stale;
    const auto index = readJson(root / pathFromUtf8(kValidityDir) / "index.json");
    if (!index || !index->isObject() || !pyEqual((*index)["schema"], Json(kValidityIndexSchema)))
        throw EvidenceError(kExitIo, "evidence.io.index",
                            kValidityDir + "/index.json missing or not " + kValidityIndexSchema);
    std::map<std::string, Json> reg;
    const Json built = resultsBuild(root);  // kept alive for the loop
    for (const auto& r : built["entries"].asArray()) reg[r["id"].asString()] = r;
    std::vector<std::string> order;
    std::map<std::string, Json> files;
    const Json& list = (*index)["files"];
    for (const auto& f : list.isArray() ? list.asArray() : std::vector<Json>{}) {
        const std::string entry = pyStr(f["entry"]), file = f["file"].asString();
        const Json got = optStr(sha256File(root / pathFromUtf8(file)));
        if (!pyEqual(got, f["sha256"]))
            broken.push_back(entry + ": " + file + " sha256 " + pyStr(got) + " differs from the index's " + pyStr(f["sha256"]));
        const Json src = optStr(sha256File(root / pathFromUtf8(f["source_result"].asString())));
        const auto rit = f["entry"].isString() ? reg.find(f["entry"].asString()) : reg.end();
        const Json regSha = rit != reg.end() ? std::as_const(rit->second)["result_sha256"] : Json();
        if (!pyEqual(src, f["source_result_sha256"]))
            broken.push_back(entry + ": " + pyStr(f["source_result"]) + " sha256 " + pyStr(src) + " differs from the folded " +
                             pyStr(f["source_result_sha256"]));
        else if (!pyEqual(regSha, f["source_result_sha256"]))
            broken.push_back(entry + ": the registry's result_sha256 " + pyStr(regSha) + " differs from the folded " +
                             pyStr(f["source_result_sha256"]));
        if (pyTruthy(f["source_side"]) &&
            !pyEqual(optStr(sha256File(root / pathFromUtf8(f["source_side"].asString()))), f["source_side_sha256"]))
            broken.push_back(entry + ": " + pyStr(f["source_side"]) + " changed since the fold");
        if (!files.count(file)) order.push_back(file);
        files[file] = f["sha256"];
    }
    const std::string tmpRel = "out/validity-check-" + std::to_string(MG_GETPID());
    const fs::path tmp = root / pathFromUtf8(tmpRel);
    std::error_code ec;
    fs::create_directories(tmp, ec);
    struct Cleanup {
        fs::path p;
        ~Cleanup() {
            std::error_code e;
            fs::remove_all(p, e);
        }
    };
    {
        const Cleanup guard{tmp};
        const auto cards = cardsOf(cardRender(root, studio, order, tmpRel));
        for (const auto& c : cards) {
            const Json& r = c["results"];
            std::vector<std::pair<std::string, Json>> fields;
            for (const auto& [k, x] : r["relations"].asObject()) fields.emplace_back("relations/" + k, x);
            fields.emplace_back("known_groups", r["known_groups"]);
            fields.emplace_back("monotonicity", r["monotonicity"]);
            fields.emplace_back("redundancy", r["redundancy"]);
            for (const auto& [name, v] : fields) {
                const Json& ci = v["citation"];
                const Json cit = pyTruthy(ci) ? ci : Json::object();
                const auto fit = cit["file"].isString() ? files.find(cit["file"].asString()) : files.end();
                const Json have = fit != files.end() ? fit->second : Json();
                if (verdictOf(v) != "untested" && !pyEqual(have, cit["sha256"]))
                    broken.push_back(pyStr(c["id"]) + "/" + name + ": cites " + pyStr(cit["file"]) + " outside the fold index");
            }
        }
        const auto rendered = mdNames(tmp);
        for (const auto& name : rendered) {
            const fs::path mine = root / kMetricCardsDir / pathFromUtf8(name);
            const bool same = fs::is_regular_file(mine, ec) &&
                              replaceAll(readBytes(mine).value_or(""), "\r\n", "\n") ==
                                  replaceAll(readBytes(tmp / pathFromUtf8(name)).value_or(""), "\r\n", "\n");
            if (!same) stale.push_back(std::string(kMetricCardsDir) + "/" + name + " differs from its regeneration");
        }
        const std::set<std::string> renderedSet(rendered.begin(), rendered.end());
        std::set<std::string> extra;
        for (const auto& n : mdNames(root / kMetricCardsDir))
            if (!renderedSet.count(n)) extra.insert(n);
        for (const auto& n : extra) stale.push_back(std::string(kMetricCardsDir) + "/" + n + " is not a rendered page");
    }
    const Json summ = validitySummaryCheck(root);
    for (const auto& f : summ["findings"].asArray()) stale.push_back(f.asString());
    Json r = Json::object();
    r["schema"] = Json(kValiditySchema);
    r["outcome"] = Json(!broken.empty() ? "broken" : !stale.empty() ? "stale" : "ok");
    r["broken"] = listOf(broken);
    r["stale"] = listOf(stale);
    r["counts"] = summ["counts"];
    return r;
}

}  // namespace mgevidence
