// gate-evidence (CTest governance.gate_evidence and governance.gate_evidence_negative; MG-858; was
// scripts/gate_evidence_check.py of MG-570): offline check of recorded native gate manifests, "no pass on missing
// tests" against a `ctest -N` list of the same revision, and the hosted windows-ci run of the gated commit.
//
//   mg_repo_check gate-evidence manifests [--manifest PATH ...] [--latest N] --known-commits FILE [--root DIR]
//   mg_repo_check gate-evidence verify --manifest PATH [--ctest-list FILE] [--ci-json FILE] [--ci-log FILE] [--out FILE]
//                                      --known-commits FILE [--root DIR]
//   mg_repo_check gate-evidence revisions [--manifest PATH ...] [--latest N] [--root DIR]
//   mg_repo_check gate-evidence selftest --head SHA
//
// mg_repo_check starts no process: cmake/GateEvidence.cmake prints the revisions to look up (`revisions`), runs
// `git cat-file -e <sha>^{commit}` for each and passes the commits git knows with --known-commits; it also does the
// `ctest-list` export and the read-only `gh` query (--ci). Rules, order and every output line are the script's:
// manifest ..., FLAKY ..., REFUSED <reason>, "gate_evidence_check manifests: OK (N manifest(s))",
// "gate_evidence_check verify: OK". Exit 0 verified, 1 refused, 2 unreadable input or a missing --known-commits.
#include <algorithm>
#include <array>
#include <functional>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>

#include "../helpers/py_json.h"
#include "gate_text.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using py::Value;
namespace u = gatetext;

const std::regex kShaRe("^[0-9a-f]{40}$");
const std::regex kRunRe("^\\d{8}T\\d{6}Z$");
const std::regex kSha256Re("^[0-9a-f]{64}$");
// MG-1285: gate runs from this time on must name the gate script that ran (the manifest's build.gate_script_sha256, written
// by cmake/gate.cmake). Earlier runs were recorded by scripts that did not write it and keep their verdict.
const char* kScriptHashSince = "20261224T000000Z";
const std::regex kResultRe("^\\s*\\d+/\\d+\\s+Test\\s+#(\\d+):\\s+(\\S+)\\s+\\.*\\**\\s*(.+?)\\s+[\\d.]+\\s+sec\\s*$");
const std::regex kSummaryRe("(\\d+)% tests passed,?\\s*(?:(\\d+) tests? failed )?out of (\\d+)");
const std::regex kBadRe("^\\s*\\d+/\\d+\\s+Test\\s+#\\d+:.*(?:\\*\\*\\*|\\bNot Run\\b|\\bDisabled\\b)"
                        "|^\\s*\\d+ - \\S+ \\((?:Failed|Not Run|Disabled|Timeout|Skipped|SEGFAULT|Exception)\\)",
                        std::regex::ECMAScript | std::regex::icase);
const std::regex kRetryRe("^\\s*Test\\s+#(\\d+):\\s+(\\S+)\\s+\\.*\\**\\s*(.+?)\\s+[\\d.]+\\s+sec\\s*$");
const std::regex kCountedBadRe("^\\s*\\d+/\\d+\\s+Test\\s+#(\\d+):.*\\*\\*\\*");
// A counted failure whose ctest message wraps (a PASS_REGULAR_EXPRESSION ending in a newline prints
// "Regex=[...\n] 11.39 sec"), so its time is on a later line: still a counted result line (lead fix 2026-12-05).
const std::regex kWrappedBadRe("^\\s*\\d+/\\d+\\s+Test\\s+#(\\d+):\\s+(\\S+)\\s+\\.*\\*\\*\\*(\\w+)");
// `gh run view --log` line prefix "<job>\t<step>\t<UTC time> " (optionally with a BOM before the time).
const std::regex kGhLogPrefix("^[^\\t\\n]+\\t[^\\t\\n]+\\t(?:\\xEF\\xBB\\xBF)?\\d{4}-\\d\\d-\\d\\dT[\\d:.]+Z ?");
const char* kCiWorkflow = "windows-ci";
const char* kCiTestStep = "Test Release (headless)";

struct Required {
    std::string group;
    std::vector<std::string> names;
    std::string cmd;
};
const std::vector<Required>& requiredSteps() {
    static const std::vector<Required> r = {
        {"configure", {"configure"}, "cmake --preset windows-msvc"},
        {"build-release", {"build-release"}, "--preset windows-msvc-release"},
        {"test-release", {"test-release"}, "ctest --preset windows-msvc-release"},
        {"core-configure", {"core-configure"}, "cmake --preset windows-msvc-core"},
        {"core-build", {"core-build", "core-build-release"}, "--preset windows-msvc-core-"},
        {"core-test", {"core-test", "core-test-release"}, "ctest --preset windows-msvc-core-"},
    };
    return r;
}
// Owner decision 96 (2026-12-14): the fast gate's default steps. A manifest with a test-product step is a fast-gate run
// and needs these three; the Qt-free proof is its configure step's link-closure guard plus the Qt-free tests that
// test-product runs (cmake/gate.cmake), so it has no core steps. Its early step test-governance (fail fast, 2026-12-20:
// the product suite's governance.* tests before test-product) is optional: a run may skip it by naming its steps, and
// runs recorded before it have none. When present it is a test step like the others (its log is checked and compared
// with the product list narrowed by its -R pattern).
const std::vector<Required>& fastRequiredSteps() {
    static const std::vector<Required> r = {
        {"configure", {"configure"}, "cmake --preset windows-msvc"},
        {"build-release", {"build-release"}, "--preset windows-msvc-release"},
        {"test-product", {"test-product"}, "ctest --preset windows-msvc-product"},
    };
    return r;
}
bool isTestStep(const std::string& n) {
    return n == "test-release" || n == "test-governance" || n == "test-product" || n == "test-debug" ||
           n == "core-test" || n == "core-test-release";
}

// MG-1202: a gate run on the Ninja + sccache presets records "preset_family": "windows-msvc-ninja" in its manifest
// (cmake/gate.cmake; the VS family, the host default, writes no key). Its step commands name the Ninja presets
// (windows-msvc-ninja, -ninja-release, -ninja-core, ...), which register the same tests as the VS presets.
const char* kNinjaFamily = "windows-msvc-ninja";

// The preset family a manifest records: "" for no key (the VS family); sets `bad` for a value that is not a string.
std::string presetFamily(const Value& m, bool& bad) {
    bad = false;
    if (!m.isObj()) return "";
    const Value f = m.get("preset_family");
    if (f.isNull()) return "";
    if (!f.isStr()) {
        bad = true;
        return "";
    }
    return f.str();
}

// A VS preset text as the Ninja family names it: "windows-msvc" -> "windows-msvc-ninja" at its first place.
std::string ninjaPreset(std::string text) {
    const std::string vs = "windows-msvc";
    if (const size_t at = text.find(vs); at != std::string::npos) text.insert(at + vs.size(), "-ninja");
    return text;
}

// A Ninja-family step command read with the VS preset names, for matching it with the VS ctest -N lists.
std::string vsPresetNames(std::string cmd) {
    const std::string from = "--preset windows-msvc-ninja", to = "--preset windows-msvc";
    for (size_t at = cmd.find(from); at != std::string::npos; at = cmd.find(from, at + to.size()))
        cmd.replace(at, from.size(), to);
    return cmd;
}

std::string join(const std::vector<std::string>& v, const std::string& sep, std::size_t limit = std::string::npos) {
    std::string out;
    for (std::size_t i = 0; i < v.size() && i < limit; ++i) out += (i ? sep : "") + v[i];
    return out;
}

// Path.read_text(encoding=..., errors="replace") with universal newlines; strips a BOM when sig is set.
std::optional<std::string> readTextFile(const fs::path& p, bool sig) {
    auto t = py::readText(p);
    if (t && sig && t->size() >= 3 && t->compare(0, 3, "\xEF\xBB\xBF") == 0) t->erase(0, 3);
    return t;
}

std::string nativeStr(fs::path p) {
    p.make_preferred();
    const std::u8string u = p.u8string();
    return std::string(reinterpret_cast<const char*>(u.data()), u.size());
}

std::string osErrorText(const fs::path& p) {
    std::error_code ec;
    if (fs::is_directory(p, ec)) return "[Errno 13] Permission denied: " + py::reprString(nativeStr(p));
    return "[Errno 2] No such file or directory: " + py::reprString(nativeStr(p));
}

