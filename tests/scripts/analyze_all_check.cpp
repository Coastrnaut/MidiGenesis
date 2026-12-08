// MG-121 follow-up (paper/code mismatch item 13) cli.analyze_all_metrics, converted to C++ by MG-969 (Round 7 HA; was
// analyze_all_check.py). `midigenesis analyze --all` reports every catalogue metric.
// Runs the real CLI three times on FILE (a process only; no product code). The default output keeps the baseline
// metrics; `--all` reports one entry per metric of the registry export (docs/metrics/metric-registry.json, a pinned
// reference kept in sync by core.metric_baseline), with the same entry shape, ids equal to the registry ids,
// `metricCount` equal to the registry count, and the same keys in the same order on a second run. `analyze --all FILE`
// (flag first) gives the same result. JSON is read with the test-only reader of tests/harness; key order is read from
// the raw text, as the old check read it from its ordered dictionaries.
// Prints "analyze_all_check: OK metrics=N" on success; exits 1 with "FAIL ..." lines otherwise.
// Usage: mg_core_tests analyze_all_check CLI_EXE FILE REGISTRY_JSON
// Assertion map: specs/969-mg-969-convert-cli-checks/evidence/analyze_all_check.assertion-map.md
#include "files.h"
#include "json_canon.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <iterator>
#include <cstdio>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace {

using mgh::JsonValue;

int g_fails = 0;
constexpr const char* kParseId = "AA-014";  // an analyze output that is not JSON (raised in the old check)

bool check(bool cond, const std::string& id, const std::string& what) {
    if (!cond) {
        ++g_fails;
        std::printf("FAIL %s\n", what.c_str());
        std::fflush(stdout);
        (void)id;
    }
    return cond;
}

std::string trim(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) {
        return std::string();
    }
    const auto e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

// ---- member order from raw JSON text (the test-only reader keeps members sorted)
std::size_t ws(const std::string& t, std::size_t i) {
    while (i < t.size() && (t[i] == ' ' || t[i] == '\t' || t[i] == '\r' || t[i] == '\n')) {
        ++i;
    }
    return i;
}

std::size_t stringEnd(const std::string& t, std::size_t i) {
    for (std::size_t k = i + 1; k < t.size(); ++k) {
        if (t[k] == '\\') {
            ++k;
        } else if (t[k] == '"') {
            return k + 1;
        }
    }
    return std::string::npos;
}

std::size_t valueEnd(const std::string& t, std::size_t i) {
    if (i >= t.size()) {
        return std::string::npos;
    }
    if (t[i] == '"') {
        return stringEnd(t, i);
    }
    if (t[i] == '{' || t[i] == '[') {
        int depth = 0;
        for (std::size_t k = i; k < t.size(); ++k) {
            if (t[k] == '"') {
                k = stringEnd(t, k);
                if (k == std::string::npos) {
                    return k;
                }
                --k;
            } else if (t[k] == '{' || t[k] == '[') {
                ++depth;
            } else if ((t[k] == '}' || t[k] == ']') && --depth == 0) {
                return k + 1;
            }
        }
        return std::string::npos;
    }
    std::size_t k = i;
    while (k < t.size() && t[k] != ',' && t[k] != '}' && t[k] != ']' && t[k] != ' ' && t[k] != '\r' && t[k] != '\n') {
        ++k;
    }
    return k;
}

// Member names (raw, without quotes) and value offsets of the object starting at i, in source order.
std::vector<std::pair<std::string, std::size_t>> members(const std::string& t, std::size_t i) {
    std::vector<std::pair<std::string, std::size_t>> out;
    i = ws(t, i);
    if (i >= t.size() || t[i] != '{') {
        return out;
    }
    i = ws(t, i + 1);
    while (i < t.size() && t[i] == '"') {
        const std::size_t ke = stringEnd(t, i);
        if (ke == std::string::npos) {
            return out;
        }
        std::size_t c = ws(t, ke);
        if (c >= t.size() || t[c] != ':') {
            return out;
        }
        const std::size_t v = ws(t, c + 1);
        out.push_back({t.substr(i + 1, ke - i - 2), v});
        const std::size_t ve = valueEnd(t, v);
        if (ve == std::string::npos) {
            return out;
        }
        i = ws(t, ve);
        if (i < t.size() && t[i] == ',') {
            i = ws(t, i + 1);
        }
    }
    return out;
}

