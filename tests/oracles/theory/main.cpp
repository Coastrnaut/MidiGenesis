// mg_oracle_theory (MG-1049): the independent native theory oracle, a port of the research reference
// scripts/experiments/theory_reference/theory_reference.py (version 3). See PROTOCOL.md and the contract
// specs/1049-mg-1049-theory-oracle-key-finder-voice/contracts/oracle-theory-cli.md. Standard C++20 only.
//
//   mg_oracle_theory check NOTES.json [--profile kk|temperley] [--definitions 1|2] [--performed]
//   mg_oracle_theory compare RESULT.json EXPECTED.json
//   mg_oracle_theory check ... --plant interval|rotation|voice-order|cadence-order   (test only)
//
// Exit codes as the reference: 0 ok, 1 internal error (compare: mismatches), 2 usage, 3 io, 5 validation.
#include "rules.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

namespace {

using oracle::JValue;

const char* const kUsage =
    "usage: mg_oracle_theory check NOTES [--profile {kk,temperley}] [--definitions {1,2}] [--performed]\n"
    "       mg_oracle_theory compare RESULT EXPECTED\n"
    "       mg_oracle_theory compare-number A B REL   (test only)\n";
const char* const kAsRetired =
    "profile as is retired from the oracle scope; no primary claim uses it; port with the G21d values if one ever does";

int usage(const std::string& message) {
    std::cerr << kUsage << "usage error: " << message << "\n";
    return 2;
}

bool readFile(const std::string& path, std::string& text, std::string& error) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        error = "cannot open " + path;
        return false;
    }
    std::ostringstream buf;
    buf << in.rdbuf();
    text = buf.str();
    return true;
}