// read_json: (value, error text); utf-8-sig.
std::optional<Value> readJsonFile(const fs::path& p, std::string& err) {
    const auto t = readTextFile(p, true);
    if (!t) {
        err = osErrorText(p);
        return std::nullopt;
    }
    return py::loads(*t, &err);
}

// Python's str() of a dict lookup with a default ("" unless given).
std::string strOf(const Value& v) { return py::str(v); }

// Tests that may be Skipped (never Failed) without refusing the gate evidence: each skips only on a host that lacks
// an optional development dependency, prints its reason, and has a guard proving it never passes when skipping.
// Lead decision 2026-12-05 (reversible): MG-860 made the MusicXML schema tests skip (exit 77) when no MSVC libxml2
// is installed; governance.r6_musicxml_xsd_skip_reason guards the skip. A skip is still not a pass: it is accepted
// here only for these names, and any other skipped, not-run or failed test keeps refusing the evidence.
// Lead decision 2026-12-05 (reversible): after the history rewrite .autonomy/evidence is local only, so the two
// recorded-corpus checks skip (SKIP_REGULAR_EXPRESSION "SKIPPED (local evidence not available") in a gate worktree
// that has no local copy; their PASS_REGULAR_EXPRESSION still requires the OK line, so a skip is never a pass.
// Owner decision 2026-12-12 ("Allow both skips"): since MG-1142 the two DAW report checks exit 77 (NOT RUN) when
// the local-only REAPER (MG-104) or Ableton (MG-295) evidence folder is absent on the host; a skip is never a pass.
const std::set<std::string>& hostSkipAllowed() {
    static const std::set<std::string> s = {"export.musicxml_xsd", "mcp.export_musicxml_xsd",
                                            "governance.r6_corpus_census", "governance.r6_critique_stored_corpus",
                                            "governance.daw_reaper_reports", "governance.daw_ableton_reports"};
    return s;
}
bool isAllowedHostSkip(const std::string& name, const std::string& result) {
    return result == "Skipped" && hostSkipAllowed().count(name);
}
const std::regex kSkipNameRe(R"(Test\s+#\d+:\s+(\S+)\s+\.*\*\*\*Skipped\b|^\s*\d+ - (\S+) \(Skipped\))");

struct LogResult {
    std::vector<std::pair<std::string, std::string>> results;  // insertion order, name -> final result word
    std::optional<std::array<long long, 3>> summary;
    std::vector<std::string> bad;
    std::vector<std::string> flaky;
};

void setResult(std::vector<std::pair<std::string, std::string>>& r, const std::string& name, const std::string& value) {
    for (auto& [k, v] : r)
        if (k == name) {
            v = value;
            return;
        }
    r.emplace_back(name, value);
}

LogResult parseTestLog(const std::string& text) {
    LogResult out;
    std::map<std::string, std::string> numbers;                         // name -> test number
    std::map<std::string, std::pair<std::string, std::string>> retries;  // number -> (name, result)
    std::vector<std::string> candidates;
    std::smatch m;
    for (const auto& ln : splitLines(text)) {
        if (std::regex_search(ln, m, kResultRe)) {
            setResult(out.results, m[2].str(), py::strip(m[3].str()));
            numbers[m[2].str()] = m[1].str();
        } else if (std::regex_search(ln, m, kWrappedBadRe)) {
            setResult(out.results, m[2].str(), m[3].str());
            numbers[m[2].str()] = m[1].str();
        } else if (std::regex_search(ln, m, kRetryRe)) {
            retries[m[1].str()] = {m[2].str(), py::strip(m[3].str())};
        }
        if (std::regex_search(ln, kBadRe)) candidates.push_back(ln);
    }
    std::set<std::string> flaky;
    for (auto& [name, result] : out.results) {
        const auto num = numbers.find(name);
        if (num == numbers.end()) continue;
        const auto r = retries.find(num->second);
        if (r != retries.end() && r->second.first == name && r->second.second == "Passed" && result != "Passed") {
            result = "Passed";
            flaky.insert(num->second);
        }
    }
    for (const auto& ln : candidates) {
        if (std::regex_search(ln, m, kCountedBadRe) && flaky.count(m[1].str())) continue;
        if (std::regex_search(ln, m, kSkipNameRe) && isAllowedHostSkip(m[1].matched ? m[1].str() : m[2].str(), "Skipped"))
            continue;
        out.bad.push_back(py::cpPrefix(py::strip(ln), 160));
    }
    for (const auto& ln : splitLines(text)) {
        if (std::regex_search(ln, m, kSummaryRe)) {
            out.summary = std::array<long long, 3>{std::stoll(m[1].str()), m[2].matched ? std::stoll(m[2].str()) : 0,
                                                   std::stoll(m[3].str())};
            break;
        }
    }
    for (const auto& [name, num] : numbers)
        if (flaky.count(num)) out.flaky.push_back(name);
    std::sort(out.flaky.begin(), out.flaky.end());
    return out;
}

std::set<std::string> checkTestLog(const std::string& name, const std::string& text, std::vector<std::string>& findings,
                                   std::vector<std::string>* flaky) {
    const LogResult r = parseTestLog(text);
    if (flaky)
        for (const auto& n : r.flaky) flaky->push_back(name + ": " + n);
    std::set<std::string> names;
    for (const auto& [k, v] : r.results) names.insert(k);
    if (!r.summary) {
        findings.push_back(name + ": no ctest summary line");
        return names;
    }
    const auto [pct, failed, total] = *r.summary;
    if (pct != 100 || failed) findings.push_back(name + ": summary " + std::to_string(pct) + "% passed, " + std::to_string(failed) + " failed");
    if (static_cast<long long>(r.results.size()) != total)
        findings.push_back(name + ": " + std::to_string(r.results.size()) + " distinct test result lines, summary says " + std::to_string(total));
    if (total == 0) findings.push_back(name + ": zero tests ran");
    std::vector<std::string> notPassed;
    for (const auto& [k, v] : r.results)
        if (v != "Passed" && !isAllowedHostSkip(k, v)) notPassed.push_back(k);
    std::sort(notPassed.begin(), notPassed.end());
    if (!notPassed.empty()) findings.push_back(name + ": not passed: " + join(notPassed, ", ", 10));
    for (std::size_t i = 0; i < r.bad.size() && i < 10; ++i) findings.push_back(name + ": not-run/skipped/failed line: " + r.bad[i]);
    return names;
}

// Ordered dict of steps keyed by name (Python dict: a repeated key keeps its first position, takes the last value).
struct Steps {
    std::vector<std::pair<std::string, Value>> items;  // key repr -> step
    std::vector<Value> names;
    const Value* find(const std::string& name) const {
        const std::string key = py::reprString(name);
        for (const auto& [k, v] : items)
            if (k == key) return &v;
        return nullptr;
    }
};
Steps stepsOf(const Value& m) {
    Steps s;
    const Value list = m.isObj() ? m.get("steps", Value::array()) : Value::array();
    if (!list.isArr()) return s;
    for (const auto& st : list.items()) {
        const Value name = st.isObj() ? st.get("name") : Value();
        const std::string key = py::repr(name);
        bool found = false;
        for (std::size_t i = 0; i < s.items.size(); ++i)
            if (s.items[i].first == key) {
                s.items[i].second = st;
                found = true;
            }
        if (!found) {
            s.items.emplace_back(key, st);
            s.names.push_back(name);
        }
    }
    return s;
}

struct ManifestResult {
    std::optional<Value> manifest;
    std::vector<std::pair<std::string, std::set<std::string>>> tests;  // step name -> test names, step order
};

