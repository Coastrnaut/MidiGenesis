// task-success (CTest usability.task_success_checker, usability.*_record; the usability.task_success_smoke driver):
// MG-552 task success report checker (contract: specs/552-mg-552-task-success-harness/contracts/task-success-report.md).
// Port of scripts/task_success_check.py (MG-846, R6-270) with the same rules, messages and exit codes.
//   mg_repo_check task-success REPORT [--require id,id] [--record] [--require-acceptance journey:condition=status;...]
//   mg_repo_check task-success --selftest DIR
// The report comes from tests/tools/task_harness (scripted automation of the real studio). The checker recomputes
// every statistic from the runs and rejects reports that claim a human result, hide gaps, carry unstable interaction
// counts, time without host load, or leak personal paths. Output: 'task_success_check: OK journeys=<n> runs=<r>' (exit
// 0) or 'task_success_check: FAIL <reason>' (exit 1); usage errors exit 2. `--self-test` runs the fixture self-test on
// tests/fixtures/usability.
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <stdexcept>

#include "ledger/mgid.h"
#include "pystyle.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

constexpr const char* kSchema = "mg.task.success.v1";
const std::vector<std::string> kCountKeys = {"clicks", "key_chords", "keystrokes", "typed_chars", "dialogs"};
const std::vector<std::string> kOutcomes = {"ok", "refused_expected", "error", "gap"};
const std::vector<std::string> kAccept = {"met", "not_met", "gap"};
const std::vector<std::string> kClaims = {"usability score", "users found", "participants", "sus score", "satisfaction score",
                                          "learnability"};
// [A-Za-z]:[\\/]+Users[\\/] with re.IGNORECASE (assembled so this source holds no profile path).
const std::regex kProfile(std::string("[A-Za-z]:[\\\\/]+") + "Us" + "ers[\\\\/]", std::regex::ECMAScript | std::regex::icase);
const std::regex kEmail(R"([A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,})");

struct Fail : std::runtime_error {
    using std::runtime_error::runtime_error;
};
// A Python KeyError, TypeError or ValueError raised while reading the report.
struct PyError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

void need(bool cond, const std::string& why) {
    if (!cond) throw Fail(why);
}

const char* typeName(const Json& v) {
    switch (v.type()) {
        case Json::Type::Null: return "NoneType";
        case Json::Type::Bool: return "bool";
        case Json::Type::Int: return "int";
        case Json::Type::Double: return "float";
        case Json::Type::String: return "str";
        case Json::Type::Array: return "list";
        default: return "dict";
    }
}

long long pyInt(const Json& v) {
    if (v.isBool()) return v.asBool() ? 1 : 0;
    if (v.isInt()) return v.asInt();
    if (v.type() == Json::Type::Double) {
        const double d = v.asDouble();
        if (!std::isfinite(d)) throw PyError("cannot convert float to integer");
        return static_cast<long long>(std::trunc(d));
    }
    if (v.isString()) {
        const std::string s = pyt::strip(v.asString());
        std::size_t i = (!s.empty() && (s[0] == '+' || s[0] == '-')) ? 1 : 0;
        if (i < s.size() && std::all_of(s.begin() + static_cast<std::ptrdiff_t>(i), s.end(), pyt::isDigit)) return std::stoll(s);
        throw PyError("invalid literal for int() with base 10: " + pyt::repr(v.asString()));
    }
    throw PyError(std::string("int() argument must be a string, a bytes-like object or a real number, not '") + typeName(v) + "'");
}

double pyFloat(const Json& v) {
    if (pyt::isNumber(v)) return pyt::number(v);
    if (v.isString()) {
        const std::string s = asciiLower(pyt::strip(v.asString()));
        try {
            std::size_t used = 0;
            const double d = std::stod(s, &used);
            if (used == s.size()) return d;
        } catch (const std::exception&) {
        }
        throw PyError("could not convert string to float: " + pyt::repr(v.asString()));
    }
    throw PyError(std::string("float() argument must be a string or a real number, not '") + typeName(v) + "'");
}