int runCheck(const std::vector<std::string>& args) {
    std::string notes, profile = "kk";
    int definitions = 1;
    bool performed = false;
    th::Plants plants;
    for (std::size_t k = 0; k < args.size(); ++k) {
        const std::string& a = args[k];
        auto value = [&](const std::string& name) -> std::optional<std::string> {
            if (a.rfind(name + "=", 0) == 0) return a.substr(name.size() + 1);
            if (a == name && k + 1 < args.size()) return args[++k];
            return std::nullopt;
        };
        if (a == "--performed") {
            performed = true;
        } else if (a == "--profile" || a.rfind("--profile=", 0) == 0) {
            const auto v = value("--profile");
            if (!v) return usage("argument --profile: expected one argument");
            if (*v == "as") return usage(kAsRetired);
            if (*v != "kk" && *v != "temperley") return usage("argument --profile: invalid choice: '" + *v + "'");
            profile = *v;
        } else if (a == "--definitions" || a.rfind("--definitions=", 0) == 0) {
            const auto v = value("--definitions");
            if (!v) return usage("argument --definitions: expected one argument");
            if (*v != "1" && *v != "2") return usage("argument --definitions: invalid choice: '" + *v + "'");
            definitions = *v == "1" ? 1 : 2;
        } else if (a == "--plant" || a.rfind("--plant=", 0) == 0) {
            const auto v = value("--plant");
            if (!v) return usage("argument --plant: expected one argument");
            if (*v == "interval") plants.interval = true;
            else if (*v == "rotation") plants.rotation = true;
            else if (*v == "voice-order") plants.voiceOrder = true;
            else if (*v == "cadence-order") plants.cadenceOrder = true;
            else return usage("argument --plant: invalid choice: '" + *v + "'");
        } else if (!a.empty() && a[0] == '-' && a != "-") {
            return usage("unrecognized arguments: " + a);
        } else if (notes.empty()) {
            notes = a;
        } else {
            return usage("unrecognized arguments: " + a);
        }
    }
    if (notes.empty()) return usage("the following arguments are required: notes");
    if (performed && definitions == 1) {
        std::cerr << "usage error: --performed needs --definitions 2\n";
        return 2;
    }
    std::string text, error;
    if (!readFile(notes, text, error)) {
        std::cerr << "io error: " << error << "\n";
        return 3;
    }
    JValue data;
    try {
        data = oracle::parseJson(text);
    } catch (const std::exception& e) {
        std::cerr << "validation error: notes: not JSON (" << e.what() << ")\n";
        return 5;
    }
    try {
        const th::PV result = th::checkPassage(data, profile, definitions, performed, plants);
        std::cout << th::dumps(result) << "\n";
    } catch (const th::InputError& e) {
        std::cerr << "validation error: " << e.what() << "\n";
        return 5;
    } catch (const std::exception& e) {
        std::cerr << "internal error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}

// ---- compare: the listed fields of an expected file against a check result (data-model.md, Expected file).

struct Compare {
    std::map<std::string, double> tol;  // path -> absolute tolerance
    int fields = 0;
    int mismatches = 0;

    static std::string show(const JValue& v) {
        switch (v.kind) {
        case JValue::Kind::Null: return "null";
        case JValue::Kind::Bool: return v.b ? "true" : "false";
        case JValue::Kind::Number: return v.isInt ? std::to_string(static_cast<long long>(v.num)) : th::floatRepr(v.num);
        case JValue::Kind::String: return "\"" + v.str + "\"";
        case JValue::Kind::Array: {
            std::string s = "[";
            for (std::size_t k = 0; k < v.arr.size(); ++k) s += (k ? "," : "") + show(v.arr[k]);
            return s + "]";
        }
        case JValue::Kind::Object: {
            std::string s = "{";
            for (std::size_t k = 0; k < v.obj.size(); ++k) s += (k ? "," : "") + v.obj[k].first + ":" + show(v.obj[k].second);
            return s + "}";
        }
        }
        return "?";
    }

    void miss(const std::string& path, const std::string& expected, const std::string& got) {
        ++mismatches;
        std::cout << "MISMATCH " << path << " expected " << expected << " got " << got << "\n";
    }

    std::optional<double> tolFor(const std::string& path, const std::string& local) const {
        for (const std::string& k : {path, local}) {
            auto it = tol.find(k);
            if (it != tol.end()) return it->second;
        }
        return std::nullopt;
    }

    static bool equal(const JValue& a, const JValue& b) {
        if (a.kind != b.kind) return false;
        switch (a.kind) {
        case JValue::Kind::Null: return true;
        case JValue::Kind::Bool: return a.b == b.b;
        case JValue::Kind::Number: return a.num == b.num;
        case JValue::Kind::String: return a.str == b.str;
        case JValue::Kind::Array:
            if (a.arr.size() != b.arr.size()) return false;
            for (std::size_t k = 0; k < a.arr.size(); ++k)
                if (!equal(a.arr[k], b.arr[k])) return false;
            return true;
        case JValue::Kind::Object:
            if (a.obj.size() != b.obj.size()) return false;
            for (const auto& [k, x] : a.obj) {
                if (!b.has(k) || !equal(x, b[k])) return false;
            }
            return true;
        }
        return false;
    }

    // Objects in the expectation are compared field by field (subset); anything else as a whole.
    void value(const std::string& path, const std::string& local, const JValue& exp, const JValue* got) {
        if (exp.kind == JValue::Kind::Object && got && got->kind == JValue::Kind::Object) {
            for (const auto& [k, x] : exp.obj)
                value(path + "." + k, local.empty() ? k : local + "." + k, x, got->has(k) ? &(*got)[k] : nullptr);
            return;
        }
        ++fields;
        if (got == nullptr) return miss(path, show(exp), "absent");
        const auto t = tolFor(path, local);
        if (t && exp.kind == JValue::Kind::Number && got->kind == JValue::Kind::Number) {
            if (!(std::fabs(exp.num - got->num) <= *t)) miss(path, show(exp), show(*got));
            return;
        }
        if (!equal(exp, *got)) miss(path, show(exp), show(*got));
    }
};

const JValue* findingOf(const JValue& result, const std::string& rule, const JValue& exp) {
    const JValue* fallback = nullptr;
    for (const JValue& f : result["findings"].arr) {
        if (f["rule_id"].str != rule) continue;
        bool voices = !exp.has("voices") || Compare::equal(exp["voices"], f["voices"]);
        bool tick = !exp.has("tick") || Compare::equal(exp["tick"], f["tick"]);
        if (voices && tick) return &f;
        if (fallback == nullptr && voices) fallback = &f;
    }
    if (fallback) return fallback;
    for (const JValue& f : result["findings"].arr)
        if (f["rule_id"].str == rule) return &f;
    return nullptr;
}

int runCompare(const std::vector<std::string>& args) {
    if (args.size() != 2) return usage("compare needs RESULT and EXPECTED");
    JValue result, expected;
    for (int k = 0; k < 2; ++k) {
        std::string text, error;
        if (!readFile(args[static_cast<std::size_t>(k)], text, error)) {
            std::cerr << "io error: " << error << "\n";
            return 3;
        }
        try {
            (k == 0 ? result : expected) = oracle::parseJson(text);
        } catch (const std::exception& e) {
            std::cerr << "validation error: " << args[static_cast<std::size_t>(k)] << ": not JSON (" << e.what() << ")\n";
            return 5;
        }
    }
    try {
        Compare c;
        if (expected.has("tol"))
            for (const auto& [k, v] : expected["tol"].obj) {
                if (v.str.rfind("abs:", 0) != 0) {
                    std::cerr << "validation error: tol." << k << ": only abs:<d> is defined\n";
                    return 5;
                }
                c.tol[k] = std::stod(v.str.substr(4));
            }
        if (expected.has("findings"))
            for (std::size_t i = 0; i < expected["findings"].arr.size(); ++i) {
                const JValue& e = expected["findings"].arr[i];
                const std::string path = "findings[" + std::to_string(i) + "]";
                const JValue* f = findingOf(result, e["rule_id"].str, e);
                if (f == nullptr) {
                    ++c.fields;
                    c.miss(path + ".rule_id", "\"" + e["rule_id"].str + "\"", "none");
                    continue;
                }
                for (const auto& [k, x] : e.obj)
                    if (k != "rule_id") c.value(path + "." + k, k, x, f->has(k) ? &(*f)[k] : nullptr);
            }
        if (expected.has("absent"))
            for (const JValue& r : expected["absent"].arr) {
                ++c.fields;
                int n = 0;
                for (const JValue& f : result["findings"].arr)
                    if (f["rule_id"].str == r.str) ++n;
                if (n > 0) c.miss("absent." + r.str, "none", std::to_string(n) + " findings");
            }
        if (expected.has("not_applicable"))
            for (std::size_t i = 0; i < expected["not_applicable"].arr.size(); ++i) {
                const JValue& e = expected["not_applicable"].arr[i];
                ++c.fields;
                bool found = false;
                for (const JValue& n : result["not_applicable"].arr)
                    if (n["rule_id"].str == e["rule_id"].str && n["reason"].str == e["reason"].str) found = true;
                if (!found)
                    c.miss("not_applicable[" + std::to_string(i) + "]", e["rule_id"].str + " " + e["reason"].str, "none");
            }
        if (expected.has("key")) {
            const JValue* key = nullptr;
            for (const JValue& f : result["findings"].arr)
                if (f["rule_id"].str == "key.estimate") key = &f;
            if (key == nullptr) {
                ++c.fields;
                c.miss("key", "a key.estimate finding", "none");
            } else {
                for (const auto& [k, x] : expected["key"].obj)
                    c.value("key." + k, k, x, (*key)["evidence"].has(k) ? &(*key)["evidence"][k] : nullptr);
            }
        }
        if (c.mismatches == 0) std::cout << "ok\n";
        std::cout << "oracle theory compare: " << c.fields << " fields, " << c.mismatches << " mismatches\n";
        return c.mismatches == 0 ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << "validation error: compare: " << e.what() << "\n";
        return 5;
    }
}

// compare-number A B REL (test only, MG-1050 parity fallback): exit 0 when |A - B| <= REL * max(|A|, |B|).
int runCompareNumber(const std::vector<std::string>& args) {
    if (args.size() != 3) return usage("compare-number needs A B REL");
    double v[3];
    for (int k = 0; k < 3; ++k) {
        const std::string& a = args[static_cast<std::size_t>(k)];
        char* end = nullptr;
        v[k] = std::strtod(a.c_str(), &end);
        if (a.empty() || end == nullptr || *end != '\0' || !std::isfinite(v[k]))
            return usage("compare-number: not a finite number: " + a);
    }
    const double scale = std::max(std::fabs(v[0]), std::fabs(v[1]));
    const double diff = std::fabs(v[0] - v[1]);
    const double rel = scale == 0.0 ? 0.0 : diff / scale;
    std::cout << "relative difference " << th::floatRepr(rel) << "\n";
    return diff <= v[2] * scale ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);  // LF line ends on every platform (PROTOCOL.md, Divergence)
    _setmode(_fileno(stderr), _O_BINARY);
#endif
    std::vector<std::string> args(argv + 1, argv + argc);
    if (args.empty()) return usage("the following arguments are required: command");
    if (args[0] == "-h" || args[0] == "--help") {
        std::cout << kUsage;
        return 0;
    }
    const std::string command = args[0];
    args.erase(args.begin());
    try {
        if (command == "check") return runCheck(args);
        if (command == "compare") return runCompare(args);
        if (command == "compare-number") return runCompareNumber(args);
    } catch (const std::exception& e) {
        std::cerr << "internal error: " << e.what() << "\n";
        return 1;
    }
    return usage("argument command: invalid choice: '" + command + "'");
}