ManifestResult checkManifest(const fs::path& root, const fs::path& mpath, const std::set<std::string>& known,
                             std::vector<std::string>& findings, std::vector<std::string>* flaky) {
    ManifestResult out;
    std::string err;
    auto m = readJsonFile(mpath, err);
    const std::string rel = utf8(mpath);
    if (!m) {
        findings.push_back(nativeStr(mpath) + ": unreadable manifest (" + err + ")");  // str(Path): native separators
        return out;
    }
    const Value& mv = *m;
    const std::string rev = mv.isObj() ? strOf(mv.get("source_revision", Value::string(""))) : "";
    if (!std::regex_match(rev, kShaRe)) {
        findings.push_back(rel + ": source_revision is not an exact 40-hex commit ('" + rev + "')");
    } else if (!known.count(rev)) {
        findings.push_back(rel + ": commit " + rev + " is not in this repository's history");
    }
    const Value dirty = mv.isObj() ? mv.get("worktree_dirty") : Value();
    if (!(dirty.isBool() && !dirty.boolean()))
        findings.push_back(rel + ": worktree_dirty is " + py::repr(dirty) + " (must be false)");
    const Value build = mv.isObj() ? mv.get("build") : Value();
    const Value scriptSha = build.isObj() ? build.get("gate_script_sha256") : Value();
    const std::string runId = mv.isObj() ? strOf(mv.get("run_id", Value::string(""))) : "";
    if (scriptSha.isNull()) {
        if (std::regex_match(runId, kRunRe) && runId >= kScriptHashSince)
            findings.push_back(rel + ": build.gate_script_sha256 is missing (required for runs from " + kScriptHashSince + ")");
    } else if (!scriptSha.isStr() || !std::regex_match(scriptSha.str(), kSha256Re)) {
        findings.push_back(rel + ": build.gate_script_sha256 is not a lower-case SHA-256");
    }
    const Steps steps = stepsOf(mv);
    for (std::size_t i = 0; i < steps.items.size(); ++i) {
        const Value& s = steps.items[i].second;
        const std::string name = strOf(steps.names[i]);
        const Value logv = s.isObj() ? s.get("log", Value::string("")) : Value::string("");
        const fs::path log = root / pathFromUtf8(strOf(logv));
        const Value exitv = s.isObj() ? s.get("exit_code") : Value();
        if (!py::eq(exitv, Value::integer(0))) findings.push_back(rel + ": step " + name + " exit code " + strOf(exitv));
        std::error_code ec;
        if (!fs::is_regular_file(log, ec)) {
            findings.push_back(rel + ": step " + name + " log missing (" + strOf(s.isObj() ? s.get("log") : Value()) + ")");
            continue;
        }
        const auto hash = u::fileSha256(log);
        const Value want = s.isObj() ? s.get("log_sha256") : Value();
        if (!hash || !want.isStr() || want.str() != *hash) findings.push_back(rel + ": step " + name + " log SHA-256 differs from the manifest");
        if (steps.names[i].isStr() && isTestStep(name)) {
            const auto text = readTextFile(log, false).value_or(std::string());
            out.tests.emplace_back(name, checkTestLog(rel + ":" + name, text, findings, flaky));
        }
    }
    bool badFamily = false;
    const std::string family = presetFamily(mv, badFamily);
    const bool ninja = family == kNinjaFamily;
    if (badFamily) findings.push_back(rel + ": preset_family is not a string");
    else if (!family.empty() && !ninja)
        findings.push_back(rel + ": unsupported preset_family '" + family + "' (" + kNinjaFamily + " or no key)");
    for (const auto& req : steps.find("test-product") ? fastRequiredSteps() : requiredSteps()) {
        std::vector<const Value*> present;
        for (const auto& n : req.names)
            if (const Value* s = steps.find(n)) present.push_back(s);
        const std::string want = ninja ? ninjaPreset(req.cmd) : req.cmd;
        if (present.empty()) {
            findings.push_back(rel + ": required step " + req.group + " missing (one of " + join(req.names, ", ") + ")");
        } else if (std::none_of(present.begin(), present.end(), [&](const Value* s) {
                       return strOf(s->isObj() ? s->get("command", Value::string("")) : Value::string("")).find(want) != std::string::npos;
                   })) {
            findings.push_back(rel + ": step " + req.group + " did not run '" + want + "'");
        }
    }
    // Owner decision 96 (review L2): a fast-gate record needs the whole product suite. A test-product step narrowed
    // with an include (-R) or exclude (-E) pattern, for example through GATE_TEST_REGEX, cannot be recorded.
    if (const Value* tp = steps.find("test-product")) {
        const std::string cmd = strOf(tp->isObj() ? tp->get("command", Value::string("")) : Value::string(""));
        if (cmd.find(" -R ") != std::string::npos || cmd.find(" -E ") != std::string::npos)
            findings.push_back(rel + ": step test-product was narrowed (" + cmd + "); a fast-gate record needs the whole product suite");
    }
    out.manifest = std::move(m);
    return out;
}

// Paths of the latest `count` gate manifests referenced by passing ledger records (sorted run ids).
std::vector<std::string> latestManifests(const fs::path& root, long long count, std::string& err, bool& ok,
                                         std::size_t* absent = nullptr) {
    ok = false;
    auto led = readJsonFile(root / ".autonomy" / "ledger.json", err);
    if (!led) return {};
    std::map<std::string, std::string> runs;
    try {
        const Value features = led->get("features", Value::array());
        for (const auto& f : features.items()) {
            if (!py::eq(f.get("state"), Value::string("pass"))) continue;
            const Value checks = f.get("checks", Value::array());
            for (const auto& c : checks.items()) {
                const Value rid = c.get("run_id");
                const Value logv = c.get("log", Value::string(""));
                if (!rid.truthy() || !rid.isStr() || !logv.isStr()) continue;
                const std::string log = logv.str();
                fs::path parent = pathFromUtf8(log).parent_path();
                const std::string man = parent.empty() ? std::string("manifest.json") : utf8(parent) + "/manifest.json";
                std::error_code ec;
                if (std::regex_match(rid.str(), kRunRe) && log.rfind(".autonomy/evidence/", 0) == 0) {
                    if (fs::is_regular_file(root / pathFromUtf8(man), ec)) runs[rid.str()] = man;
                    else if (absent) ++*absent;  // .autonomy/evidence/ is local only (owner 2026-12-05)
                }
            }
        }
    } catch (const py::Error& e) {
        err = e.what();
        return {};
    }
    ok = true;
    std::vector<std::string> out;
    for (const auto& [k, v] : runs) out.push_back(v);
    const long long n = static_cast<long long>(out.size());
    long long start = count > 0 ? std::max(0LL, n - count) : count == 0 ? 0 : std::min(n, -count);
    return std::vector<std::string>(out.begin() + start, out.end());
}

struct ListFile {
    std::optional<std::string> rev;
    std::vector<std::pair<std::string, std::set<std::string>>> lists;
    std::set<std::string>* find(const std::string& k) {
        for (auto& [n, s] : lists)
            if (n == k) return &s;
        return nullptr;
    }
};
ListFile parseList(const std::string& text) {
    ListFile out;
    std::set<std::string>* cur = nullptr;
    for (const auto& ln : splitLines(text)) {
        const std::string s = py::strip(ln);
        if (s.rfind("revision:", 0) == 0) {
            out.rev = py::strip(s.substr(9));
        } else if (s.size() >= 2 && s.front() == '[' && s.back() == ']') {
            const std::string name = s.substr(1, s.size() - 2);
            if (auto* existing = out.find(name)) {
                existing->clear();
                cur = existing;
            } else {
                out.lists.emplace_back(name, std::set<std::string>());
                cur = &out.lists.back().second;
            }
        } else if (!s.empty() && cur && s[0] != '#') {
            cur->insert(s);
        }
    }
    return out;
}

void compareLists(const std::string& label, const std::set<std::string>& ran, const std::set<std::string>& listed,
                  std::vector<std::string>& findings) {
    std::vector<std::string> missing, extra;
    std::set_difference(listed.begin(), listed.end(), ran.begin(), ran.end(), std::back_inserter(missing));
    std::set_difference(ran.begin(), ran.end(), listed.begin(), listed.end(), std::back_inserter(extra));
    if (!missing.empty())
        findings.push_back(label + ": " + std::to_string(missing.size()) + " listed test(s) missing from the log: " + join(missing, ", ", 10));
    if (!extra.empty())
        findings.push_back(label + ": " + std::to_string(extra.size()) + " test(s) in the log but not in ctest -N: " + join(extra, ", ", 10));
}

