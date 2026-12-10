// mg_oracle_stats_methods (MG-1047, R8F33): independent statistics oracle. Standard C++20 only; it links no product
// library, includes no product header and reads only the files named on its command line (PROTOCOL.md).
//
//   mg_oracle_stats_methods <method> --in CASES.json [--plant ties-ordinal]
//   mg_oracle_stats_methods <method> --check GOLDENS.json [--plant ties-ordinal]
//   mg_oracle_stats_methods --list
//
// Exit codes: 0 ok, 1 check mismatch or internal error, 2 usage, 3 input/output, 5 validation (refused input).
#include "../metric_family/json.h"
#include "out.h"
#include "paired.h"
#include "proportion.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <functional>
#include <iostream>
#include <map>
#include <string>
#include <vector>

namespace {

using oracle::JValue;
using sm::Refusal;
using sm::Result;

struct Options {
    bool tiesOrdinal = false;
};

// ---- argument readers (refusals name the field)

const JValue* member(const JValue& args, const std::string& key) {
    if (args.kind != JValue::Kind::Object) return nullptr;
    for (const auto& [k, v] : args.obj)
        if (k == key) return &v;
    return nullptr;
}

double number(const JValue& v, const std::string& field) {
    if (v.kind != JValue::Kind::Number) throw Refusal(field, "not a number");
    if (!std::isfinite(v.num)) throw Refusal(field, "not finite");
    return v.num;
}

double numberArg(const JValue& args, const std::string& key, double fallback, bool required) {
    const JValue* v = member(args, key);
    if (v == nullptr || v->isNull()) {
        if (required) throw Refusal(key, "missing");
        return fallback;
    }
    return number(*v, key);
}

std::int64_t countArg(const JValue& args, const std::string& key) {
    const double x = numberArg(args, key, 0.0, true);
    if (x != std::floor(x)) throw Refusal(key, "not an integer");
    if (x < 0.0) throw Refusal(key, "negative");
    if (x > 1e9) throw Refusal(key, "too large");
    return static_cast<std::int64_t>(x);
}

std::vector<double> diffsArg(const JValue& args) {
    const JValue* v = member(args, "diffs");
    if (v == nullptr) throw Refusal("diffs", "missing");
    if (v->kind != JValue::Kind::Array) throw Refusal("diffs", "not an array");
    std::vector<double> out;
    for (std::size_t i = 0; i < v->arr.size(); ++i) out.push_back(number(v->arr[i], "diffs[" + std::to_string(i) + "]"));
    return out;
}

std::string textArg(const JValue& args, const std::string& key, const std::string& fallback) {
    const JValue* v = member(args, key);
    if (v == nullptr || v->isNull()) return fallback;
    if (v->kind != JValue::Kind::String) throw Refusal(key, "not a string");
    return v->str;
}

double levelArg(const JValue& args) {
    const double level = numberArg(args, "level", 0.95, false);
    if (!(level > 0.0 && level < 1.0)) throw Refusal("level", "outside (0, 1)");
    return level;
}

void kWithinN(std::int64_t k, std::int64_t n, const std::string& kName) {
    if (k > n) throw Refusal(kName, "greater than n");
}

// ---- methods

using Method = std::function<Result(const JValue& args, const Options& opt)>;

const std::vector<std::pair<std::string, Method>>& methods() {
    static const std::vector<std::pair<std::string, Method>> table = {
        {"wilcoxon_signed_rank_exact",
         [](const JValue& a, const Options& o) {
             const std::vector<double> d = diffsArg(a);
             const std::string zm = textArg(a, "zero_method", "wilcox");
             if (zm != "wilcox" && zm != "pratt") throw Refusal("zero_method", "not wilcox or pratt");
             const std::string alg = textArg(a, "algorithm", "auto");
             if (alg != "auto" && alg != "polynomial") throw Refusal("algorithm", "not auto or polynomial");
             return sm::wilcoxonSignedRankExact(d, zm == "pratt" ? sm::ZeroRule::Pratt : sm::ZeroRule::Wilcox,
                                                alg == "polynomial" ? sm::WilcoxonAlgorithm::Polynomial
                                                                    : sm::WilcoxonAlgorithm::Auto,
                                                o.tiesOrdinal);
         }},
        {"sign_test", [](const JValue& a, const Options&) { return sm::signTest(diffsArg(a)); }},
        {"hodges_lehmann", [](const JValue& a, const Options&) { return sm::hodgesLehmann(diffsArg(a)); }},
        {"hodges_lehmann_ci",
         [](const JValue& a, const Options&) {
             const std::vector<double> d = diffsArg(a);
             if (numberArg(a, "level", 0.95, false) != 0.95) throw Refusal("level", "only 0.95 is supported");
             return sm::hodgesLehmannCi(d);
         }},
        {"wilson_ci",
         [](const JValue& a, const Options&) {
             const std::int64_t k = countArg(a, "k"), n = countArg(a, "n");
             kWithinN(k, n, "k");
             const double z = numberArg(a, "z", sm::kZ975, false);
             if (!(z > 0.0)) throw Refusal("z", "not positive");
             return sm::wilsonCi(k, n, z);
         }},
        {"clopper_pearson_ci",
         [](const JValue& a, const Options&) {
             const std::int64_t k = countArg(a, "k"), n = countArg(a, "n");
             kWithinN(k, n, "k");
             return sm::clopperPearsonCi(k, n, levelArg(a));
         }},
        {"rule_of_three",
         [](const JValue& a, const Options&) {
             const std::int64_t events = countArg(a, "events"), n = countArg(a, "n");
             if (events != 0) throw Refusal("events", "the rule of three applies to zero events");
             return sm::ruleOfThree(n);
         }},
        {"exact_binomial",
         [](const JValue& a, const Options&) {
             const std::int64_t k = countArg(a, "k"), n = countArg(a, "n");
             kWithinN(k, n, "k");
             const double p0 = numberArg(a, "p0", 0.5, false);
             if (!(p0 >= 0.0 && p0 <= 1.0)) throw Refusal("p0", "outside [0, 1]");
             return sm::exactBinomial(k, n, p0);
         }},
        {"exact_mcnemar",
         [](const JValue& a, const Options&) {
             const std::int64_t b = countArg(a, "b"), c = countArg(a, "c");
             const std::string alt = textArg(a, "alternative", "two-sided");
             if (alt != "two-sided" && alt != "greater" && alt != "less")
                 throw Refusal("alternative", "not two-sided, greater or less");
             return sm::exactMcnemar(b, c, alt);
         }},
        {"fisher_exact",
         [](const JValue& a, const Options&) {
             const std::int64_t x = countArg(a, "a"), b = countArg(a, "b"), c = countArg(a, "c"), d = countArg(a, "d");
             return sm::fisherExact(x, b, c, d);
         }},
        {"newcombe_paired_score",
         [](const JValue& a, const Options&) {
             const std::int64_t x = countArg(a, "a"), b = countArg(a, "b"), c = countArg(a, "c"), d = countArg(a, "d");
             return sm::newcombePairedScore(x, b, c, d);
         }},
    };
    return table;
}

const Method* findMethod(const std::string& id) {
    for (const auto& [name, m] : methods())
        if (name == id) return &m;
    return nullptr;
}

// ---- comparison under the declared tolerance classes (exact, rel:<x>, published:<d>)

bool withinTolerance(double expected, double got, const std::string& tol, bool& known) {
    known = true;
    if (tol == "exact") return expected == got;
    if (tol.rfind("rel:", 0) == 0) {
        const double rel = std::stod(tol.substr(4));
        return std::fabs(expected - got) <= rel * std::max(std::fabs(expected), std::fabs(got));
    }
    if (tol.rfind("published:", 0) == 0) {
        const int digits = std::stoi(tol.substr(10));
        return std::fabs(expected - got) <= 0.5 * std::pow(10.0, -digits);
    }
    known = false;
    return false;
}

std::string shown(const JValue& v) {
    if (v.isNull()) return "null";
    if (v.kind == JValue::Kind::String) return sm::quote(v.str);
    if (v.kind == JValue::Kind::Number) return sm::formatNumber(v.num);
    return "?";
}

// Returns an empty string when the field agrees, else the mismatch text.
std::string compareField(const std::string& field, const JValue& expected, const Result& got, const JValue* tolObj) {
    const JValue* tolV = tolObj ? member(*tolObj, field) : nullptr;
    if (tolV == nullptr || tolV->kind != JValue::Kind::String) return "MISMATCH " + field + " has no declared tolerance";
    const std::string tol = tolV->str;
    const auto it = got.find(field);
    const sm::Field g = it == got.end() ? sm::null() : it->second;
    const std::string gotText = it == got.end() ? "missing" : sm::fieldJson(g);
    const std::string head = "MISMATCH " + field + " expected " + shown(expected) + " got " + gotText + " (" + tol + ")";
    if (expected.isNull()) return g.kind == sm::Field::Kind::Null ? "" : head;
    if (expected.kind == JValue::Kind::String)
        return (g.kind == sm::Field::Kind::Text && g.text == expected.str) ? "" : head;
    if (expected.kind != JValue::Kind::Number) return head;
    double value = 0.0;
    if (g.kind == sm::Field::Kind::Number) value = g.num;
    else if (g.kind == sm::Field::Kind::Integer) value = static_cast<double>(g.integer);
    else return head;
    bool known = true;
    const bool ok = withinTolerance(expected.num, value, tol, known);
    if (!known) return "MISMATCH " + field + " unknown tolerance class " + tol;
    return ok ? "" : head;
}

const std::vector<std::string> kPValueFields = {"p_greater", "p_less", "p_two_sided"};

// ---- runs

int runCases(const std::string& methodId, const Method& method, const JValue& doc, const Options& opt, bool check) {
    const JValue* cases = member(doc, "cases");
    if (cases == nullptr || cases->kind != JValue::Kind::Array) {
        std::cerr << "oracle stats methods: io: no \"cases\" array\n";
        return 3;
    }
    std::vector<std::pair<std::string, Result>> results;
    for (const JValue& c : cases->arr) {
        const JValue* nameV = member(c, "name");
        const std::string name = (nameV && nameV->kind == JValue::Kind::String) ? nameV->str : "?";
        const JValue* args = member(c, "args");
        try {
            if (args == nullptr || args->kind != JValue::Kind::Object) throw Refusal("args", "missing");
            results.emplace_back(name, method(*args, opt));
        } catch (const Refusal& r) {
            std::cerr << "oracle stats methods: " << name << ": " << r.field << ": " << r.reason << "\n";
            return 5;
        }
    }
    if (!check) {
        std::cout << "{\"method\": " << sm::quote(methodId) << ", \"results\": [";
        for (std::size_t i = 0; i < results.size(); ++i)
            std::cout << (i ? ", " : "") << sm::resultJson(results[i].first, results[i].second);
        std::cout << "]}\n";
        return 0;
    }
    int passed = 0, total = 0, crossChecks = 0;
    bool allOk = true;
    for (std::size_t i = 0; i < cases->arr.size(); ++i) {
        const JValue& c = cases->arr[i];
        const std::string& name = results[i].first;
        const Result& got = results[i].second;
        ++total;
        const JValue* expect = member(c, "expect");
        if (expect == nullptr || expect->kind != JValue::Kind::Object || expect->obj.empty()) {
            std::cout << "case " << name << ": MISMATCH no expectations\n";
            allOk = false;
            continue;
        }
        const JValue* tol = member(c, "tol");
        std::vector<std::string> problems;
        for (const auto& [field, ev] : expect->obj) {
            const std::string p = compareField(field, ev, got, tol);
            if (!p.empty()) problems.push_back(p);
        }
        // Cross-check (research protocol review S2): every case with m <= 25 is recomputed by the polynomial method
        // and its p values must agree with enumeration within relative 1e-12.
        const JValue* cross = member(c, "cross_check");
        if (cross && cross->kind == JValue::Kind::String && cross->str == "polynomial") {
            JValue forced = *member(c, "args");
            bool replaced = false;
            for (auto& [k, v] : forced.obj)
                if (k == "algorithm") { v.kind = JValue::Kind::String; v.str = "polynomial"; replaced = true; }
            if (!replaced) {
                JValue s;
                s.kind = JValue::Kind::String;
                s.str = "polynomial";
                forced.obj.emplace_back("algorithm", s);
            }
            const Result poly = method(forced, opt);
            ++crossChecks;
            for (const std::string& f : kPValueFields) {
                bool known = true;
                const double a = got.at(f).num, b = poly.at(f).num;
                if (!withinTolerance(a, b, "rel:1e-12", known))
                    problems.push_back("CROSS-CHECK " + f + " enumeration " + sm::formatNumber(a) + " polynomial " +
                                       sm::formatNumber(b));
            }
        }
        if (problems.empty()) {
            std::cout << "case " << name << ": ok\n";
            ++passed;
        } else {
            for (const std::string& p : problems) std::cout << "case " << name << ": " << p << "\n";
            allOk = false;
        }
    }
    std::cout << "oracle stats methods check: " << passed << "/" << total << " cases, " << crossChecks
              << " polynomial cross-checks\n";
    return allOk ? 0 : 1;
}

int usage(const std::string& why) {
    std::cerr << "oracle stats methods: usage: " << why
              << "\n  mg_oracle_stats_methods <method> (--in|--check) FILE [--plant ties-ordinal] | --list\n";
    return 2;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        std::vector<std::string> args(argv + 1, argv + argc);
        if (args.size() == 1 && args[0] == "--list") {
            for (const auto& [name, m] : methods()) std::cout << name << "\n";
            return 0;
        }
        if (args.empty()) return usage("no method");
        const std::string methodId = args[0];
        const Method* method = findMethod(methodId);
        if (method == nullptr) return usage("unknown method " + methodId);
        std::string file;
        bool check = false, haveMode = false;
        Options opt;
        for (std::size_t i = 1; i < args.size(); ++i) {
            if ((args[i] == "--in" || args[i] == "--check") && i + 1 < args.size() && !haveMode) {
                check = args[i] == "--check";
                haveMode = true;
                file = args[++i];
            } else if (args[i] == "--plant" && i + 1 < args.size() && args[i + 1] == "ties-ordinal") {
                if (methodId != "wilcoxon_signed_rank_exact" && methodId != "sign_test" && methodId != "hodges_lehmann")
                    return usage("--plant ties-ordinal applies to Wilcoxon, sign test and Hodges-Lehmann only");
                opt.tiesOrdinal = true;
                ++i;
            } else {
                return usage("unknown option " + args[i]);
            }
        }
        if (!haveMode) return usage("--in or --check is required");
        JValue doc;
        try {
            doc = oracle::readJsonFile(file);
        } catch (const std::exception& e) {
            std::cerr << "oracle stats methods: io: " << e.what() << "\n";
            return 3;
        }
        return runCases(methodId, *method, doc, opt, check);
    } catch (const std::exception& e) {
        std::cerr << "oracle stats methods: internal error: " << e.what() << "\n";
        return 1;
    }
}