std::vector<std::string> metricOrder(const std::string& raw) {
    std::vector<std::string> names;
    for (const auto& [k, v] : members(raw, 0)) {
        if (k == "metrics") {
            for (const auto& m : members(raw, v)) {
                names.push_back(m.first);
            }
        }
    }
    return names;
}

// ---- runs
struct Analysis {
    std::optional<JsonValue> doc;  // nullopt: non-zero exit or not JSON
    std::string raw;
};

Analysis analyze(const std::string& exe, const std::vector<std::string>& args, const std::string& parseId) {
    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = args;
    spec.timeoutSeconds = 300;
    const auto r = mgh::run(spec);
    Analysis a;
    a.raw = r.out;
    if (r.exitCode != 0) {
        std::string joined;
        for (const auto& x : args) {
            joined += (joined.empty() ? "" : " ") + x;
        }
        check(false, "AA-001", "exit " + std::to_string(r.exitCode) + " for " + joined + ": " + trim(r.err));
        a.doc = JsonValue{};
        a.doc->kind = JsonValue::Kind::Object;
        return a;
    }
    try {
        a.doc = mgh::parseJson(r.out);
    } catch (const mgh::JsonError& e) {
        check(false, parseId, std::string("analyze output is not JSON: ") + e.what());
    }
    return a;
}

const JsonValue* metricsOf(const std::optional<JsonValue>& doc) {
    if (!doc) {
        return nullptr;
    }
    const JsonValue* m = doc->find("metrics");
    return m && m->kind == JsonValue::Kind::Object ? m : nullptr;
}

std::size_t sizeOf(const JsonValue* m) { return m ? m->members.size() : 0; }

bool numberEquals(const JsonValue* v, double expected) {
    if (!v || v->kind != JsonValue::Kind::Number) {
        return false;
    }
    try {
        return std::stod(v->text) == expected;
    } catch (...) {
        return false;
    }
}

std::string repr(const JsonValue* v) {
    if (!v) {
        return "None";
    }
    return v->kind == JsonValue::Kind::String ? "'" + v->text + "'" : mgh::canonical(*v);
}

std::string pyList(const std::vector<std::string>& v, std::size_t n) {
    std::string s = "[";
    for (std::size_t k = 0; k < v.size() && k < n; ++k) {
        s += (k ? ", '" : "'") + v[k] + "'";
    }
    return s + "]";
}

}  // namespace