void checkCi(const Value& ci, const std::string& rev, std::vector<std::string>& findings) {
    const Value run = ci.get("run");
    if (!run.truthy()) {
        findings.push_back(std::string("ci: no ") + kCiWorkflow + " run for commit " + rev);
        return;
    }
    const std::string id = strOf(run.get("databaseId"));
    if (!py::eq(run.get("headSha"), Value::string(rev)))
        findings.push_back("ci: run " + id + " tested " + strOf(run.get("headSha")) + ", not " + rev);
    if (!py::eq(run.get("status"), Value::string("completed"))) findings.push_back("ci: run " + id + " is " + strOf(run.get("status")));
    if (!py::eq(run.get("conclusion"), Value::string("success")))
        findings.push_back("ci: run " + id + " conclusion " + strOf(run.get("conclusion")));
    const Value jobs = run.get("jobs", Value::array());
    if (!jobs.truthy()) findings.push_back("ci: run lists no jobs");
    std::vector<Value> testSteps;
    if (jobs.isArr())
        for (const auto& j : jobs.items()) {
            const Value steps = j.get("steps", Value::array());
            if (!py::eq(j.get("conclusion"), Value::string("success"))) {
                std::vector<std::string> failed;
                for (const auto& s : steps.items()) {
                    const Value c = s.get("conclusion");
                    if (!py::eq(c, Value::string("success")) && !py::eq(c, Value::string("skipped"))) failed.push_back(strOf(s.get("name")));
                }
                findings.push_back("ci: job " + strOf(j.get("name")) + " " + strOf(j.get("conclusion")) + " (steps: " +
                                   (failed.empty() ? std::string("none listed") : join(failed, ", ")) + ")");
            }
        }
    if (jobs.isArr())
        for (const auto& j : jobs.items())
            for (const Value list_s = j.get("steps", Value::array()); const auto& s : list_s.items())
                if (py::eq(s.get("name"), Value::string(kCiTestStep))) testSteps.push_back(s);
    if (testSteps.empty()) {
        findings.push_back(std::string("ci: step '") + kCiTestStep + "' not found");
    } else if (std::any_of(testSteps.begin(), testSteps.end(),
                           [](const Value& s) { return !py::eq(s.get("conclusion"), Value::string("success")); })) {
        findings.push_back(std::string("ci: step '") + kCiTestStep + "' " + strOf(testSteps[0].get("conclusion")));
    }
}

std::string stripGhPrefixes(const std::string& text) {
    std::string out;
    std::size_t start = 0;
    while (start <= text.size()) {
        auto end = text.find('\n', start);
        const bool last = end == std::string::npos;
        if (last) end = text.size();
        std::string line = text.substr(start, end - start);
        std::smatch m;
        if (std::regex_search(line, m, kGhLogPrefix, std::regex_constants::match_continuous)) line = line.substr(m.length(0));
        out += line;
        if (!last) out += '\n';
        start = end + 1;
        if (last) break;
    }
    return out;
}

struct VerifyInput {
    std::optional<fs::path> list;
    std::optional<Value> ci;
    std::optional<fs::path> ciLog;
};

Value strList(const std::vector<std::string>& v) {
    Value a = Value::array();
    for (const auto& s : v) a.push(Value::string(s));
    return a;
}

Value verify(const fs::path& root, const fs::path& mpath, const VerifyInput& in, const std::set<std::string>& known) {
    std::vector<std::string> findings, flaky;
    const ManifestResult mr = checkManifest(root, mpath, known, findings, &flaky);
    const Value m = mr.manifest ? *mr.manifest : Value::object();
    const Value revv = m.isObj() ? m.get("source_revision", Value::string("")) : Value::string("");
    const std::string rev = strOf(revv);
    Value report = Value::object();
    report.set("schema", Value::string("midigenesis.gate-evidence"));
    report.set("version", Value::integer(1));
    report.set("manifest", Value::string(utf8(mpath)));
    report.set("feature", m.isObj() ? m.get("feature") : Value());
    report.set("run_id", m.isObj() ? m.get("run_id") : Value());
    report.set("source_revision", revv);
    Value steps = Value::array();
    if (m.isObj() && m.get("steps", Value::array()).isArr())
        for (const Value list_s = m.get("steps", Value::array()); const auto& s : list_s.items()) {
            Value o = Value::object();
            for (const char* k : {"name", "command", "exit_code", "log", "log_sha256"}) o.set(k, s.get(k));
            steps.push(o);
        }
    report.set("steps", steps);
    Value tests = Value::object();
    for (const auto& [k, v] : mr.tests) tests.set(k, Value::integer(static_cast<long long>(v.size())));
    report.set("tests", tests);
    report.set("known_flaky", strList(flaky));
    ListFile lists;
    if (in.list) {
        const auto text = readTextFile(*in.list, false);
        if (!text) throw std::runtime_error(osErrorText(*in.list));
        lists = parseList(*text);
        Value cl = Value::object();
        cl.set("file", Value::string(utf8(*in.list)));
        cl.set("sha256", Value::string(u::fileSha256(*in.list).value_or("")));
        cl.set("revision", lists.rev ? Value::string(*lists.rev) : Value());
        Value presets = Value::object();
        for (const auto& [k, v] : lists.lists) presets.set(k, Value::integer(static_cast<long long>(v.size())));
        cl.set("presets", presets);
        report.set("ctest_list", cl);
        if (!lists.rev || *lists.rev != rev) {
            findings.push_back("ctest -N list was made at " + (lists.rev ? *lists.rev : std::string("None")) +
                               ", not at the gated commit " + rev);
        } else {
            const Steps st = stepsOf(m);
            bool badFamily = false;
            const bool ninja = presetFamily(m, badFamily) == kNinjaFamily;
            for (const auto& [step, ran] : mr.tests) {
                const Value* s = st.find(step);
                // MG-1202: a Ninja-family step is matched with the list of the VS preset of the same name.
                const std::string cmd = s ? (ninja ? vsPresetNames(strOf(s->get("command"))) : strOf(s->get("command"))) : "None";
                const std::string* preset = nullptr;
                for (const auto& [p, names] : lists.lists)
                    if (cmd.find("--preset " + p) != std::string::npos) {
                        preset = &p;
                        break;
                    }
                if (!preset) {
                    findings.push_back(step + ": no ctest -N list for its preset (" + cmd + ")");
                    continue;
                }
                // MG-1201: a step run with an include pattern (`-R <rx>`, e.g. the gate's narrowed core-test-release
                // step) is compared with the preset's list narrowed by the same pattern.
                std::set<std::string> listed = *lists.find(*preset);
                if (const size_t at = cmd.find(" -R "); at != std::string::npos) {
                    const size_t b = at + 4, e = cmd.find(' ', b);
                    const std::string rx = cmd.substr(b, e == std::string::npos ? std::string::npos : e - b);
                    try {
                        const std::regex re(rx);
                        std::set<std::string> kept;
                        for (const auto& n : listed)
                            if (std::regex_search(n, re)) kept.insert(n);
                        listed = std::move(kept);
                    } catch (const std::regex_error&) {
                        findings.push_back(step + ": include pattern '" + rx + "' is not a valid regular expression");
                        continue;
                    }
                }
                compareLists(step + " vs ctest -N " + *preset, ran, listed, findings);
            }
        }
    } else {
        findings.push_back("no ctest -N list given: missing tests cannot be ruled out");
    }
    if (in.ci) {
        checkCi(*in.ci, rev, findings);
        const Value run = in.ci->get("run").truthy() ? in.ci->get("run") : Value::object();
        Value ci = Value::object();
        ci.set("run_id", run.get("databaseId"));
        ci.set("head_sha", run.get("headSha"));
        ci.set("status", run.get("status"));
        ci.set("conclusion", run.get("conclusion"));
        ci.set("url", run.get("url"));
        Value jobs = Value::array();
        for (const Value list_j = run.get("jobs", Value::array()); const auto& j : list_j.items()) {
            Value o = Value::object();
            o.set("name", j.get("name"));
            o.set("conclusion", j.get("conclusion"));
            jobs.push(o);
        }
        ci.set("jobs", jobs);
        Value others = Value::array();
        for (const Value list_r = in.ci->get("runs", Value::array()); const auto& r : list_r.items())
            if (!py::eq(r.get("databaseId"), run.get("databaseId"))) others.push(r.get("databaseId"));
        ci.set("other_runs", others);
        if (in.ciLog) {
            auto text = readTextFile(*in.ciLog, true);
            if (!text) throw std::runtime_error(osErrorText(*in.ciLog));
            const std::string cleaned = stripGhPrefixes(*text);
            const auto ran = checkTestLog("ci test log", cleaned, findings, nullptr);
            if (auto* rel = lists.find("windows-msvc-release")) compareLists("ci test log vs ctest -N windows-msvc-release", ran, *rel, findings);
            ci.set("log_sha256", Value::string(u::fileSha256(*in.ciLog).value_or("")));
            ci.set("tests", Value::integer(static_cast<long long>(ran.size())));
        }
        report.set("ci", ci);
    } else {
        findings.push_back("hosted CI not checked");
    }
    report.set("findings", strList(findings));
    report.set("verdict", Value::string(findings.empty() ? "verified" : "refused"));
    return report;
}