bool close(const Json& a, double b) { return std::fabs(pyFloat(a) - b) <= 1e-6; }

// OWNER.match(s): ^MG-\d{3}$ ($ also before a final newline).
bool ownerOk(const std::string& s) {
    const std::string t = pyt::endsWith(s, "\n") ? s.substr(0, s.size() - 1) : s;
    // Four-digit chore 2026-12-09: canonical three- or four-digit ids (ledger/mgid.h); every three-digit id as before.
    return mgledger::mgid::isCanonical(t);
}

// A hashable key with Python equality (1 == 1.0 == True); dicts and lists are unhashable.
std::string key(const Json& v) {
    if (pyt::isNumber(v)) return "n:" + pyt::floatRepr(pyt::number(v));
    if (v.isString()) return "s:" + v.asString();
    if (v.isNull()) return "none";
    throw PyError(std::string("unhashable type: '") + typeName(v) + "'");
}

const Json& get(const Json& o, std::string_view k, const Json& def = pyt::nullJson()) { return pyt::get(o, k, def); }

const JsonArray& list(const Json& v) {
    if (!v.isArray()) throw PyError(std::string("object of type '") + typeName(v) + "' is not a list");
    return v.asArray();
}

const Json& item(const Json& o, const char* k) {
    if (!o.isObject() || !o.contains(k)) throw PyError(pyt::repr(k));
    return o[k];
}

void strings(const Json& o, std::vector<std::string>& out) {
    if (o.isString()) {
        out.push_back(o.asString());
    } else if (o.isObject()) {
        for (const auto& [k, v] : o.asObject()) {
            out.push_back(k);
            strings(v, out);
        }
    } else if (o.isArray()) {
        for (const auto& v : o.asArray()) strings(v, out);
    }
}

Json totalsOf(const JsonArray& steps) {
    std::map<std::string, long long> t;
    for (const auto& k : kCountKeys) t[k] = 0;
    t["primary"] = 0;
    t["steps"] = 0;
    for (const auto& s : steps) {
        for (const auto& k : kCountKeys) t[k] += pyInt(item(item(s, "counts"), k.c_str()));
        t["primary"] += pyt::truthy(get(s, "primary")) ? 1 : 0;
        t["steps"] += 1;
    }
    Json out = Json::object();
    for (const auto& [k, v] : t) out[k] = Json(static_cast<std::int64_t>(v));
    return out;
}

double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    const std::size_t n = v.size();
    return n % 2 ? v[n / 2] : (v[n / 2 - 1] + v[n / 2]) / 2.0;
}

struct Acceptance {
    std::string journey, condition, status;
};