MG_TEST_MAIN_ARGS(analyze_all_check, int argc, char** argv) {
    if (argc != 4) {
        std::printf("Usage: analyze_all_check CLI_EXE FILE REGISTRY_JSON\n");
        return 2;
    }
    const std::string exe = argv[1], path = argv[2], registryPath = argv[3];
    JsonValue registry;
    try {
        registry = mgh::parseJson(mgh::readBytes(registryPath));
    } catch (const std::exception& e) {
        check(false, "AA-013", std::string("registry export unreadable: ") + e.what());
        std::printf("FAIL cannot continue without the registry export\n");
        return 1;
    }
    std::vector<std::string> ids;
    if (const auto* list = registry.find("metrics"); list && list->kind == JsonValue::Kind::Array) {
        for (const auto& m : list->items) {
            if (const auto* id = m.find("id")) {
                ids.push_back(id->text);
            }
        }
    }
    const JsonValue* countV = registry.find("count");
    const JsonValue* baseV = registry.find("baseline_count");
    const double count = countV ? std::stod(countV->text) : -1;
    const double baselineCount = baseV ? std::stod(baseV->text) : -1;
    const std::string countText = countV ? countV->text : "None";
    check(static_cast<double>(ids.size()) == count, "AA-002",
          "registry export lists " + std::to_string(ids.size()) + " ids but count is " + countText);

    const Analysis def = analyze(exe, {"analyze", path}, kParseId);
    const JsonValue* defMetrics = metricsOf(def.doc);
    check(static_cast<double>(sizeOf(defMetrics)) == baselineCount, "AA-003",
          "default analyze reports " + std::to_string(sizeOf(defMetrics)) + " metrics, expected the " +
              (baseV ? baseV->text : std::string("None")) + " baseline metrics");
    check(!(def.doc && def.doc->find("metricCount")), "AA-004",
          "default analyze output gained metricCount (must stay unchanged)");

    const Analysis full = analyze(exe, {"analyze", path, "--all"}, kParseId);
    const JsonValue* metrics = metricsOf(full.doc);
    check(static_cast<double>(sizeOf(metrics)) == count, "AA-005",
          "analyze --all reports " + std::to_string(sizeOf(metrics)) + " metrics, the catalogue has " + countText);
    const JsonValue* mc = full.doc ? full.doc->find("metricCount") : nullptr;
    check(numberEquals(mc, count), "AA-006", "metricCount " + repr(mc) + " != catalogue size " + countText);
    {
        std::set<std::string> want(ids.begin(), ids.end());
        std::set<std::string> got;
        if (metrics) {
            for (const auto& [k, v] : metrics->members) {
                got.insert(k);
            }
        }
        std::vector<std::string> sortedIds = ids;
        std::sort(sortedIds.begin(), sortedIds.end());
        std::vector<std::string> sortedGot(got.begin(), got.end());
        std::vector<std::string> missing, extra;
        std::set_difference(want.begin(), want.end(), got.begin(), got.end(), std::back_inserter(missing));
        std::set_difference(got.begin(), got.end(), want.begin(), want.end(), std::back_inserter(extra));
        check(sortedGot == sortedIds, "AA-007",
              "analyze --all ids differ from the registry ids: missing " + pyList(missing, 5) + " extra " +
                  pyList(extra, 5));
    }
    if (metrics) {
        for (const auto& [mid, e] : metrics->members) {
            std::vector<std::string> keys;
            for (const auto& [k, v] : e.members) {
                keys.push_back(k);
            }
            const std::vector<std::string> shape = {"confidence", "explanation", "unknown", "value"};
            if (e.kind != JsonValue::Kind::Object || keys != shape) {
                check(false, "AA-008",
                      "metric " + mid + " has keys " + pyList(keys, keys.size()) + ", expected the default entry shape");
                break;
            }
        }
    }
    if (defMetrics) {
        for (const auto& [mid, e] : defMetrics->members) {
            const JsonValue* other = metrics ? metrics->find(mid) : nullptr;
            if (!other || mgh::firstDifference(*other, e)) {
                check(false, "AA-009", "baseline metric " + mid + " differs between default and --all");
                break;
            }
        }
    }
    for (const char* key : {"melodySource", "songMetrics", "composite", "hardGatePassed", "note"}) {
        check(full.doc && full.doc->find(key), "AA-010", std::string("analyze --all lost the ") + key + " block");
    }

    const Analysis again = analyze(exe, {"analyze", "--all", path}, kParseId);
    const std::vector<std::string> order1 = metrics ? metricOrder(full.raw) : std::vector<std::string>();
    const std::vector<std::string> order2 = metricsOf(again.doc) ? metricOrder(again.raw) : std::vector<std::string>();
    check(order2 == order1, "AA-011", "metric order differs between two --all runs");
    check(full.raw == again.raw, "AA-012", "analyze --all output is not identical across runs and flag positions");

    if (g_fails != 0) {
        return 1;
    }
    std::printf("analyze_all_check: OK metrics=%zu\n", sizeOf(metrics));
    return 0;
}