// ---------------------------------------------------------------- arguments
struct Args {
    std::string mode;
    std::vector<std::string> manifests;
    long long latest = 1;
    std::optional<fs::path> known, list, ciJson, ciLog, out;
    std::string head;
    std::string error;
};
Args parseArgs(const std::vector<std::string>& a) {
    Args r;
    if (a.empty()) {
        r.error = "gate-evidence: a mode is required (manifests, verify, revisions, selftest)";
        return r;
    }
    r.mode = a[0];
    for (std::size_t i = 1; i < a.size(); ++i) {
        const std::string& k = a[i];
        const bool hasValue = i + 1 < a.size();
        if (!hasValue) {
            r.error = "gate-evidence: " + k + " needs a value";
            return r;
        }
        const std::string v = a[++i];
        if (k == "--manifest") r.manifests.push_back(v);
        else if (k == "--latest") r.latest = std::stoll(v);
        else if (k == "--known-commits") r.known = pathFromUtf8(v);
        else if (k == "--ctest-list") r.list = pathFromUtf8(v);
        else if (k == "--ci-json") r.ciJson = pathFromUtf8(v);
        else if (k == "--ci-log") r.ciLog = pathFromUtf8(v);
        else if (k == "--out") r.out = pathFromUtf8(v);
        else if (k == "--head") r.head = v;
        else {
            r.error = "gate-evidence: unknown argument " + k;
            return r;
        }
    }
    return r;
}

std::optional<std::set<std::string>> readKnown(const std::optional<fs::path>& p) {
    if (!p) return std::nullopt;
    const auto t = py::readText(*p);
    if (!t) return std::nullopt;
    std::set<std::string> out;
    for (const auto& ln : splitLines(*t)) {
        const std::string s = trim(ln);
        if (!s.empty()) out.insert(s);
    }
    return out;
}

fs::path joinRoot(const fs::path& root, const std::string& p) {
    const fs::path q = pathFromUtf8(p);
    return q.is_absolute() ? q : root / q;
}

std::string posix(const std::string& p) { return utf8(pathFromUtf8(p)); }

int cmdManifests(const fs::path& root, const Args& a, const std::set<std::string>& known) {
    std::vector<std::string> paths = a.manifests;
    std::size_t absent = 0;
    if (paths.empty()) {
        std::string err;
        bool ok = false;
        paths = latestManifests(root, a.latest, err, ok, &absent);
        if (!ok) {
            std::cout << "ERROR ledger unreadable (" << err << ")\n";
            return kExitError;
        }
        if (paths.empty() && absent) {
            // Owner 2026-12-05: gate evidence is local only (not in git); a fresh clone or CI has none to verify.
            std::cout << "info: local evidence not available for " << absent
                      << " recorded check(s); nothing to verify in this checkout\n"
                      << "gate_evidence_check manifests: OK (0 manifest(s))\n";
            return kExitOk;
        }
    }
    if (paths.empty()) {
        std::cout << "REFUSED no recorded gate manifest found\n";
        return kExitDefects;
    }
    std::vector<std::string> findings, flaky;
    for (const auto& p : paths) {
        const ManifestResult r = checkManifest(root, joinRoot(root, p), known, findings, &flaky);
        if (r.manifest && r.manifest->truthy()) {
            auto tests = r.tests;
            std::sort(tests.begin(), tests.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
            std::vector<std::string> counts;
            for (const auto& [k, v] : tests) counts.push_back(k + " " + std::to_string(v.size()));
            const Value& m = *r.manifest;
            std::cout << "manifest " << posix(p) << ": " << strOf(m.get("feature")) << " " << strOf(m.get("run_id")) << " at "
                      << strOf(m.get("source_revision")) << " (" << join(counts, ", ") << ")\n";
        }
    }
    for (const auto& f : flaky) std::cout << "FLAKY " << f << " (passed only on the --repeat until-pass:2 retry; needs a follow-up fix)\n";
    for (const auto& f : findings) std::cout << "REFUSED " << f << "\n";
    if (!findings.empty()) return kExitDefects;
    std::cout << "gate_evidence_check manifests: OK (" << paths.size() << " manifest(s))\n";
    return kExitOk;
}

int cmdRevisions(const fs::path& root, const Args& a) {
    std::vector<std::string> paths = a.manifests;
    if (paths.empty()) {
        std::string err;
        bool ok = false;
        paths = latestManifests(root, a.latest, err, ok);
        if (!ok) return kExitOk;  // the real mode reports the unreadable ledger
    }
    for (const auto& p : paths) {
        std::string err;
        const auto m = readJsonFile(joinRoot(root, p), err);
        if (!m || !m->isObj()) continue;
        const std::string rev = strOf(m->get("source_revision", Value::string("")));
        if (std::regex_match(rev, kShaRe)) std::cout << "revision " << rev << "\n";
    }
    return kExitOk;
}

int cmdVerify(const fs::path& root, const Args& a, const std::set<std::string>& known) {
    if (a.manifests.size() != 1) {
        std::cout << "gate-evidence verify: exactly one --manifest is required\n";
        return kExitError;
    }
    const fs::path mpath = joinRoot(root, a.manifests[0]);
    Value report;
    try {
        VerifyInput in{a.list, std::nullopt, a.ciLog};
        if (a.ciJson) {
            std::string err;
            auto ci = readJsonFile(*a.ciJson, err);
            if (!ci) throw std::runtime_error(err);
            in.ci = std::move(*ci);
        }
        report = verify(root, mpath, in, known);
    } catch (const std::exception& e) {
        std::cout << "ERROR " << e.what() << "\n";
        return kExitError;
    }
    if (a.out) py::writeText(*a.out, py::dumps(report, 2) + "\n");
    std::cout << strOf(report["feature"]) << " " << strOf(report["run_id"]) << " at " << strOf(report["source_revision"])
              << ": tests " << py::str(report["tests"]) << "\n";
    for (const auto& f : report["known_flaky"].items())
        std::cout << "FLAKY " << f.str() << " (passed only on the --repeat until-pass:2 retry; needs a follow-up fix)\n";
    for (const auto& f : report["findings"].items()) std::cout << "REFUSED " << f.str() << "\n";
    if (report["findings"].size()) return kExitDefects;
    std::cout << "gate_evidence_check verify: OK\n";
    return kExitOk;
}

// ---------------------------------------------------------------- planted fixtures (the script's _fixture)
std::string fixtureLog(const std::vector<std::string>& names, long long summaryTotal = -1, const std::string& extra = "") {
    const long long total = summaryTotal < 0 ? static_cast<long long>(names.size()) : summaryTotal;
    std::string out = "Test project C:/x/build\n";
    for (std::size_t i = 0; i < names.size(); ++i)
        out += std::to_string(i + 1) + "/" + std::to_string(total) + " Test #" + std::to_string(i + 1) + ": " + names[i] +
               " .......... " + "  Passed    0.01 sec\n";
    out += extra + "\n";
    out += "100% tests passed out of " + std::to_string(total) + "\n";
    return out;
}

std::string retryLog(const std::vector<std::string>& names, const std::string& second, const std::string& summaryIn = "") {
    const std::size_t total = names.size();
    const std::string t = std::to_string(total);
    std::string out = "Test project C:/x/build\n";
    for (std::size_t i = 1; i <= total; ++i) {
        const std::string n = names[i - 1], s = std::to_string(i);
        if (i == 2) {
            out += s + "/" + t + " Test #" + s + ": " + n + " ..........***Failed    0.03 sec\n";
            out += "    Start " + s + ": " + n + "\n";
            out += "    Test #" + s + ": " + n + " .........." + (second == "Passed" ? "   " : "***") + second + "    0.03 sec\n";
        } else {
            out += s + "/" + t + " Test #" + s + ": " + n + " ..........   Passed    0.01 sec\n";
        }
    }
    std::string summary = summaryIn;
    if (summary.empty())
        summary = second == "Passed" ? "100% tests passed, 0 tests failed out of " + t
                                     : std::to_string(100 * (total - 1) / total) + "% tests passed, 1 tests failed out of " + t +
                                           "\nThe following tests FAILED:\n  2 - " + names[1] + " (" + second + ")";
    out += summary + "\n";
    return out;
}

struct Fixture {
    std::string runId = "20990101T000000Z";
    std::string scriptSha = std::string(64, 'c');  // MG-1285
    std::vector<std::pair<std::string, std::string>> files;  // step -> log body, in order
    std::map<std::string, std::string> cmds;
    std::string rev, listRev;
    std::string family;  // MG-1202: "preset_family" of the manifest, "" for no key
    bool dirty = false;
    std::set<std::string> drop, tamper;
    std::map<std::string, int> exit;
    std::set<std::string> listRel{"a.one", "b.two", "c.three"}, listCore{"core.one", "core.two"};
    std::set<std::string> listProduct;  // written as a [windows-msvc-product] list when not empty (fast-gate fixtures)
    Value ci;
    void setFile(const std::string& k, const std::string& v) {
        for (auto& [n, b] : files)
            if (n == k) b = v;
    }
};

Fixture baseFixture(const std::string& rev) {
    Fixture f;
    const std::vector<std::string> rel = {"a.one", "b.two", "c.three"}, core = {"core.one", "core.two"};
    f.files = {{"configure", "ok\n"},           {"build-debug", "ok\n"},        {"build-release", "ok\n"},
               {"test-release", fixtureLog(rel)}, {"core-configure", "ok\n"},     {"core-build-release", "ok\n"},
               {"core-test-release", fixtureLog(core)}};
    f.cmds = {{"configure", "cmake --preset windows-msvc"},
              {"build-debug", "cmake --build --preset windows-msvc-debug -j 24"},
              {"build-release", "cmake --build --preset windows-msvc-release -j 24"},
              {"test-release", "ctest --preset windows-msvc-release --repeat until-pass:2"},
              {"core-configure", "cmake --preset windows-msvc-core"},
              {"core-build-release", "cmake --build --preset windows-msvc-core-release -j 24"},
              {"core-test-release", "ctest --preset windows-msvc-core-release --repeat until-pass:2"}};
    f.rev = f.listRev = rev;
    std::string err;
    f.ci = *py::loads(R"J({"run": {"databaseId": 1, "headSha": ")J" + rev +
                          R"J(", "status": "completed", "conclusion": "success", "workflowName": "windows-ci",
                          "url": "https://example.invalid/run/1",
                          "jobs": [{"name": "build-debug", "conclusion": "success", "steps": []},
                                   {"name": "build-test", "conclusion": "success",
                                    "steps": [{"name": "Test Release (headless)", "conclusion": "success"}]}]}, "runs": []})J",
                      &err);
    return f;
}