std::pair<std::size_t, long long> checkReport(const Json& rep, const std::vector<std::string>& require, bool record,
                                              const std::vector<Acceptance>& requireAcceptance) {
    need(get(rep, "schema").isString() && get(rep, "schema").asString() == kSchema, "schema");
    need(get(rep, "scripted").isBool() && get(rep, "scripted").asBool(), "scripted flag");
    const Json& labelJ = get(rep, "label", pyt::emptyString());
    if (!labelJ.isString()) throw PyError(std::string("argument of type '") + typeName(labelJ) + "' is not iterable");
    const std::string label = labelJ.asString();
    need(label.find("scripted") != std::string::npos && label.find("not a usability result") != std::string::npos, "label");
    need(!pyt::strip(pyt::str(get(rep, "method", pyt::emptyString()))).empty(), "method");
    const std::string labelLower = asciiLower(label);
    std::vector<std::string> all;
    strings(rep, all);
    for (const auto& s : all) {
        if (s == label) continue;
        const std::string low = asciiLower(s);
        for (const auto& c : kClaims)
            need(low.find(c) == std::string::npos || labelLower.find(c) != std::string::npos, "human-result claim '" + c + "'");
        need(!std::regex_search(s, kProfile), "user-profile path");
        need(!std::regex_search(s, kEmail), "e-mail address");
    }
    const Json& countsOnlyJ = get(rep, "counts_only");
    need(countsOnlyJ.isBool(), "counts_only");
    const bool countsOnly = countsOnlyJ.asBool();
    const long long runs = pyInt(get(rep, "runs", Json(0)));
    need(runs >= 1, "runs");
    const Json& host = get(rep, "host", pyt::emptyObject());
    if (!countsOnly) {
        const Json& b = get(host, "busy_fraction_before");
        need(pyt::isNumber(b) && pyt::number(b) >= 0 && pyt::number(b) <= 1, "host load");
    }
    const Json& journeysJ = get(rep, "journeys");
    need(journeysJ.isArray() && journeysJ.size() > 0, "journeys");
    const auto& journeys = journeysJ.asArray();
    std::vector<std::string> idKeys;
    for (const auto& j : journeys) idKeys.push_back(key(get(j, "id")));
    need(std::set<std::string>(idKeys.begin(), idKeys.end()).size() == idKeys.size(), "duplicate journey");
    const auto hasId = [&](const std::string& r) { return std::find(idKeys.begin(), idKeys.end(), "s:" + r) != idKeys.end(); };
    for (const auto& r : require) need(hasId(r), "missing journey " + r);
    for (const auto& a : requireAcceptance) need(hasId(a.journey), "missing journey " + a.journey);
    for (const auto& j : journeys) {
        const Json& jidJ = get(j, "id");
        const std::string jid = pyt::str(jidJ);
        need(ownerOk(pyt::str(get(j, "feature", pyt::emptyString()))), jid + ": feature");
        const auto& jr = list(get(j, "runs", pyt::emptyArray()));
        need(static_cast<long long>(jr.size()) == runs, jid + ": run count");
        long long attempted = 0, errors = 0, refused = 0, gaps = 0, completed = 0;
        std::optional<Json> firstTotals;
        bool stable = true;
        std::vector<double> times;
        std::optional<std::vector<std::string>> accConds;
        std::map<std::string, std::set<std::string>> acceptanceSeen;
        for (const auto& r : jr) {
            const Json& stepsJ = get(r, "steps", pyt::emptyArray());
            need(pyt::truthy(stepsJ), jid + ": run without steps");
            const auto& steps = list(stepsJ);
            bool runErr = false, runGap = false;
            for (const auto& s : steps) {
                const Json& o = get(s, "outcome");
                const std::string os = o.isString() ? o.asString() : std::string();
                need(o.isString() && std::find(kOutcomes.begin(), kOutcomes.end(), os) != kOutcomes.end(),
                     jid + ": step outcome " + pyt::str(o));
                const Json& counts = get(s, "counts", pyt::emptyObject());
                need(std::all_of(kCountKeys.begin(), kCountKeys.end(), [&](const std::string& k) { return pyt::isInt(get(counts, k)); }),
                     jid + ": step counts");
                if (os == "gap") {
                    need(!pyt::strip(pyt::str(get(s, "missing", pyt::emptyString()))).empty(), jid + ": gap without missing");
                    need(ownerOk(pyt::str(get(s, "owner", pyt::emptyString()))), jid + ": gap owner");
                    ++gaps;
                    runGap = true;
                    continue;
                }
                ++attempted;
                if (os == "error") {
                    ++errors;
                    runErr = true;
                }
                if (os == "refused_expected") ++refused;
            }
            const Json& oraclesJ = get(r, "oracles", pyt::emptyArray());
            need(pyt::truthy(oraclesJ), jid + ": run without oracle");
            bool oracleFail = false;
            for (const auto& o : list(oraclesJ)) oracleFail = oracleFail || !pyt::truthy(get(o, "ok"));
            const std::string expect = (runErr || oracleFail) ? "failed" : (runGap ? "completed_with_gaps" : "completed");
            need(get(r, "outcome").isString() && get(r, "outcome").asString() == expect,
                 jid + ": run outcome " + pyt::str(get(r, "outcome")) + " != " + expect);
            std::vector<std::string> conds;
            for (const auto& a : list(get(r, "acceptance", pyt::emptyArray()))) {
                const Json& st = get(a, "status");
                const std::string cond = pyt::strip(pyt::str(get(a, "condition", pyt::emptyString())));
                const bool stOk = st.isString() && std::find(kAccept.begin(), kAccept.end(), st.asString()) != kAccept.end();
                need(stOk && !cond.empty() && !pyt::strip(pyt::str(get(a, "evidence", pyt::emptyString()))).empty(),
                     jid + ": acceptance record");
                need(std::find(conds.begin(), conds.end(), cond) == conds.end(), jid + ": acceptance condition " + cond + " repeated");
                conds.push_back(cond);
                if (st.asString() == "not_met")
                    need(expect == "failed", jid + ": acceptance " + cond + " not met in a run that did not fail");
                if (st.asString() == "gap")
                    need(runGap, jid + ": acceptance " + cond + " is a gap but the run has no gap step");
                acceptanceSeen[cond].insert(st.asString());
            }
            std::sort(conds.begin(), conds.end());
            if (!accConds) accConds = conds;
            else need(conds == *accConds, jid + ": runs list different acceptance conditions");
            if (expect != "failed") ++completed;
            const Json t = totalsOf(steps);
            need(pyt::equal(get(r, "totals"), t), jid + ": run totals");
            if (!firstTotals) firstTotals = t;
            else if (!pyt::equal(t, *firstTotals)) stable = false;
            const Json& e = get(r, "elapsed_ms");
            if (countsOnly) {
                need(e.isNull(), jid + ": timing in counts-only report");
            } else {
                need(pyt::isNumber(e) && pyt::number(e) > 0, jid + ": elapsed");
                times.push_back(pyt::number(e));
            }
        }
        const Json& st = get(j, "stats", pyt::emptyObject());
        need(pyt::equal(get(st, "runs"), Json(static_cast<std::int64_t>(runs))) &&
                 pyt::equal(get(st, "completed"), Json(static_cast<std::int64_t>(completed))),
             jid + ": completed");
        need(close(get(st, "completion_rate", Json(-1)), static_cast<double>(completed) / static_cast<double>(runs)),
             jid + ": completion rate");
        need(pyt::equal(get(st, "attempted_steps"), Json(static_cast<std::int64_t>(attempted))) &&
                 pyt::equal(get(st, "error_steps"), Json(static_cast<std::int64_t>(errors))),
             jid + ": step totals");
        need(close(get(st, "step_error_rate", Json(-1)),
                   attempted ? static_cast<double>(errors) / static_cast<double>(attempted) : 0.0),
             jid + ": step error rate");
        need(pyt::equal(get(st, "refused_expected"), Json(static_cast<std::int64_t>(refused))) &&
                 pyt::equal(get(st, "gap_steps"), Json(static_cast<std::int64_t>(gaps))),
             jid + ": refused/gaps");
        need(stable && get(st, "counts_stable").isBool() && get(st, "counts_stable").asBool(),
             jid + ": interaction counts differ between runs");
        need(pyt::equal(get(st, "interactions"), firstTotals ? *firstTotals : Json()), jid + ": interactions");
        if (countsOnly) {
            need(get(st, "time_ms").isNull(), jid + ": time in counts-only report");
        } else {
            const Json& tmJ = get(st, "time_ms");
            const Json& tm = pyt::truthy(tmJ) ? tmJ : pyt::emptyObject();
            if (times.empty()) throw PyError("no median for empty data");
            need(close(get(tm, "median", Json(-1)), median(times)) &&
                     close(get(tm, "min", Json(-1)), *std::min_element(times.begin(), times.end())) &&
                     close(get(tm, "max", Json(-1)), *std::max_element(times.begin(), times.end())),
                 jid + ": time statistics");
        }
        std::set<std::string> listed, actual;
        for (const auto& g : list(get(j, "gaps", pyt::emptyArray())))
            listed.insert(key(get(g, "step")) + "\x1f" + key(get(g, "owner")));
        for (const auto& r : jr)
            for (const auto& s : list(item(r, "steps")))
                if (pyt::equal(item(s, "outcome"), Json("gap"))) actual.insert(key(item(s, "id")) + "\x1f" + key(get(s, "owner")));
        need(listed.size() == actual.size(), jid + ": gap list");
        if (record) need(completed == runs, jid + ": not completed in every run");
        for (const auto& a : requireAcceptance) {
            if (!(jidJ.isString() && jidJ.asString() == a.journey)) continue;
            const auto it = acceptanceSeen.find(a.condition);
            const std::set<std::string> seen = it == acceptanceSeen.end() ? std::set<std::string>{} : it->second;
            need(seen == std::set<std::string>{a.status}, jid + ": acceptance " + a.condition + " is " +
                                                              pyt::reprList(std::vector<std::string>(seen.begin(), seen.end())) +
                                                              ", required " + a.status);
        }
    }
    if (record)
        need(!countsOnly && get(rep, "build_config").isString() && get(rep, "build_config").asString() == "Release" && runs >= 3,
             "record needs a timed Release report with >= 3 runs");
    return {journeys.size(), runs};
}

