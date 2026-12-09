// See deviations.h. Function names follow run_experiment.py (deviation_findings, holds, utc, registry_statement,
// run_inputs, render_section, merge_section, render_summary).
#include "deviations.h"

#include "canonjson.h"
#include "cli.h"
#include "experiments.h"
#include "freeze.h"
#include "proc.h"
#include "pyvalue.h"
#include "runner_checks.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <optional>
#include <set>

namespace mgevidence {

namespace {

const char* const kBegin = "<!-- mg-deviation-report:begin -->";
const char* const kEnd = "<!-- mg-deviation-report:end -->";

const std::map<std::string, std::pair<const char*, const char*>>& classes() {
    static const std::map<std::string, std::pair<const char*, const char*>> c = {
        {"D1", {"comparison_not_run", "major"}},   {"D2", {"truncated_diagnostics", "minor"}},
        {"D3", {"promised_interval_missing", "major"}}, {"D4", {"unit_mismatch", "major"}},
        {"D5", {"fault_class_shift", "major"}},    {"D6", {"analysis_committed_after_start", "major"}},
        {"D7", {"unlogged_analysis_run", "major"}}, {"D8", {"impossible_direction", "major"}},
        {"D9", {"set_vs_effective", "minor"}},     {"D10", {"registration_unrecorded", "minor"}},
        {"X1", {"n_short", "minor"}},              {"X2", {"undeclared_exclusion", "major"}},
        {"X3", {"undeclared_method", "major"}},    {"X4", {"metric_not_computed", "major"}},
        {"X5", {"stopping_rule_exceeded", "major"}}, {"X6", {"seeds_differ", "minor"}}};
    return c;
}

const mg::Json& get(const mg::Json& o, std::string_view k) { return o[k]; }
mg::Json objOr(const mg::Json& v) { return v.isObject() ? v : mg::Json::object(); }
mg::Json listOr(const mg::Json& v) { return py::truthy(v) && v.isArray() ? v : mg::Json::array(); }

int classNumber(const std::string& c) { return std::atoi(c.c_str() + 1); }
bool classLess(const std::string& a, const std::string& b) {
    const bool da = a[0] != 'D', db = b[0] != 'D';
    if (da != db) return da < db;
    return classNumber(a) < classNumber(b);
}

std::string strip(const std::string& s) {
    const char* ws = " \t\n\r\f\v";
    const auto b = s.find_first_not_of(ws);
    if (b == std::string::npos) return {};
    return s.substr(b, s.find_last_not_of(ws) - b + 1);
}

// days since 1970-01-01 of a civil date (Howard Hinnant)
long long daysFromCivil(long long y, unsigned m, unsigned d) {
    y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = static_cast<unsigned>(y - era * 400);
    const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + static_cast<long long>(doe) - 719468;
}

bool digits(const std::string& s, std::size_t at, std::size_t n, int& out) {
    if (at + n > s.size()) return false;
    out = 0;
    for (std::size_t i = at; i < at + n; ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
        out = out * 10 + (s[i] - '0');
    }
    return true;
}

// utc(stamp): datetime.fromisoformat (Z as +00:00, naive as UTC) in UTC seconds since the epoch; nullopt if unreadable
std::optional<double> utc(const mg::Json& stamp) {
    const std::string s = strip(py::str(stamp));
    int y, mo, d, h = 0, mi = 0, se = 0;
    if (!digits(s, 0, 4, y) || s.size() < 10 || s[4] != '-' || !digits(s, 5, 2, mo) || s[7] != '-' || !digits(s, 8, 2, d))
        return std::nullopt;
    if (mo < 1 || mo > 12 || d < 1 || d > 31) return std::nullopt;
    std::size_t p = 10;
    double frac = 0;
    long long offset = 0;
    if (p < s.size()) {
        if (!digits(s, p + 1, 2, h)) return std::nullopt;
        p += 3;
        if (p < s.size() && s[p] == ':') {
            if (!digits(s, p + 1, 2, mi)) return std::nullopt;
            p += 3;
            if (p < s.size() && s[p] == ':') {
                if (!digits(s, p + 1, 2, se)) return std::nullopt;
                p += 3;
                if (p < s.size() && (s[p] == '.' || s[p] == ',')) {
                    std::size_t q = p + 1;
                    double scale = 0.1;
                    while (q < s.size() && s[q] >= '0' && s[q] <= '9') {
                        frac += (s[q] - '0') * scale;
                        scale /= 10;
                        ++q;
                    }
                    if (q == p + 1) return std::nullopt;
                    p = q;
                }
            }
        }
        if (p < s.size()) {
            const char sign = s[p];
            std::string off = s.substr(p + 1);
            if (sign == 'Z' && off.empty()) {
            } else if (sign == '+' || sign == '-') {
                int oh, om = 0;
                if (!digits(off, 0, 2, oh)) return std::nullopt;
                if (off.size() == 5 && off[2] == ':' && digits(off, 3, 2, om)) {
                } else if (off.size() == 4 && digits(off, 2, 2, om)) {
                } else if (off.size() != 2 && !(off.size() >= 8 && off[2] == ':' && off[5] == ':' && digits(off, 3, 2, om))) {
                    return std::nullopt;
                }
                offset = (sign == '-' ? -1 : 1) * (oh * 3600LL + om * 60LL);
            } else {
                return std::nullopt;
            }
        }
        if (h > 23 || mi > 59 || se > 59) return std::nullopt;
    }
    return static_cast<double>(daysFromCivil(y, static_cast<unsigned>(mo), static_cast<unsigned>(d)) * 86400LL + h * 3600LL +
                               mi * 60LL + se - offset) + frac;
}

std::string utcText(double t) {
    const long long secs = static_cast<long long>(std::floor(t));
    long long days = secs / 86400, rem = secs % 86400;
    if (rem < 0) {
        rem += 86400;
        --days;
    }
    // civil from days (Howard Hinnant)
    days += 719468;
    const long long era = (days >= 0 ? days : days - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(days - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long long y = static_cast<long long>(yoe) + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    const unsigned d = doy - (153 * mp + 2) / 5 + 1;
    const unsigned m = mp < 10 ? mp + 3 : mp - 9;
    y += m <= 2;
    char buf[48];
    std::snprintf(buf, sizeof buf, "%04lld-%02u-%02uT%02lld:%02lld:%02lldZ", y, m, d, rem / 3600, (rem / 60) % 60, rem % 60);
    return buf;
}

bool holds(const mg::Json& pred, const mg::Json& kase) {
    if (!pred.isObject() || !pred.contains("op") || !pred.contains("field") || !pred.contains("value")) return false;
    const mg::Json& opJ = get(pred, "op");
    const mg::Json& field = get(pred, "field");
    if (!opJ.isString() || !kase.isObject() || !field.isString() || !kase.contains(field.asString())) return false;
    const std::string op = opJ.asString();
    const mg::Json& a = get(kase, field.asString());
    const mg::Json& b = get(pred, "value");
    if (op == "==") return py::eq(a, b);
    if (op == "!=") return !py::eq(a, b);
    if (op == "<") return py::less(a, b).value_or(false);
    if (op == ">") return py::less(b, a).value_or(false);
    if (op == "<=") {
        auto l = py::less(a, b);
        return l && (*l || py::eq(a, b));
    }
    if (op == ">=") {
        auto l = py::less(b, a);
        return l && (*l || py::eq(a, b));
    }
    if (op == "in") return py::contains(b, a).value_or(false);
    return false;
}

std::string joinComma(const std::vector<std::string>& v, const char* sep = ", ") {
    std::string s;
    for (std::size_t i = 0; i < v.size(); ++i) s += (i ? sep : "") + v[i];
    return s;
}

struct Inputs {
    mg::Json entry, declared, manifest, attempts, result, missing, committed;
};

bool inList(const mg::Json& list, const char* name) {
    return list.isArray() && std::any_of(list.asArray().begin(), list.asArray().end(),
                                         [&](const mg::Json& x) { return x == mg::Json(name); });
}

mg::Json report(const Inputs& in) {
    const mg::Json dec = objOr(in.declared);
    const mg::Json man = objOr(in.manifest);
    const mg::Json res = objOr(in.result);
    const mg::Json attempts = listOr(in.attempts);
    const mg::Json entry = objOr(in.entry);
    const mg::Json ach = objOr(get(res, "achieved"));
    const mg::Json primary = objOr(get(res, "primary"));
    const bool refused = get(res, "outcome") == mg::Json("not_run");
    struct Finding {
        std::string cls, detail;
    };
    std::vector<Finding> found;
    std::vector<std::string> notDeclared, notChecked;
    for (const auto& m : listOr(in.missing).asArray()) notChecked.push_back(py::str(m) + " (missing or unreadable)");
    auto add = [&](const std::string& c, const std::string& d) { found.push_back({c, d}); };
    auto declared = [&](const std::string& key, const std::string& cls) {
        if (dec.contains(key)) return true;
        notDeclared.push_back(key + " (" + cls + ")");
        return false;
    };
    const mg::Json got = objOr(get(ach, "arms"));
    if (declared("arms", "D1, X1")) {
        for (const auto& [arm, planned] : objOr(get(dec, "arms")).asObject()) {
            const mg::Json n = refused ? mg::Json() : get(got, arm);
            if (!py::truthy(n)) {
                add("D1", "arm " + arm + " declared n " + py::str(planned) + ", " +
                              (refused ? "run refused (" + py::str(get(res, "reason")) + ")" : std::string("achieved 0")));
            } else if (py::isNumber(planned) && py::less(n, planned).value_or(false)) {
                add("X1", "arm " + arm + " planned n " + py::str(planned) + ", achieved " + py::str(n));
            }
        }
    }
    const mg::Json& diag = get(ach, "diagnostics");
    if (diag.isObject() && py::isNumber(get(diag, "shown")) && py::isNumber(get(diag, "total")) &&
        get(diag, "shown").asDouble() < get(diag, "total").asDouble())
        add("D2", "diagnostics shown " + py::str(get(diag, "shown")) + " of " + py::str(get(diag, "total")));
    if (declared("intervals", "D3")) {
        for (const auto& m : listOr(get(dec, "intervals")).asArray()) {
            const mg::Json block = m == mg::Json("primary") ? primary
                                   : m.isString() ? get(objOr(get(res, "secondary")), m.asString()) : mg::Json();
            const mg::Json iv = block.isObject() ? get(block, "interval") : mg::Json();
            const bool ok = iv.isArray() && iv.size() == 2 && py::isNumber(iv.asArray()[0]) && py::isNumber(iv.asArray()[1]);
            if (!ok) add("D3", "interval promised for " + py::str(m) + ", none reported");
        }
    }
    if (declared("unit", "D4") && py::str(get(dec, "unit")).rfind("cluster:", 0) == 0 && py::truthy(get(primary, "interval"))) {
        const mg::Json unit = py::truthy(get(primary, "interval_unit")) ? get(primary, "interval_unit") : mg::Json("case");
        if (!py::eq(unit, get(dec, "unit")))
            add("D4", "unit of analysis " + py::str(get(dec, "unit")) + ", interval computed at " + py::str(unit));
    }
    if (declared("fault_classes", "D5")) {
        const mg::Json fc = objOr(get(dec, "fault_classes"));
        std::map<std::string, std::pair<int, mg::Json>> bad;  // str(class) -> (count, predicate)
        for (const auto& kase : listOr(get(ach, "fault_cases")).asArray()) {
            const mg::Json cls = kase.isObject() ? get(kase, "class") : mg::Json();
            const mg::Json pred = cls.isString() ? get(fc, cls.asString()) : mg::Json();
            if (pred.isNull() || !holds(pred, kase)) {
                auto it = bad.find(py::str(cls));
                if (it == bad.end()) bad[py::str(cls)] = {1, pred};
                else ++it->second.first;
            }
        }
        for (const auto& [cls, kp] : bad) {
            const mg::Json& pred = kp.second;
            add("D5", "class " + cls + ": " + std::to_string(kp.first) + " generated case(s) " +
                          (pred.isObject() ? "fail " + py::str(get(pred, "field")) + " " + py::str(get(pred, "op")) + " " +
                                                 py::repr(get(pred, "value"))
                                           : std::string("of an undeclared class")));
        }
    }
    const auto committed = in.committed.isNull() ? std::nullopt : utc(in.committed);
    const auto started = utc(get(man, "started_utc"));
    if (!committed) notChecked.push_back("D6 (no git history for the analysis folder)");
    else if (!started) notChecked.push_back("D6 (no run start time)");
    else if (*committed > *started)
        add("D6", "analysis folder last committed " + utcText(*committed) + ", run started " + utcText(*started));
    std::int64_t calls = 0;
    for (const auto& a : attempts.asArray())
        if (get(a, "kind") == mg::Json("call")) ++calls;
    if (!inList(in.missing, "attempts.jsonl") && !py::eq(get(man, "studio_calls"), mg::Json(calls)))
        add("D7", "manifest counts " + py::str(get(man, "studio_calls")) + " studio calls, attempts.jsonl logs " +
                      std::to_string(calls));
    bool seqOk = true;
    for (std::size_t i = 0; i < attempts.asArray().size(); ++i)
        seqOk = seqOk && py::eq(get(attempts.asArray()[i], "seq"), mg::Json(static_cast<std::int64_t>(i + 1)));
    if (!seqOk) add("D7", "attempts.jsonl sequence is not 1..n (a logged line is missing or out of order)");
    if (declared("predictions", "D8") && declared("invariances", "D8")) {
        const mg::Json inv = objOr(get(dec, "invariances"));
        for (const auto& p : listOr(get(dec, "predictions")).asArray()) {
            const mg::Json dir = get(p, "direction");
            if (!(dir == mg::Json("increase") || dir == mg::Json("decrease"))) continue;
            const mg::Json metric = get(p, "metric");
            const mg::Json list = metric.isString() ? get(inv, metric.asString()) : mg::Json();
            if (py::contains(py::truthy(list) ? list : mg::Json::array(), get(p, "manipulation")).value_or(false))
                add("D8", py::str(metric) + " predicted to " + py::str(dir) + " under " + py::str(get(p, "manipulation")) +
                              ", declared invariant under it");
        }
    }
    if (declared("parameters", "D9")) {
        const mg::Json eff = objOr(get(ach, "effective_parameters"));
        for (const auto& [k, v] : objOr(get(dec, "parameters")).asObject()) {
            if (!eff.contains(k)) add("D9", "parameter " + k + " set " + py::repr(v) + ", effective value not reported");
            else if (!py::eq(get(eff, k), v))
                add("D9", "parameter " + k + " set " + py::repr(v) + ", effective " + py::repr(get(eff, k)));
        }
    }
    if (declared("registration", "D10")) {
        const mg::Json reg = objOr(get(dec, "registration"));
        if (!(get(reg, "kind") == mg::Json("internal")) && !py::truthy(get(reg, "record")))
            add("D10", "registration kind " + py::repr(get(reg, "kind")) + " without a record");
    }
    if (declared("exclusion_rules", "X2")) {
        std::map<std::string, int> reasons;
        for (const auto& a : attempts.asArray())
            if (get(a, "kind") == mg::Json("exclusion") &&
                !py::contains(get(dec, "exclusion_rules"), get(a, "reason")).value_or(false))
                ++reasons[py::str(get(a, "reason"))];
        for (const auto& [r, k] : reasons)
            add("X2", std::to_string(k) + " exclusion(s) with reason " + py::repr(mg::Json(r)) + " not among the declared rules");
    }
    {
        const mg::Json methods = listOr(get(entry, "methods"));
        mg::Json allowed = methods;
        allowed.push(get(entry, "fallback"));
        std::vector<mg::Json> called;
        for (const auto& a : attempts.asArray()) {
            if (!(get(a, "kind") == mg::Json("stats"))) continue;
            const mg::Json m = get(a, "method");
            if (py::contains(allowed, m).value_or(false)) continue;
            if (std::none_of(called.begin(), called.end(), [&](const mg::Json& x) { return py::eq(x, m); })) called.push_back(m);
        }
        std::stable_sort(called.begin(), called.end(), [](const mg::Json& a, const mg::Json& b) { return py::str(a) < py::str(b); });
        std::vector<std::string> names;
        for (const auto& m : methods.asArray()) names.push_back(py::str(m));
        const mg::Json fb = get(entry, "fallback");
        for (const auto& m : called)
            add("X3", "statistics method " + py::str(m) + " called, entry declares " +
                          (names.empty() ? std::string("none") : joinComma(names)) + " (fallback " +
                          (py::truthy(fb) ? py::str(fb) : std::string("none")) + ")");
    }
    const mg::Json computed = listOr(get(ach, "metrics"));
    if (declared("primary_metric", "X4") && !py::eq(get(primary, "metric"), get(dec, "primary_metric")))
        add("X4", "primary metric " + py::repr(get(dec, "primary_metric")) + " declared, result reports " +
                      py::repr(get(primary, "metric")));
    for (const auto& m : listOr(get(dec, "secondary_metrics")).asArray())
        if (!py::contains(computed, m).value_or(false)) add("X4", "secondary metric " + py::repr(m) + " declared, not computed");
    if (declared("max_units", "X5")) {
        bool anyFloat = false;
        double sum = 0;
        long long isum = 0;
        for (const auto& [arm, v] : got.asObject()) {
            if (!py::isNumber(v)) continue;
            if (v.isInt()) isum += v.asInt();
            else anyFloat = true;
            sum += v.asDouble();
        }
        const mg::Json total = anyFloat ? mg::Json(sum) : mg::Json(static_cast<std::int64_t>(isum));
        const mg::Json& mx = get(dec, "max_units");
        if (py::isNumber(mx) && total.asDouble() > mx.asDouble())
            add("X5", py::str(total) + " units run, stopping rule allows " + py::str(mx));
    }
    if (declared("seeds", "X6") && !py::eq(listOr(get(dec, "seeds")), listOr(get(man, "seeds"))))
        add("X6", "declared seeds " + py::str(get(dec, "seeds")) + ", run used " + py::str(get(man, "seeds")));
    std::stable_sort(found.begin(), found.end(), [](const Finding& a, const Finding& b) {
        if (a.cls != b.cls) return classLess(a.cls, b.cls);
        return a.detail < b.detail;
    });
    mg::Json findings = mg::Json::array();
    long long major = 0, minor = 0;
    for (const auto& f : found) {
        const auto& c = classes().at(f.cls);
        mg::Json x = mg::Json::object();
        x["class"] = mg::Json(f.cls);
        x["name"] = mg::Json(c.first);
        x["severity"] = mg::Json(c.second);
        x["detail"] = mg::Json(f.detail);
        findings.push(x);
        (std::string(c.second) == "major" ? major : minor) += 1;
    }
    auto strs = [](const std::vector<std::string>& v) {
        mg::Json a = mg::Json::array();
        for (const auto& s : v) a.push(mg::Json(s));
        return a;
    };
    mg::Json r = mg::Json::object();
    r["schema"] = mg::Json("midigenesis.r6.deviations.v1");
    r["entry"] = get(man, "entry");
    r["entry_sha256"] = get(man, "entry_sha256");
    r["outcome"] = get(res, "outcome");
    r["findings"] = findings;
    r["counts"]["major"] = mg::Json(static_cast<std::int64_t>(major));
    r["counts"]["minor"] = mg::Json(static_cast<std::int64_t>(minor));
    r["not_declared"] = strs(notDeclared);
    r["not_checked"] = strs(notChecked);
    r["registry"] = mg::Json("Registry: internal. Entry " + py::str(get(man, "entry")) + " sha256 " +
                             py::str(get(man, "entry_sha256")) + " is frozen in " + kFrozenFile +
                             " of this repository (driving commit " +
                             (py::truthy(get(man, "driving_commit")) ? py::str(get(man, "driving_commit")) : std::string("none")) +
                             ", run started " + py::str(get(man, "started_utc")) + "); no third-party registry was used.");
    return r;
}

// git log -1 --format=%cI -- <folder>, without '%' (the process helper refuses it): the CommitDate line of
// --pretty=fuller --date=iso-strict
// MG-769 amendment 001: read only from the root's own repository (null otherwise), never an enclosing checkout's log
mg::Json committedAt(const fs::path& root, const std::string& folder) {
    if (notOwnGitTree(root)) return mg::Json();
    const ProcResult r = runGit(root, {"log", "-1", "--date=iso-strict", "--pretty=fuller", "--", folder});
    if (r.rc != 0) return mg::Json();
    for (const auto& line : splitLf(crlfToLf(r.out))) {
        const std::string t = strip(line);
        if (t.rfind("CommitDate:", 0) == 0) {
            const std::string v = strip(t.substr(11));
            return v.empty() ? mg::Json() : mg::Json(v);
        }
    }
    return mg::Json();
}

}  // namespace

mg::Json deviationReportOf(const fs::path& runDir, const fs::path& root, const mg::Json* manifest) {
    const auto man = manifest ? std::optional<mg::Json>(*manifest) : readJson(runDir / "manifest.json");
    if (!man || !man->isObject())
        throw EvidenceError(kExitIo, "evidence.io.manifest", pathToUtf8(runDir.filename()) + ": manifest.json missing or not JSON");
    Inputs in;
    in.manifest = *man;
    in.attempts = mg::Json::array();
    in.missing = mg::Json::array();
    const auto result = readJson(runDir / "result.json");
    if (!result || !result->isObject()) in.missing.push(mg::Json("result.json"));
    std::error_code ec;
    if (!fs::is_regular_file(runDir / "attempts.jsonl", ec)) {
        in.missing.push(mg::Json("attempts.jsonl"));
    } else {
        const std::string text = readBytes(runDir / "attempts.jsonl").value_or("");
        std::string cur;
        auto flush = [&]() {
            if (!strip(cur).empty()) {
                auto j = parseJson(cur);
                if (j && j->isObject()) in.attempts.push(*j);
            }
            cur.clear();
        };
        for (std::size_t i = 0; i < text.size(); ++i) {
            const char c = text[i];
            if (c == '\n' || c == '\r') {
                flush();
                if (c == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;
            } else cur.push_back(c);
        }
        if (!cur.empty()) flush();
    }
    const std::string eid = py::truthy(get(*man, "entry")) ? py::str(get(*man, "entry")) : "";
    std::string nn = eid.size() > 1 ? eid.substr(1) : "";
    while (nn.size() < 2) nn = "0" + nn;
    const std::string folder = "scripts/experiments/e" + nn;
    mg::Json declared;
    if (!eid.empty()) {
        const auto d = readJson(root / pathFromUtf8(folder) / "declared.json");
        if (d && d->isObject()) declared = *d;
        in.committed = committedAt(root, folder);
    }
    in.declared = declared;
    in.entry = mg::Json::object();
    in.entry["methods"] = py::truthy(get(*man, "methods")) ? get(*man, "methods") : mg::Json::array();
    in.entry["fallback"] = get(*man, "fallback");
    in.result = result && result->isObject() ? *result : mg::Json::object();
    return report(in);
}

std::string renderDeviationSection(const mg::Json& rep) {
    std::vector<std::string> lines = {kBegin, "## Generated deviation report", "", py::str(get(rep, "registry")), ""};
    const mg::Json& f = get(rep, "findings");
    if (f.size() == 0) lines.push_back("none");
    for (const auto& x : f.asArray())
        lines.push_back("- " + py::str(get(x, "class")) + " (" + py::str(get(x, "severity")) + ") " + py::str(get(x, "name")) +
                        ": " + py::str(get(x, "detail")));
    auto joined = [&](const char* key) {
        std::vector<std::string> v;
        for (const auto& s : get(rep, key).asArray()) v.push_back(py::str(s));
        return joinComma(v, "; ");
    };
    if (get(rep, "not_declared").size() > 0) {
        lines.push_back("");
        lines.push_back("Not declared (not checked): " + joined("not_declared"));
    }
    if (get(rep, "not_checked").size() > 0) {
        lines.push_back("");
        lines.push_back("Not checked: " + joined("not_checked"));
    }
    lines.push_back(kEnd);
    return joinComma(lines, "\n");
}

std::string mergeDeviationSection(const std::string& text, const std::string& section) {
    const auto b = text.find(kBegin);
    const auto e = text.find(kEnd);
    if (b != std::string::npos && e != std::string::npos && e > b)
        return text.substr(0, b) + section + text.substr(e + std::string(kEnd).size());
    auto ends = [&](const char* s) {
        const std::string x = s;
        return text.size() >= x.size() && text.compare(text.size() - x.size(), x.size(), x) == 0;
    };
    const std::string sep = text.empty() || ends("\n\n") ? "" : (ends("\n") ? "\n" : "\n\n");
    return text + sep + section + "\n";
}

std::string renderDeviationSummary(const std::vector<mg::Json>& reportsIn) {
    std::vector<std::string> lines = {
        "# Round 6 deviation summary", "",
        std::string("Registry: internal. Every entry is frozen by sha256 in ") + kFrozenFile +
            " of this repository and run from a recorded commit and start time (the statement per entry is in its "
            "deviations.md); no third-party registry was used.",
        "", "| Entry | Outcome | Major | Minor | Classes |", "|---|---|---|---|---|"};
    std::vector<mg::Json> reports = reportsIn;
    std::stable_sort(reports.begin(), reports.end(), [](const mg::Json& a, const mg::Json& b) {
        const std::string x = py::str(get(a, "entry")), y = py::str(get(b, "entry"));
        if (x.size() != y.size()) return x.size() < y.size();
        return x < y;
    });
    for (const auto& r : reports) {
        std::set<std::string> cs;
        for (const auto& f : get(r, "findings").asArray()) cs.insert(py::str(get(f, "class")));
        std::vector<std::string> sorted(cs.begin(), cs.end());
        std::sort(sorted.begin(), sorted.end(), classLess);
        lines.push_back("| " + py::str(get(r, "entry")) + " | " + py::str(get(r, "outcome")) + " | " +
                        py::str(get(get(r, "counts"), "major")) + " | " + py::str(get(get(r, "counts"), "minor")) + " | " +
                        (sorted.empty() ? std::string("none") : joinComma(sorted)) + " |");
    }
    return joinComma(lines, "\n") + "\n";
}

}  // namespace mgevidence
