#pragma once
// MG-715 (R6-140) shared verdict table of the component metamorphic suites (core.r6_mt_engines, core.r6_mt_analyzers,
// core.r6_mt_export). Contract: specs/715-mg-715-engine-analyzer-and-export-metamorphic-suite/contracts/verdicts.md.
// One verdict per component and relation (holds | fails | not_declared | not_checkable), compared with the recorded
// verdicts.json next to each check; `--write` regenerates the record. A planted altered verdict must be refused, so the
// comparison is itself tested. Qt-free, offline.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"

namespace mttest {

inline constexpr const char* kVerdictSchema = "midigenesis.r6.metamorphic_verdicts.v1";

inline int failures = 0;
inline void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

// One component x relation. Cases are added with pass/fail/inapplicable; the verdict follows the data-model rule.
struct Verdict {
    std::string component, relation;
    bool declared = true;
    std::string reason;  // not_declared / not_checkable reason
    int cases = 0, applied = 0;
    std::map<std::string, int> inapplicable;
    std::string counterexample;  // first mismatch
    bool failed = false;
    mg::Json exemption;  // MG-884: declared exemption of an engine suite row; recorded only when set

    void inapplicableCase(const std::string& why) {
        ++cases;
        ++inapplicable[why];
    }
    // An applied case: ok, or the first mismatch kept as counterexample.
    void appliedCase(bool ok, const std::string& mismatch) {
        ++cases;
        ++applied;
        if (!ok && !failed) {
            failed = true;
            counterexample = mismatch;
        }
    }
    std::string verdict() const {
        if (!declared) return "not_declared";
        if (applied == 0) return "not_checkable";
        return failed ? "fails" : "holds";
    }
    mg::Json json() const {
        mg::Json j = mg::Json::object();
        j["component"] = component;
        j["relation"] = relation;
        j["verdict"] = verdict();
        j["cases"] = cases;
        j["applied"] = applied;
        mg::Json in = mg::Json::object();
        for (const auto& [k, v] : inapplicable) in[k] = v;
        j["inapplicable"] = in;
        if (failed) j["counterexample"] = counterexample;
        if (!exemption.isNull()) j["exemption"] = exemption;
        if (!declared) j["reason"] = reason;
        else if (applied == 0) j["reason"] = inapplicable.empty() ? std::string("no case") : "every case inapplicable";
        return j;
    }
};

struct Table {
    std::string suite;
    mg::Json inputs = mg::Json::object();
    std::map<std::pair<std::string, std::string>, Verdict> rows;  // sorted by component then relation

    Verdict& at(const std::string& component, const std::string& relation) {
        auto& v = rows[{component, relation}];
        v.component = component;
        v.relation = relation;
        return v;
    }
    mg::Json json() const {
        mg::Json j = mg::Json::object();
        j["schema"] = kVerdictSchema;
        j["suite"] = suite;
        j["inputs"] = inputs;
        mg::Json a = mg::Json::array();
        for (const auto& [k, v] : rows) a.push(v.json());
        j["verdicts"] = a;
        return j;
    }
    std::string text() const { return json().dump(2) + "\n"; }
};

inline std::string readText(const std::filesystem::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    std::string out;
    for (char c : o.str())
        if (c != '\r') out += c;
    return out;
}

// Differences between a computed table text and a recorded text: missing, extra and differing verdicts, and any
// difference in the header. Empty = equal.
inline std::vector<std::string> compareTables(const std::string& computed, const std::string& recorded) {
    std::vector<std::string> out;
    auto c = mg::Json::parse(computed);
    auto r = mg::Json::parse(recorded);
    if (!r.ok()) return {"recorded verdicts are not JSON (" + r.error().message + ")"};
    auto index = [](const mg::Json& t) {
        std::map<std::string, std::string> m;
        if (t["verdicts"].isArray())
            for (const auto& v : t["verdicts"].asArray()) m[v["component"].asString() + " | " + v["relation"].asString()] = v.dump();
        return m;
    };
    const auto mc = index(c.value()), mr = index(r.value());
    for (const auto& [k, v] : mc) {
        const auto it = mr.find(k);
        if (it == mr.end()) out.push_back("missing from the record: " + k);
        else if (it->second != v) out.push_back("differs: " + k + "\n  recorded " + it->second + "\n  computed " + v);
    }
    for (const auto& [k, v] : mr)
        if (!mc.count(k)) out.push_back("recorded but not computed: " + k);
    for (const char* f : {"schema", "suite", "inputs"})
        if (c.value()[f].dump() != r.value()[f].dump()) out.push_back(std::string("header field differs: ") + f);
    if (out.empty() && computed != recorded) out.push_back("verdict file text differs (formatting or order)");
    return out;
}

// Prints the verdicts, then (write mode) writes the record or (check mode) compares it and checks that a planted
// altered verdict is refused. Returns the process exit code.
inline int finish(const char* program, const Table& t, const std::filesystem::path& record, bool write) {
    std::map<std::string, int> counts;
    for (const auto& [k, v] : t.rows) {
        const std::string verdict = v.verdict();
        ++counts[verdict];
        std::printf("%-44s %-26s %-14s cases %d applied %d%s%s\n", v.component.c_str(), v.relation.c_str(), verdict.c_str(),
                    v.cases, v.applied, v.failed ? "  counterexample: " : "", v.failed ? v.counterexample.c_str() : "");
    }
    const std::string text = t.text();
    if (write) {
        std::ofstream f(record, std::ios::binary);
        f << text;
        std::printf("written %s\n", record.string().c_str());
        return f ? 0 : 1;
    }
    for (const auto& d : compareTables(text, readText(record))) check(false, d);
    // SC-003: the comparison refuses one altered verdict.
    if (!t.rows.empty()) {
        Table planted = t;
        auto& first = planted.rows.begin()->second;
        first.declared = !first.declared;
        first.reason = "planted";
        check(!compareTables(planted.text(), text).empty(), "a planted altered verdict is refused");
    }
    for (const auto& [k, v] : t.rows)
        if (v.failed) check(!v.counterexample.empty(), v.component + " " + v.relation + ": fails without a counterexample");
    if (failures) {
        std::printf("%s: %d failure(s)\n", program, failures);
        return 1;
    }
    std::string summary;
    for (const auto& [k, n] : counts) summary += ", " + std::to_string(n) + " " + k;
    std::printf("%s: OK (%zu verdicts%s)\n", program, t.rows.size(), summary.c_str());
    return 0;
}

}  // namespace mttest