std::optional<Json> loadJson(const fs::path& p, std::string* why) {
    const auto text = pyt::readText(p);
    if (!text) {
        *why = "cannot read " + utf8(p.filename());
        return std::nullopt;
    }
    auto parsed = Json::parse(*text);
    if (!parsed) {
        *why = utf8(p.filename()) + " is not valid JSON";
        return std::nullopt;
    }
    return std::move(parsed).value();
}

// Returns {exit code, cases}; prints the Python self-test lines.
int selftest(const fs::path& dir) {
    std::string why;
    const auto valid = loadJson(dir / "task_success_valid.json", &why);
    if (!valid) {
        std::cout << "task_success_check: selftest ERROR " << why << "\n";
        return kExitDefects;
    }
    try {
        checkReport(*valid, {"first_song", "edit"}, false, {});
        checkReport(*valid, {}, true, {});
    } catch (const std::exception& e) {
        std::cout << "task_success_check: selftest ERROR task_success_valid.json rejected: " << e.what() << "\n";
        return kExitDefects;
    }
    int cases = 2;
    std::vector<std::string> names;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string n = utf8(it->path().filename());
        if (pyt::startsWith(n, "task_success_") && pyt::endsWith(n, ".json")) names.push_back(n);
    }
    std::sort(names.begin(), names.end());
    for (const auto& n : names) {
        if (n == "task_success_valid.json") continue;
        const auto rep = loadJson(dir / pathFromUtf8(n), &why);
        if (!rep) {
            std::cout << "task_success_check: selftest ERROR " << why << "\n";
            return kExitDefects;
        }
        std::vector<std::string> require;
        if (n.find("missing") != std::string::npos) require.push_back("no_such_journey");
        const bool record = n.find("record") != std::string::npos;
        try {
            checkReport(*rep, require, record, {});
        } catch (const Fail&) {
            ++cases;
            continue;
        } catch (const PyError& e) {
            std::cout << "task_success_check: selftest ERROR " << n << ": " << e.what() << "\n";
            return kExitDefects;
        }
        std::cout << "task_success_check: selftest FAIL " << n << " accepted\n";
        return kExitDefects;
    }
    std::cout << "task_success_check: selftest OK cases=" << cases << "\n";
    return kExitOk;
}