struct Built {
    fs::path root, man, list;
    Value ci;
};
Built buildFixture(const fs::path& root, const Fixture& f) {
    const fs::path ev = root / ".autonomy" / "evidence" / "MG-999" / "20990101T000000Z";
    std::error_code ec;
    fs::create_directories(ev, ec);
    Value steps = Value::array();
    for (const auto& [name, body] : f.files) {
        if (f.drop.count(name)) continue;
        const fs::path p = ev / (name + ".log");
        py::writeText(p, body);
        const std::string h = u::fileSha256(p).value_or("");
        if (f.tamper.count(name)) py::writeText(p, body + "edited\n");
        Value s = Value::object();
        s.set("name", Value::string(name));
        s.set("command", Value::string(f.cmds.at(name)));
        s.set("exit_code", Value::integer(f.exit.count(name) ? f.exit.at(name) : 0));
        s.set("log", Value::string(".autonomy/evidence/MG-999/20990101T000000Z/" + name + ".log"));
        s.set("log_sha256", Value::string(h));
        steps.push(s);
    }
    Value m = Value::object();
    m.set("feature", Value::string("MG-999"));
    m.set("run_id", Value::string(f.runId));
    m.set("source_revision", Value::string(f.rev));
    m.set("worktree_dirty", Value::boolean(f.dirty));
    m.set("kind", Value::string("native-windows"));
    if (!f.family.empty()) m.set("preset_family", Value::string(f.family));
    m.set("steps", steps);
    if (!f.scriptSha.empty()) {
        Value build = Value::object();
        build.set("gate_script_sha256", Value::string(f.scriptSha));
        m.set("build", build);
    }
    py::writeText(ev / "manifest.json", py::dumps(m));
    std::string lst = "revision: " + f.listRev + "\n[windows-msvc-release]\n";
    for (const auto& n : f.listRel) lst += n + "\n";
    lst += "[windows-msvc-core-release]\n";
    for (const auto& n : f.listCore) lst += n + "\n";
    if (!f.listProduct.empty()) {
        lst += "[windows-msvc-product]\n";
        for (const auto& n : f.listProduct) lst += n + "\n";
    }
    py::writeText(root / "list.txt", lst);
    return {root, ev / "manifest.json", root / "list.txt", f.ci};
}

using Mutation = std::function<void(Fixture&)>;

// Fail fast (2026-12-20): turns the base fixture into a fast-gate run with the early step, configure, build-release,
// test-governance (governance.* of the product suite) and test-product, against a [windows-msvc-product] list.
void fastGateFixture(Fixture& c) {
    const std::vector<std::string> gov = {"governance.one", "governance.two"}, all = {"a.one", "governance.one", "governance.two"};
    c.files = {{"configure", "ok\n"},
               {"build-release", "ok\n"},
               {"test-governance", fixtureLog(gov)},
               {"test-product", fixtureLog(all)}};
    c.cmds["test-governance"] = "ctest --preset windows-msvc-product --repeat until-pass:2 -j 24 -R ^governance\\.";
    c.cmds["test-product"] = "ctest --preset windows-msvc-product --repeat until-pass:2 -j 24";
    c.listProduct = {all.begin(), all.end()};
}
std::vector<std::pair<std::string, Mutation>> plantedCases() {
    const std::vector<std::string> rel = {"a.one", "b.two", "c.three"}, core = {"core.one", "core.two"};
    return {
        {"dirty worktree", [](Fixture& c) { c.dirty = true; }},
        {"short commit", [](Fixture& c) { c.rev = c.rev.substr(0, 12); c.listRev = c.rev; }},
        {"unknown commit", [](Fixture& c) { c.rev = std::string(40, '0'); c.listRev = c.rev; }},
        {"step exit code", [](Fixture& c) { c.exit["build-release"] = 1; }},
        {"log hash mismatch", [](Fixture& c) { c.tamper.insert("test-release"); }},
        {"missing core step", [](Fixture& c) { c.drop.insert("core-test-release"); }},
        // Owner decision 96 (review L2): a fast-gate run whose test-product step was narrowed by -R.
        {"fast gate narrowed", [](Fixture& c) {
             for (auto& [n, b] : c.files)
                 if (n == "test-release") n = "test-product";
             c.cmds["test-product"] = "ctest --preset windows-msvc-product --repeat until-pass:2 -j 24 -R ^a\\.";
             c.drop.insert("core-configure");
             c.drop.insert("core-build-release");
             c.drop.insert("core-test-release");
         }},
        // Fail fast (2026-12-20): the fast gate's test-governance step is compared with the product list narrowed by its
        // -R pattern; a governance test missing from its log is refused.
        {"fast gate governance step incomplete", [](Fixture& c) {
             fastGateFixture(c);
             c.listProduct.insert("governance.three");
         }},
        {"missing release tests", [](Fixture& c) { c.drop.insert("test-release"); }},
        {"missing configure", [](Fixture& c) { c.drop.insert("configure"); }},
        {"core build not core preset", [](Fixture& c) { c.cmds["core-build-release"] = "cmake --build --preset windows-msvc-release"; }},
        {"test not in log (missing)", [](Fixture& c) { c.listRel.insert("d.four"); }},
        {"extra test in log", [](Fixture& c) { c.listRel.erase("c.three"); }},
        {"list of other revision", [](Fixture& c) { c.listRev = std::string(40, 'f'); }},
        {"summary count mismatch", [rel](Fixture& c) { c.setFile("test-release", fixtureLog(rel, 4)); }},
        {"allowed host-skip name failed", [](Fixture& c) {
             const std::vector<std::string> names = {"a.one", "b.two", "export.musicxml_xsd"};
             c.listRel = {names.begin(), names.end()};
             std::string log = fixtureLog(names);
             const std::string from = "export.musicxml_xsd ..........   Passed    0.01 sec";
             log.replace(log.find(from), from.size(), "export.musicxml_xsd ....***Failed   0.01 sec");
             c.setFile("test-release", log);
         }},
        {"skipped test", [rel](Fixture& c) { c.setFile("test-release", fixtureLog(rel, -1, "  4/4 Test #4: e.five ....***Skipped   0.01 sec")); }},
        {"not run test", [core](Fixture& c) {
             c.setFile("core-test-release", fixtureLog(core, -1, "The following tests did not run:\n\t  3 - core.three (Not Run)"));
         }},
        {"disabled test", [rel](Fixture& c) {
             c.setFile("test-release", fixtureLog(rel, -1, "  4/4 Test #4: d.four ......***Not Run (Disabled)   0.00 sec"));
         }},
        {"failed summary", [rel](Fixture& c) {
             std::string log = fixtureLog(rel);
             const std::string from = "100% tests passed";
             log.replace(log.find(from), from.size(), "66% tests passed, 1 tests failed");
             c.setFile("test-release", log);
         }},
        {"failed twice (retry failed)", [rel](Fixture& c) { c.setFile("test-release", retryLog(rel, "Failed")); }},
        {"failed twice, summary hidden", [rel](Fixture& c) { c.setFile("test-release", retryLog(rel, "Failed", "100% tests passed out of 3")); }},
        {"retry timed out", [core](Fixture& c) { c.setFile("core-test-release", retryLog(core, "Timeout")); }},
        // MG-1202: a manifest naming the Ninja family must have run the Ninja presets; other families are refused.
        {"ninja family, VS commands", [](Fixture& c) { c.family = "windows-msvc-ninja"; }},
        {"unknown preset family", [](Fixture& c) { c.family = "linux-gcc"; }},
        // MG-1285: a new run names the gate script that ran; a malformed hash is refused at any date.
        {"new run without the gate script hash", [](Fixture& c) { c.scriptSha.clear(); }},
        {"malformed gate script hash", [](Fixture& c) {
             c.runId = "20261201T000000Z";
             c.scriptSha = std::string(64, 'A');
         }},
        {"ci failure", [](Fixture& c) { c.ci["run"].set("conclusion", Value::string("failure")); }},
        {"ci other commit", [](Fixture& c) { c.ci["run"].set("headSha", Value::string(std::string(40, 'e'))); }},
        {"ci in progress", [](Fixture& c) { c.ci["run"].set("status", Value::string("in_progress")); }},
        {"ci job failed", [](Fixture& c) { c.ci["run"]["jobs"].at(0).set("conclusion", Value::string("failure")); }},
        {"ci test step missing", [](Fixture& c) { c.ci["run"]["jobs"].at(1).set("steps", Value::array()); }},
        {"ci no run", [](Fixture& c) { c.ci.set("run", Value()); }},
    };
}

