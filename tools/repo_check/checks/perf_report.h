#pragma once
// Shared helpers of the performance report checks (batch R6-276, MG-852): the Round 3 report checkers (MG-542..550)
// and the MG-551 performance gate, ported from scripts/*_check.py and scripts/performance_gate.py with the same rules,
// order and messages. Header-only so the batch adds no entry to the shared helper list; builds on helpers/py_json.h
// (MG-845) for Python-faithful JSON values. Portable standard C++20; no process start, no network.
//
//   Python type tests     isNum (_num: int or float, not bool), isPyInt (isinstance(v, int): bool included)
//   personal()            the scripts' PERSONAL pattern as a scanner
//   anyPersonal()         PERSONAL over _strings(data) (every string value and every dict key)
//   loadReport()          json.loads(Path.read_text(encoding="utf-8")) with Python exception names
//   ReportSpec / runReport / reportSelfTest   the common REPORT [--record | --smoke] / --selftest DIR command line
#include <algorithm>
#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "helpers/py_json.h"
#include "repo_check.h"
#include "midigenesis/core/platform.h"

namespace mg::repo_check::perf {

using py::Value;

// ---------------------------------------------------------------------------------------------- Python type tests
inline bool isNum(const Value& v) { return v.isInt() || v.isFloat(); }          // _num(v)
inline bool isPyInt(const Value& v) { return v.isInt() || v.isBool(); }         // isinstance(v, int)
inline bool isStrictInt(const Value& v) { return v.isInt(); }                   // _int(v)
inline bool isPyIntOrFloat(const Value& v) { return v.isNumber(); }             // isinstance(v, (int, float))
inline bool isBoolValue(const Value& v, bool b) { return v.isBool() && v.boolean() == b; }  // `v is b`
inline bool nonEmptyStr(const Value& v) { return v.isStr() && !py::strip(v.str()).empty(); }
inline Value I(long long i) { return Value::integer(i); }
inline Value F(double d) { return Value::real(d); }
inline Value S(std::string s) { return Value::string(std::move(s)); }
inline Value B(bool b) { return Value::boolean(b); }

// d.get(key) by reference (None when missing); AttributeError (TypeError) when d is not a dict, as in Python.
inline const Value& get(const Value& d, std::string_view key) {
    static const Value none;
    if (!d.isObj()) py::raise(py::ErrorKind::Type, "'" + d.typeName() + "' object has no attribute 'get'");
    const Value* p = d.find(key);
    return p ? *p : none;
}
// d.get(key, default) by value.
inline Value getOr(const Value& d, std::string_view key, Value def) {
    if (!d.isObj()) py::raise(py::ErrorKind::Type, "'" + d.typeName() + "' object has no attribute 'get'");
    const Value* p = d.find(key);
    return p ? *p : def;
}
// `d if isinstance(d, dict) else {}` / `x if isinstance(x, list) else []`.
inline const Value& dictOrEmpty(const Value& v) {
    static const Value empty = Value::object();
    return v.isObj() ? v : empty;
}
inline const Value& listOrEmpty(const Value& v) {
    static const Value empty = Value::array();
    return v.isArr() ? v : empty;
}
// `x in (a, b, ...)` on strings: Python == between a value and str literals.
inline bool inStrs(const Value& v, std::initializer_list<std::string_view> opts) {
    if (!v.isStr()) return false;
    return std::any_of(opts.begin(), opts.end(), [&](std::string_view o) { return v.str() == o; });
}
inline bool inStrs(const Value& v, const std::vector<std::string>& opts) {
    return v.isStr() && std::find(opts.begin(), opts.end(), v.str()) != opts.end();
}
// `for x in v`: a list's items, a str's characters, a dict's keys; TypeError for other values.
inline std::vector<Value> iterItems(const Value& v) {
    if (v.isArr()) return v.items();
    std::vector<Value> out;
    if (v.isStr()) {
        for (char32_t c : py::codepoints(v.str())) {
            std::string s;
            py::appendUtf8(s, c);
            out.push_back(Value::string(std::move(s)));
        }
        return out;
    }
    if (v.isObj()) {
        for (const auto& k : v.keys()) out.push_back(Value::string(k));
        return out;
    }
    py::raise(py::ErrorKind::Type, "'" + v.typeName() + "' object is not iterable");
}
// Python numeric comparisons on values known to be numbers.
inline double num(const Value& v) { return v.real(); }
inline std::string pyBool(bool b) { return b ? "True" : "False"; }

// Python sorted() of a list of numbers, then the element at index i.
inline std::vector<double> sortedNums(const std::vector<Value>& vals) {
    std::vector<double> out;
    out.reserve(vals.size());
    for (const auto& v : vals) out.push_back(v.real());
    std::stable_sort(out.begin(), out.end());
    return out;
}

// ---------------------------------------------------------------------------------------------- PERSONAL
// (?i)([a-z]:\\users\\|/home/|/users/[^/]+/|[\w.+-]+@[\w-]+\.[\w.]+)
// \w: ASCII letters, digits, '_' and (batch convention, as pystyle.h) every non-ASCII code point.
inline bool personal(std::string_view text) {
    const auto cps = py::codepoints(text);
    const std::size_t n = cps.size();
    const auto lower = [&](std::size_t i) -> char32_t {
        const char32_t c = cps[i];
        return (c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c;
    };
    const auto isW = [](char32_t c) {
        return c >= 0x80 || (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
    };
    const auto at = [&](std::size_t i, std::string_view word) {
        if (i + word.size() > n) return false;
        for (std::size_t k = 0; k < word.size(); ++k)
            if (lower(i + k) != static_cast<char32_t>(word[k])) return false;
        return true;
    };
    for (std::size_t i = 0; i < n; ++i) {
        const char32_t c = lower(i);
        if (c >= 'a' && c <= 'z' && at(i + 1, ":\\users\\")) return true;
        if (c == '/' && at(i, "/home/")) return true;
        if (c == '/' && at(i, "/users/") && i + 7 < n && cps[i + 7] != '/') {
            for (std::size_t k = i + 8; k < n; ++k)
                if (cps[k] == '/') return true;
        }
        if (cps[i] == '@' && i > 0) {
            const char32_t p = cps[i - 1];
            if (!(isW(p) || p == '.' || p == '+' || p == '-')) continue;
            std::size_t j = i + 1;
            while (j < n && (isW(cps[j]) || cps[j] == '-')) ++j;
            if (j > i + 1 && j + 1 < n && cps[j] == '.' && (isW(cps[j + 1]) || cps[j + 1] == '.')) return true;
        }
    }
    return false;
}

// any(PERSONAL.search(s) for s in _strings(data))
inline bool anyPersonal(const Value& v) {
    switch (v.type()) {
        case Value::Type::Str: return personal(v.str());
        case Value::Type::Obj:
            for (std::size_t i = 0; i < v.keys().size(); ++i)
                if (personal(v.keys()[i]) || anyPersonal(v.values()[i])) return true;
            return false;
        case Value::Type::Arr:
            for (const auto& x : v.items())
                if (anyPersonal(x)) return true;
            return false;
        default: return false;
    }
}

// ---------------------------------------------------------------------------------------------- loading
inline bool validUtf8(std::string_view s) {
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        int n = 0;
        char32_t cp = 0;
        if (c < 0x80) {
            ++i;
            continue;
        } else if ((c >> 5) == 6) {
            n = 1, cp = c & 0x1F;
        } else if ((c >> 4) == 14) {
            n = 2, cp = c & 0x0F;
        } else if ((c >> 3) == 30) {
            n = 3, cp = c & 0x07;
        } else {
            return false;
        }
        if (i + static_cast<std::size_t>(n) >= s.size()) return false;
        for (int k = 1; k <= n; ++k) {
            const auto d = static_cast<unsigned char>(s[i + k]);
            if ((d >> 6) != 2) return false;
            cp = (cp << 6) | (d & 0x3F);
        }
        if ((n == 1 && cp < 0x80) || (n == 2 && cp < 0x800) || (n == 3 && (cp < 0x10000 || cp > 0x10FFFF)) ||
            (cp >= 0xD800 && cp <= 0xDFFF))
            return false;
        i += n + 1;
    }
    return true;
}

// json.loads(Path(p).read_text(encoding="utf-8")); on failure errKind names the Python exception class.
inline std::optional<Value> loadReport(const fs::path& p, std::string& errKind) {
    std::error_code ec;
    if (!fs::exists(p, ec)) {
        errKind = "FileNotFoundError";
        return std::nullopt;
    }
    if (fs::is_directory(p, ec)) {
        // what open() raises for a folder: PermissionError on Windows, IsADirectoryError elsewhere
        errKind = mg::platform::kWindows ? "PermissionError" : "IsADirectoryError";
        return std::nullopt;
    }
    const auto text = py::readText(p);
    if (!text) {
        errKind = "PermissionError";
        return std::nullopt;
    }
    if (!validUtf8(*text)) {
        errKind = "UnicodeDecodeError";
        return std::nullopt;
    }
    auto v = py::loads(*text);
    if (!v) errKind = "JSONDecodeError";
    return v;
}

inline std::string baseName(const std::string& arg) {
    fs::path p = pathFromUtf8(arg);
    std::string s = utf8(p);
    while (s.size() > 1 && (s.back() == '/' || s.back() == '\\')) s.pop_back();
    return utf8(pathFromUtf8(s).filename());
}

// A Python uncaught exception: traceback on stderr, exit 1, nothing on stdout.
inline int traceback(const py::Error& e) {
    static const char* kinds[] = {"KeyError", "TypeError", "ValueError", "IndexError"};
    std::cerr << "Traceback (Python-compatible): " << kinds[static_cast<int>(e.kind)] << ": " << e.what() << "\n";
    return kExitDefects;
}

// ---------------------------------------------------------------------------------------------- report CLI
using CheckFn = std::vector<std::string> (*)(const Value& data, bool strict);

struct Fixture {
    const char* file;
    bool smokeOk;
    bool strictOk;
};

struct ReportSpec {
    const char* label;     // pass-line prefix, e.g. "frame_budget_check"
    const char* strictFlag;  // "--record" or "--baseline"
    const char* strictName;  // "record" or "baseline" (selftest messages)
    bool multi;            // several REPORT arguments (perf-baseline)
    CheckFn check;
    std::vector<Fixture> fixtures;
    // Pass line after the reports were checked clean.
    std::function<std::string(const std::vector<Value>&)> okLine;
    // Extra selftest cases (perf-baseline's personal path); returns failed count and adds to the case count.
    std::function<int(const fs::path& dir)> extraSelftest;
    int extraCases = 0;
};

// The script's selftest(directory): same order, messages and summary line. Exit 0 or 1 (a missing fixture is an
// uncaught exception in Python: exit 1).
inline int scriptSelftest(const ReportSpec& spec, const fs::path& dir) {
    int bad = 0;
    try {
        for (const auto& f : spec.fixtures) {
            std::string kind;
            const auto data = loadReport(dir / f.file, kind);
            if (!data) {
                std::cerr << "Traceback (Python-compatible): " << kind << ": " << f.file << "\n";
                return kExitDefects;
            }
            for (const bool strict : {false, true}) {
                const bool expect = strict ? f.strictOk : f.smokeOk;
                const bool got = spec.check(*data, strict).empty();
                if (got != expect) {
                    ++bad;
                    std::cout << "ERROR selftest " << f.file << " (" << (strict ? spec.strictName : "smoke")
                              << "): accepted=" << pyBool(got) << ", expected " << pyBool(expect) << "\n";
                }
            }
        }
        if (spec.extraSelftest) bad += spec.extraSelftest(dir);
    } catch (const py::Error& e) {
        return traceback(e);
    }
    if (bad) return kExitDefects;
    std::cout << spec.label << ": selftest OK cases=" << 2 * spec.fixtures.size() + spec.extraCases << "\n";
    return kExitOk;
}

inline int usageError(const std::string& msg) {
    std::cerr << "usage error: " << msg << "\n";
    return kExitError;
}

inline int runReport(const ReportSpec& spec, const Context& ctx) {
    std::vector<std::string> reports;
    std::optional<std::string> selftestDir;
    bool strict = false, smoke = false;
    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        const std::string& a = ctx.args[i];
        if (a == "--selftest") {
            if (i + 1 >= ctx.args.size()) return usageError("argument --selftest: expected one argument");
            selftestDir = ctx.args[++i];
        } else if (a == spec.strictFlag) {
            strict = true;
        } else if (a == "--smoke") {
            smoke = true;
        } else if (a.size() > 1 && a[0] == '-') {
            return usageError("unrecognized arguments: " + a);
        } else {
            reports.push_back(a);
        }
    }
    if (strict && smoke) return usageError(std::string("argument --smoke: not allowed with argument ") + spec.strictFlag);
    if (!spec.multi && reports.size() > 1) return usageError("unrecognized arguments: " + reports[1]);
    if (selftestDir) return scriptSelftest(spec, pathFromUtf8(*selftestDir));
    if (reports.empty()) return usageError("no report given");
    bool failed = false;
    std::vector<Value> loaded;
    for (const auto& r : reports) {
        std::string kind;
        auto data = loadReport(pathFromUtf8(r), kind);
        if (!data) {
            std::cout << "ERROR " << baseName(r) << ": unreadable (" << kind << ")\n";
            return kExitError;
        }
        try {
            for (const auto& err : spec.check(*data, strict)) {
                std::cout << "ERROR " << baseName(r) << ": " << err << "\n";
                failed = true;
            }
        } catch (const py::Error& e) {
            return traceback(e);
        }
        loaded.push_back(std::move(*data));
    }
    if (failed) return kExitDefects;
    try {
        std::cout << spec.okLine(loaded) << "\n";
    } catch (const py::Error& e) {
        return traceback(e);
    }
    return kExitOk;
}

// len(data.get('rows', [])) as the scripts print it.
inline std::string lenOf(const Value& data, std::string_view key) {
    const Value v = getOr(data, key, Value::array());
    return std::to_string(v.size());
}

// ---------------------------------------------------------------------------------------------- framework self-test
// Fixture table from <root>/tests/fixtures/perf (every fixture in both modes) plus planted cases.
struct Plant {
    std::string name;
    std::function<void(Value&)> mutate;  // applied to a copy of the base fixture
    bool strict;                         // mode the planted report is checked in
    std::string needle;                  // expected substring of one error ("" = any refusal)
};

inline void reportSelfTest(Cases& c, const Context& ctx, const ReportSpec& spec, const char* baseFixture,
                           const std::vector<Plant>& plants) {
    const fs::path dir = ctx.root / "tests" / "fixtures" / "perf";
    for (const auto& f : spec.fixtures) {
        std::string kind;
        const auto data = loadReport(dir / f.file, kind);
        if (!data) {
            c.expect(std::string(f.file) + "/readable", false, "fixture unreadable: " + kind);
            continue;
        }
        for (const bool strict : {false, true}) {
            bool got = false;
            try {
                got = spec.check(*data, strict).empty();
            } catch (const py::Error&) {
                got = false;
            }
            const bool expect = strict ? f.strictOk : f.smokeOk;
            c.expect(std::string(f.file) + (strict ? "/strict" : "/smoke"), got == expect,
                     "accepted=" + pyBool(got) + ", expected " + pyBool(expect));
        }
    }
    std::string kind;
    const auto base = loadReport(dir / baseFixture, kind);
    if (!base) {
        c.expect("plants/base", false, std::string("base fixture unreadable: ") + baseFixture);
        return;
    }
    c.expect("plants/base-accepted", spec.check(*base, true).empty() && spec.check(*base, false).empty(),
             "the base fixture of the planted cases is refused");
    for (const auto& p : plants) {
        Value v = *base;
        std::vector<std::string> errs;
        try {
            p.mutate(v);
            errs = spec.check(v, p.strict);
        } catch (const py::Error& e) {
            errs.push_back(std::string("exception: ") + e.what());
        }
        const bool hit = p.needle.empty() ? !errs.empty()
                                          : std::any_of(errs.begin(), errs.end(), [&](const std::string& e) {
                                                return e.find(p.needle) != std::string::npos;
                                            });
        c.expect("planted/" + p.name, hit, "planted report not refused with: " + p.needle);
    }
}

}  // namespace mg::repo_check::perf