int run(const Context& ctx) {
    const auto& argv = ctx.args;
    if (argv.size() >= 2 && argv[0] == "--selftest") return selftest(pathFromUtf8(argv[1]));
    if (argv.empty()) {
        std::cout << "usage: mg_repo_check task-success REPORT [--require id,id] [--record] [--require-acceptance "
                     "journey:condition=status;...]\n       mg_repo_check task-success --selftest DIR\n";
        return kExitError;
    }
    std::vector<std::string> require;
    std::vector<Acceptance> requireAcceptance;
    bool record = false;
    for (std::size_t i = 1; i < argv.size();) {
        if (argv[i] == "--require" && i + 1 < argv.size()) {
            require.clear();
            for (const auto& x : pyt::split(argv[i + 1], ','))
                if (!x.empty()) require.push_back(x);
            i += 2;
        } else if (argv[i] == "--require-acceptance" && i + 1 < argv.size()) {
            for (const auto& itemText : pyt::split(argv[i + 1], ';')) {
                const auto colon = itemText.find(':');
                const auto eq = colon == std::string::npos ? std::string::npos : itemText.find('=', colon + 1);
                if (colon == std::string::npos || eq == std::string::npos) {
                    std::cout << "task_success_check: malformed --require-acceptance item " << pyt::repr(itemText) << "\n";
                    return kExitDefects;
                }
                requireAcceptance.push_back(
                    {itemText.substr(0, colon), itemText.substr(colon + 1, eq - colon - 1), itemText.substr(eq + 1)});
            }
            i += 2;
        } else if (argv[i] == "--record") {
            record = true;
            ++i;
        } else {
            std::cout << "task_success_check: FAIL unknown argument " << argv[i] << "\n";
            return kExitError;
        }
    }
    try {
        std::string why;
        const auto rep = loadJson(pathFromUtf8(argv[0]), &why);
        if (!rep) throw PyError(why);
        const auto [n, r] = checkReport(*rep, require, record, requireAcceptance);
        std::cout << "task_success_check: OK journeys=" << n << " runs=" << r << "\n";
        return kExitOk;
    } catch (const std::exception& e) {
        std::cout << "task_success_check: FAIL " << e.what() << "\n";
        return kExitDefects;
    }
}