Value runFixture(const std::string& head, const Mutation& mut, bool withList, bool withCi) {
    TempTree t("gate_evidence");
    Fixture f = baseFixture(head);
    if (mut) mut(f);
    const Built b = buildFixture(t.root(), f);
    VerifyInput in;
    if (withList) in.list = b.list;
    if (withCi) in.ci = b.ci;
    return verify(b.root, b.man, in, std::set<std::string>{head});
}

// The script's self-test: (failures, cases); prints one line per undetected defect.
int plantedSelfTest(const std::string& head, std::ostream& os, int& caseCount) {
    int failures = 0;
    const Value clean = runFixture(head, nullptr, true, true);
    if (clean["findings"].size()) {
        std::vector<std::string> f;
        for (const auto& x : clean["findings"].items()) f.push_back(x.str());
        os << "self-test: clean fixture refused: " << join(f, "; ") << "\n";
        caseCount = 0;
        return -1;
    }
    const auto cases = plantedCases();
    caseCount = static_cast<int>(cases.size());
    for (const auto& [name, mut] : cases) {
        const Value rep = runFixture(head, mut, true, true);
        if (!rep["findings"].size()) {
            os << "self-test: defect '" << name << "' not detected\n";
            ++failures;
        }
    }
    const std::vector<std::string> rel = {"a.one", "b.two", "c.three"};
    const Value flaky = runFixture(head, [rel](Fixture& c) { c.setFile("test-release", retryLog(rel, "Passed")); }, true, true);
    const auto& kf = flaky["known_flaky"];
    if (flaky["findings"].size() || kf.size() != 1 || !py::endsWith(kf.at(0).str(), ": b.two")) {
        os << "self-test: flaky pass not accepted and listed: findings " << py::repr(flaky["findings"]) << ", flaky "
           << py::repr(kf) << "\n";
        ++failures;
    }
    // a reasoned host skip of an allowed test is accepted (and still not counted as passed anywhere else)
    const Value hostSkip = runFixture(head, [](Fixture& c) {
        const std::vector<std::string> names = {"a.one", "b.two", "export.musicxml_xsd"};
        c.listRel = {names.begin(), names.end()};
        std::string log = fixtureLog(names, -1, "The following tests did not run:\n\t  3 - export.musicxml_xsd (Skipped)");
        const std::string from = "export.musicxml_xsd ..........   Passed    0.01 sec";
        log.replace(log.find(from), from.size(), "export.musicxml_xsd ....***Skipped   0.01 sec");
        c.setFile("test-release", log);
    }, true, true);
    if (hostSkip["findings"].size()) {
        os << "self-test: allowed host skip refused: " << py::repr(hostSkip["findings"]) << "\n";
        ++failures;
    }
    // MG-1201: the gate's narrowed core step (-R core filter) is compared with the core list narrowed the same way.
    const Value narrowed = runFixture(head, [](Fixture& c) {
        c.listCore.insert("cli.dup");
        c.cmds["core-test-release"] =
            "ctest --preset windows-msvc-core-release --repeat until-pass:2 -j 24 -R ^(core|unit|regression|policy|perf)\\.";
    }, true, true);
    if (narrowed["findings"].size()) {
        os << "self-test: narrowed core step refused: " << py::repr(narrowed["findings"]) << "\n";
        ++failures;
    }
    const Value narrowedMissing = runFixture(head, [](Fixture& c) {
        c.listCore.insert("core.three");
        c.cmds["core-test-release"] =
            "ctest --preset windows-msvc-core-release --repeat until-pass:2 -j 24 -R ^(core|unit|regression|policy|perf)\\.";
    }, true, true);
    if (!narrowedMissing["findings"].size()) {
        os << "self-test: narrowed core step missing core.three not detected\n";
        ++failures;
    }
    // MG-1202: a Ninja-family gate (Ninja step commands under msvc_env) is accepted and matched with the VS lists.
    const Value ninja = runFixture(head, [](Fixture& c) {
        c.family = "windows-msvc-ninja";
        for (auto& [step, cmd] : c.cmds) cmd = "cmake -P cmake/msvc_env.cmake -- " + ninjaPreset(cmd);
    }, true, true);
    if (ninja["findings"].size()) {
        os << "self-test: Ninja-family gate refused: " << py::repr(ninja["findings"]) << "\n";
        ++failures;
    }
    // Fail fast (2026-12-20): a fast-gate run with the early test-governance step is accepted.
    const Value fast = runFixture(head, fastGateFixture, true, true);
    if (fast["findings"].size()) {
        os << "self-test: fast gate with test-governance refused: " << py::repr(fast["findings"]) << "\n";
        ++failures;
    }
    // MG-1285: a run from before the rule keeps its verdict without the hash.
    const Value early = runFixture(head, [](Fixture& c) {
        c.runId = "20261223T235959Z";
        c.scriptSha.clear();
    }, true, true);
    if (early["findings"].size()) {
        os << "self-test: earlier run without the gate script hash refused: " << py::repr(early["findings"]) << "\n";
        ++failures;
    }
    const Value bare = runFixture(head, nullptr, false, false);
    if (bare["verdict"].str() != "refused") {
        os << "self-test: verification without a ctest -N list or CI passed\n";
        ++failures;
    }
    return failures;
}

int cmdSelftest(const Args& a) {
    if (!std::regex_match(a.head, kShaRe)) {
        std::cout << "ERROR git unavailable\n";
        return kExitError;
    }
    int caseCount = 0;
    const int failures = plantedSelfTest(a.head, std::cout, caseCount);
    if (failures < 0) return kExitDefects;
    if (failures) {
        std::cout << "gate_evidence_check self-test: " << failures << " undetected\n";
        return kExitDefects;
    }
    std::cout << "gate_evidence_check self-test: OK (" << caseCount + 1 << " planted defects detected, 1 flaky pass accepted)\n";
    return kExitOk;
}

int run(const Context& ctx) {
    const Args a = parseArgs(ctx.args);
    if (!a.error.empty()) {
        std::cout << a.error << "\n";
        return kExitError;
    }
    if (a.mode == "selftest") return cmdSelftest(a);
    if (a.mode == "revisions") return cmdRevisions(ctx.root, a);
    if (a.mode != "manifests" && a.mode != "verify") {
        std::cout << "gate-evidence: unknown mode " << a.mode << " (manifests, verify, revisions, selftest)\n";
        return kExitError;
    }
    const auto known = readKnown(a.known);
    if (!known) {
        std::cout << "ERROR --known-commits FILE is required and must be readable (run through cmake/GateEvidence.cmake)\n";
        return kExitError;
    }
    return a.mode == "manifests" ? cmdManifests(ctx.root, a, *known) : cmdVerify(ctx.root, a, *known);
}

// ---------------------------------------------------------------- framework self-test
void selfTest(Cases& c, const Context&) {
    const std::string head(40, 'a');
    std::ostringstream sink;
    int count = 0;
    const int failures = plantedSelfTest(head, sink, count);
    c.expect("planted-table", failures == 0 && count == 33, "planted table: " + sink.str());
    // Each planted case refuses with the expected reason text.
    const std::vector<std::pair<std::string, std::string>> needles = {
        {"dirty worktree", "worktree_dirty is True (must be false)"},
        {"short commit", "is not an exact 40-hex commit"},
        {"unknown commit", "is not in this repository's history"},
        {"step exit code", "step build-release exit code 1"},
        {"log hash mismatch", "step test-release log SHA-256 differs from the manifest"},
        {"missing core step", "required step core-test missing (one of core-test, core-test-release)"},
        {"fast gate narrowed", "step test-product was narrowed"},
        {"fast gate governance step incomplete",
         "test-governance vs ctest -N windows-msvc-product: 1 listed test(s) missing from the log: governance.three"},
        {"core build not core preset", "step core-build did not run '--preset windows-msvc-core-'"},
        {"test not in log (missing)", "1 listed test(s) missing from the log: d.four"},
        {"extra test in log", "1 test(s) in the log but not in ctest -N: c.three"},
        {"list of other revision", "ctest -N list was made at ffff"},
        {"summary count mismatch", "3 distinct test result lines, summary says 4"},
        {"failed twice, summary hidden", "not passed: b.two"},
        {"ci no run", "ci: no windows-ci run for commit"},
        {"ci test step missing", "ci: step 'Test Release (headless)' not found"},
        {"ninja family, VS commands", "step configure did not run 'cmake --preset windows-msvc-ninja'"},
        {"new run without the gate script hash", "build.gate_script_sha256 is missing (required for runs from 20261224T000000Z)"},
        {"malformed gate script hash", "build.gate_script_sha256 is not a lower-case SHA-256"},
        {"unknown preset family", "unsupported preset_family 'linux-gcc' (windows-msvc-ninja or no key)"},
    };
    for (const auto& [name, mut] : plantedCases())
        for (const auto& [n, needle] : needles)
            if (n == name) {
                const Value rep = runFixture(head, mut, true, true);
                const bool hit = std::any_of(rep["findings"].items().begin(), rep["findings"].items().end(),
                                             [&](const Value& f) { return f.str().find(needle) != std::string::npos; });
                c.expect("reason/" + name, hit, "missing finding: " + needle);
            }
    // manifests mode on a planted ledger: a passing record points at the clean fixture.
    {
        TempTree t("gate_evidence_ledger");
        const Built b = buildFixture(t.root(), baseFixture(head));
        t.write(".autonomy/ledger.json",
                R"({"features": [{"id": "MG-999", "state": "pass", "checks": [{"run_id": "20990101T000000Z", "log": ".autonomy/evidence/MG-999/20990101T000000Z/test-release.log"}]},
                                 {"id": "MG-998", "state": "pending", "checks": [{"run_id": "20990102T000000Z", "log": ".autonomy/evidence/MG-998/x/test-release.log"}]}]})");
        t.write("known.txt", head + "\n");
        Context ctx;
        ctx.root = t.root();
        ctx.args = {"manifests", "--known-commits", utf8(t.root() / "known.txt")};
        const Outcome o = runCaptured(&run, ctx);
        c.expect("manifests/latest-ok", o.exit == 0 && o.contains("gate_evidence_check manifests: OK (1 manifest(s))") &&
                                            o.contains("manifest .autonomy/evidence/MG-999/20990101T000000Z/manifest.json: MG-999"),
                 "latest manifest not verified");
        t.write("known.txt", std::string(40, 'b') + "\n");
        const Outcome o2 = runCaptured(&run, ctx);
        c.expect("manifests/unknown-commit", o2.exit == 1 && o2.contains("is not in this repository's history"), "unknown commit passed");
        ctx.args = {"revisions"};
        const Outcome o3 = runCaptured(&run, ctx);
        c.expect("revisions", o3.exit == 0 && o3.contains("revision " + head), "revisions mode did not print the commit");
        t.write(".autonomy/ledger.json", "{not json");
        ctx.args = {"manifests", "--known-commits", utf8(t.root() / "known.txt")};
        const Outcome o4 = runCaptured(&run, ctx);
        c.expect("manifests/unreadable-ledger", o4.exit == 2 && o4.contains("ERROR ledger unreadable ("), "unreadable ledger not exit 2");
        ctx.args = {"manifests"};
        c.expect("manifests/no-known-commits", runCaptured(&run, ctx).exit == 2, "missing --known-commits not exit 2");
        // Owner 2026-12-05: a recorded pass whose run folder is absent locally (fresh clone, CI) is not a refusal.
        t.write(".autonomy/ledger.json",
                R"({"features": [{"id": "MG-997", "state": "pass", "checks": [{"run_id": "20990103T000000Z", "log": ".autonomy/evidence/MG-997/20990103T000000Z/test-release.log"}]}]})");
        ctx.args = {"manifests", "--known-commits", utf8(t.root() / "known.txt")};
        const Outcome o5 = runCaptured(&run, ctx);
        c.expect("manifests/absent-local-evidence", o5.exit == 0 && o5.contains("local evidence not available for 1") &&
                                                        o5.contains("gate_evidence_check manifests: OK (0 manifest(s))"),
                 "absent local evidence must pass with an info line");
        // A manifest with a BOM is read (utf-8-sig) like the script did.
        const auto text = py::readText(b.man).value_or("");
        py::writeText(b.man, "\xEF\xBB\xBF" + text);
        t.write(".autonomy/ledger.json",
                R"({"features": [{"id": "MG-999", "state": "pass", "checks": [{"run_id": "20990101T000000Z", "log": ".autonomy/evidence/MG-999/20990101T000000Z/test-release.log"}]}]})");
        t.write("known.txt", head + "\n");
        ctx.args = {"manifests", "--known-commits", utf8(t.root() / "known.txt")};
        c.expect("manifests/bom", runCaptured(&run, ctx).exit == 0, "BOM manifest refused");
    }
    // A counted failure whose message wraps over lines (PASS_REGULAR_EXPRESSION ending in a newline, its time on a later
    // line) is a counted result: passed on the until-pass rerun it is flaky and passed; failed twice it stays a failure.
    {
        const std::string wrappedLog = "Test project C:/x/build\n"
                                 "1/2 Test #1: a.one ..........   Passed    0.01 sec\n"
                                 "    Start 2: core.wrapped\n"
                                 "2/2 Test #2: core.wrapped ...........***Failed  Required regular expression not found. "
                                 "Regex=[wrapped_check: OK\n"
                                 "] 11.39 sec\n"
                                 "wrapped_check: 1 failure(s)\n"
                                 "    Start 2: core.wrapped\n";
        const LogResult pass = parseTestLog(wrappedLog + "    Test #2: core.wrapped ...........   Passed   11.49 sec\n" +
                                            "100% tests passed, 0 tests failed out of 2\n");
        const bool passOk = pass.results.size() == 2 && pass.results[1].first == "core.wrapped" &&
                            pass.results[1].second == "Passed" && pass.bad.empty() &&
                            pass.flaky == std::vector<std::string>{"core.wrapped"};
        c.expect("wrapped-counted-failure/rerun-passed", passOk, "wrapped counted failure not read as flaky and passed");
        const LogResult fail = parseTestLog(wrappedLog + "    Test #2: core.wrapped ...........***Failed   11.49 sec\n" +
                                            "50% tests passed, 1 tests failed out of 2\n");
        const bool failOk = fail.results.size() == 2 && fail.results[1].second == "Failed" && !fail.bad.empty() &&
                            fail.flaky.empty();
        c.expect("wrapped-counted-failure/failed-twice", failOk, "wrapped counted failure that failed twice not a failure");
    }
    // gh log prefixes are stripped before the CI log is read.
    c.expect("gh-prefix", stripGhPrefixes("job\tstep\t2026-12-01T10:00:00.1234567Z 1/1 Test #1: a ... Passed 0.1 sec\n") ==
                              "1/1 Test #1: a ... Passed 0.1 sec\n",
             "gh log prefix not stripped");
}

}  // namespace

MG_REPO_CHECK(gate_evidence, "gate-evidence",
              "recorded gate manifests, ctest -N lists and hosted CI evidence (was scripts/gate_evidence_check.py)", run,
              selfTest);

}  // namespace mg::repo_check