void selfTest(Cases& c, const Context& ctx) {
    const fs::path dir = ctx.root / "tests" / "fixtures" / "usability";
    const auto o = runCaptured([](const Context& x) { return selftest(x.root / "tests" / "fixtures" / "usability"); }, ctx);
    c.expect("fixture_selftest", o.exit == 0 && o.contains("task_success_check: selftest OK cases=14"),
             "fixture self-test did not report 14 cases on " + utf8(dir.filename()));
    // A unknown argument is a usage error (exit 2) and an unreadable report a FAIL (exit 1), as before.
    Context bad = ctx;
    bad.args = {utf8(dir / "task_success_valid.json"), "--bogus"};
    c.expect("unknown_argument_exits_2", runCaptured(&run, bad).exit == 2, "unknown argument did not exit 2");
    bad.args = {utf8(dir / "no_such_report.json")};
    const auto missing = runCaptured(&run, bad);
    c.expect("unreadable_report_fails", missing.exit == 1 && missing.contains("task_success_check: FAIL"),
             "unreadable report did not FAIL with exit 1");
    bad.args = {utf8(dir / "task_success_valid.json"), "--require", "first_song,edit"};
    c.expect("valid_report_accepted", runCaptured(&run, bad).exit == 0, "valid fixture rejected");
    // Four-digit chore 2026-12-09 (planted feature/gap owner ids, ledger/mgid.h): OWNER accepts three and four digits
    // (a final newline as before) and nothing else.
    const auto shown = [](std::string s) { return pyt::replaceAll(s, "\n", "\\n"); };
    for (const char* ok : {"MG-552", "MG-999", "MG-1000", "MG-1000\n", "MG-9999"})
        c.expect("mgid_owner_accepted " + shown(ok), ownerOk(ok), "a canonical owner id was refused");
    for (const char* wrong : {"MG-01000", "MG-0999", "MG-10000", "MG-55", "MG-1x00", "MG-1000\n\n", ""})
        c.expect("mgid_owner_refused " + shown(wrong), !ownerOk(wrong), "a malformed owner id was accepted");
}

}  // namespace

MG_REPO_CHECK(task_success, "task-success", "MG-552 task success report checker (recomputed statistics, no human claims)",
              run, selfTest);

}  // namespace mg::repo_check
