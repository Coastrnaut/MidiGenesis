// quality-gate (CTest governance.quality_gate and governance.quality_gate_negative; MG-858; was
// scripts/quality_gate.py of MG-291 and its harness tests/scripts/test_quality_gate.py): the quality release gate.
// Aggregates the release-quality criteria a machine can check, lists the owner-blocked criteria as blocked (never
// passed) and states the release status.
//
//   mg_repo_check quality-gate run --junit FILE [--config C] [--revision R] [--probe-output F --probe-exit N]
//   mg_repo_check quality-gate check [--file PATH] [--config C] [--registered FILE | --registered-error TEXT]
//                                    [--probe-output F --probe-exit N]
//   mg_repo_check quality-gate scan
//   mg_repo_check quality-gate negative [--registered FILE] [--probe-output F --probe-exit N]
// plus the framework options --root DIR and --files LIST (git ls-files -z, cached only: the "tracked" list) and
// --commits FILE (raw `git log --format=%h%x00%B%x1e HEAD`). mg_repo_check starts no process: cmake/QualityGate.cmake
// writes the list, the commit log, the `ctest -N --show-only=json-v1` output, the probe output and runs ctest for `run`.
// Exit 0 ok, 1 violations, 2 tool error. No network; never reads the sealed holdout or opens the local key file. The
// forbidden terms and key prefixes exist here only as fragments joined at run time; output never contains them.
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>

#include "../helpers/py_json.h"
#include "../helpers/xml_lite.h"
#include "gate_text.h"
#include "repo_check.h"

namespace mg::repo_check {
namespace {

using py::Value;
namespace u = gatetext;

const char* kReport = "docs/lab/engineering/release/quality-gate.json";
const char* kSummary = "docs/lab/engineering/release/quality-gate.md";
const char* kSchema = "midigenesis.quality_gate";
const char* kReleaseStatus = "research preview";
const char* kClaim = "not permitted";
const char* kScanEvidenceT10 = "mg_repo_check quality-gate scan (tracked text files, commit messages)";
const char* kScanEvidenceT11 = "mg_repo_check quality-gate scan (key-shaped strings, credential file names)";

bool isSelfTest(const std::string& name) { return name.rfind("governance.quality_gate", 0) == 0; }

// ---- forbidden wording and secrets (fragments only; joined at run time) ----
const std::vector<u::WordPhrase>& terms() {
    static const std::vector<u::WordPhrase> t = {u::WordPhrase(std::string("pat") + "ent"),
                                                 u::WordPhrase(std::string("i") + "p" + " pol" + "icy")};
    return t;
}
const std::vector<u::WordPhrase>& attribution() {
    static const std::vector<u::WordPhrase> a = {u::WordPhrase(std::string("co-auth") + "ored-by"),
                                                 u::WordPhrase(std::string("generated with ") + "claude " + "code")};
    return a;
}
const std::string& keyPrefix() {
    static const std::string s = std::string("sk-") + "ant-";
    return s;
}
const std::string& armourHead() {
    static const std::string s = std::string("-----BEG") + "IN ";
    return s;
}
const std::string& armourTail() {
    static const std::string s = std::string("PRIV") + "ATE " + "KEY-----";
    return s;
}
const std::vector<std::string>& armourKinds() {
    static const std::vector<std::string> k = {"RSA ", "EC ", "DSA ", "OPENSSH ", "ENCRYPTED "};
    return k;
}
const std::string& accessPrefix() {
    static const std::string s = std::string("AK") + "IA";
    return s;
}
const std::string& keyFile() {
    static const std::string s = std::string("claude-") + "api.txt";
    return s;
}

bool keyShaped(std::string_view t) { return u::keyTokenSearch(t, keyPrefix()) || u::accessKeySearch(t, accessPrefix()); }
bool armour(std::string_view t) { return u::armourSearch(t, armourHead(), armourKinds(), armourTail()); }
bool anyKey(std::string_view t) { return u::keyTokenSearch(t, keyPrefix()) || armour(t) || u::accessKeySearch(t, accessPrefix()); }

bool endsWithCi(const std::string& lower, std::string_view suffix) {
    return lower.size() >= suffix.size() && lower.compare(lower.size() - suffix.size(), suffix.size(), suffix) == 0;
}
bool credentialName(const std::string& name) {
    const std::string l = asciiLower(name);
    return l == keyFile() || endsWithCi(l, ".keys.txt") || endsWithCi(l, "-api-keys.txt") || l == ".env" ||
           l.rfind(".env.", 0) == 0 || endsWithCi(l, ".pem") || endsWithCi(l, ".pfx") || endsWithCi(l, ".p12") ||
           l == "id_rsa" || l == "id_ed25519" || l == "id_ecdsa";
}

bool b64Line(const std::string& s) {
    if (s.size() < 40) return false;
    return std::all_of(s.begin(), s.end(), [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '+' || c == '/' || c == '=';
    });
}
bool fakeMarker(const std::string& line) {
    const std::string l = asciiLower(line);
    return l.find("fake") != std::string::npos || l.find("not-real") != std::string::npos;
}

// ---- file enumeration ----
const std::vector<std::string> kSkipDirs = {".git", "build", "out", "node_modules", "__pycache__"};

std::vector<std::string> walk(const fs::path& root) {
    std::vector<std::string> out;
    std::error_code ec;
    fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        const std::string name = utf8(it->path().filename());
        if (it->is_directory(ec)) {
            if (std::find(kSkipDirs.begin(), kSkipDirs.end(), name) != kSkipDirs.end()) it.disable_recursion_pending();
            continue;
        }
        out.push_back(relPosix(root, it->path()));
    }
    std::sort(out.begin(), out.end());
    return out;
}

// read_text of the script: None for files over 8 MiB or with a NUL in the first 8 KiB.
std::optional<std::string> readScanText(const fs::path& p) {
    std::error_code ec;
    const auto size = fs::file_size(p, ec);
    if (ec || size > 8ull * 1024 * 1024) return std::nullopt;
    auto data = u::readBytes(p);
    if (!data) return std::nullopt;
    if (data->substr(0, 8192).find('\0') != std::string::npos) return std::nullopt;
    return data;
}

struct ScanInput {
    fs::path root;
    std::optional<fs::path> files;
    std::optional<fs::path> commits;
};
struct FileScan {
    std::vector<std::string> files;
    bool git = false;
    std::vector<std::string> wording, secrets;
};

const FileScan& scanFiles(const ScanInput& in) {
    static std::map<std::string, FileScan> cache;
    const std::string key = utf8(in.root) + "\n" + (in.files ? utf8(*in.files) : std::string());
    if (auto it = cache.find(key); it != cache.end()) return it->second;
    FileScan s;
    if (in.files) {
        if (const auto t = u::readBytes(*in.files)) {
            s.files = u::splitList(*t);
            s.git = true;
        }
    }
    if (!s.git) s.files = walk(in.root);
    for (const auto& rel : s.files) {
        const auto slash = rel.find_last_of('/');
        const std::string name = slash == std::string::npos ? rel : rel.substr(slash + 1);
        const bool cred = credentialName(name);
        if (cred) s.secrets.push_back(rel + ": credential file name (not opened)");
        const bool wantWording = asciiLower(name) != keyFile();
        if (cred && !wantWording) continue;
        const auto text = readScanText(in.root / pathFromUtf8(rel));
        if (!text) continue;
        std::optional<std::vector<std::string>> lines;
        bool anyTerm = false;
        if (wantWording)
            for (const auto& t : terms()) anyTerm = anyTerm || t.search(*text);
        if (anyTerm) {
            lines = splitLines(*text);
            for (std::size_t i = 0; i < lines->size(); ++i)
                for (std::size_t k = 0; k < terms().size(); ++k)
                    if (terms()[k].search((*lines)[i]))
                        s.wording.push_back(rel + ":" + std::to_string(i + 1) + ": forbidden term #" + std::to_string(k + 1));
        }
        if (!cred && anyKey(*text)) {
            if (!lines) lines = splitLines(*text);
            const auto& L = *lines;
            for (std::size_t i = 0; i < L.size(); ++i) {
                if (fakeMarker(L[i])) continue;
                if (keyShaped(L[i])) s.secrets.push_back(rel + ":" + std::to_string(i + 1) + ": key-shaped string");
                else if (armour(L[i]) && i + 1 < L.size() && b64Line(py::strip(L[i + 1])))
                    s.secrets.push_back(rel + ":" + std::to_string(i + 1) + ": private key block");
            }
        }
    }
    return cache.emplace(key, std::move(s)).first->second;
}

std::optional<std::vector<std::pair<std::string, std::string>>> commitMessages(const ScanInput& in) {
    if (!in.commits) return std::nullopt;
    const auto raw = u::readBytes(*in.commits);
    if (!raw) return std::nullopt;
    std::vector<std::pair<std::string, std::string>> msgs;
    std::size_t start = 0;
    while (start <= raw->size()) {
        auto end = raw->find('\x1e', start);
        if (end == std::string::npos) end = raw->size();
        std::string rec = raw->substr(start, end - start);
        while (!rec.empty() && rec.front() == '\n') rec.erase(0, 1);
        while (!rec.empty() && rec.back() == '\n') rec.pop_back();
        const auto nul = rec.find('\0');
        if (nul != std::string::npos) msgs.emplace_back(rec.substr(0, nul), rec.substr(nul + 1));
        start = end + 1;
    }
    return msgs;
}

std::pair<std::vector<std::string>, std::string> scanWording(const ScanInput& in) {
    const FileScan& s = scanFiles(in);
    std::vector<std::string> hits = s.wording;
    const auto msgs = s.git ? commitMessages(in) : std::nullopt;
    if (msgs)
        for (const auto& [h, body] : *msgs) {
            for (std::size_t k = 0; k < terms().size(); ++k)
                if (terms()[k].search(body)) hits.push_back("commit " + h + ": forbidden term #" + std::to_string(k + 1));
            for (std::size_t k = 0; k < attribution().size(); ++k)
                if (attribution()[k].search(body)) hits.push_back("commit " + h + ": attribution line #" + std::to_string(k + 1));
        }
    const std::string scope = std::to_string(s.files.size()) + " " + (s.git ? "tracked" : "walked") + " files; " +
                              (msgs ? std::to_string(msgs->size()) + " commit messages" : std::string("commit messages not available"));
    return {hits, scope};
}

std::pair<std::vector<std::string>, std::string> scanSecrets(const ScanInput& in) {
    const FileScan& s = scanFiles(in);
    return {s.secrets, std::to_string(s.files.size()) + " " + (s.git ? "tracked" : "walked") + " files"};
}

// ---- tables ----
struct Auto {
    const char* id;
    const char* title;
    std::vector<std::string> tests;
};
const std::vector<Auto>& automatic() {
    static const std::vector<Auto> a = {
        {"T01", "All registered tests passed in one recorded run", {}},
        {"T02", "Catalog targets: >= 250 strategies, >= 100 metrics, 20 role profiles",
         {"catalog.integration", "core.metric_catalog_target", "core.quality_probe"}},
        {"T03", "Regression library unchanged or versioned; historical baselines reproduce",
         {"core.regression_library", "core.regression_selftest", "benchmark.round1_baseline", "core.metric_baseline"}},
        {"T04", "Performance within the default-gate ceilings", {"perf.selftest", "perf.ceiling"}},
        // MG-867: the research backlog check is retired (docs/lab/engineering/rounds/round6/retired-checks.md)
        // MG-5343: the research register, protocol and owner review tests are no longer registered (decision 96); the
        // active scope test is registered again (MG-138 amendment 001)
        {"T05", "Threat model, ledger, scope and architecture checks clean",
         {"governance.threat_model", "governance.ledger_validator", "governance.active_scope", "governance.architecture"}},
        {"T06", "Comparative benchmark and metric validity reports reproduce", {"benchmark.comparative_report", "metrics.validity_report"}},
        {"T07", "Exported MusicXML validates against the official schema", {"export.musicxml_xsd"}},
        {"T08", "MCP stdio server is interactive (modern, legacy and interactive sessions)",
         {"mcp.stdio_interactive", "mcp.stdio_modern", "mcp.stdio_legacy"}},
        {"T09", "Offline, Qt-free core and repository hygiene", {"core.standalone", "policy.repo_hygiene"}},
        {"T10", "No forbidden wording in tracked files or commit messages", {}},
        {"T11", "No tracked secrets or credential files", {"policy.repo_hygiene", "policy.secret_scan_negative"}},
    };
    return a;
}
const std::vector<std::pair<std::string, long long>> kTargets = {{"metrics", 100}, {"role_profiles", 20}};
const std::map<std::string, std::string>& notRequired() {
    static const std::map<std::string, std::string> m = {
        {"H1", "Owner decision 2026-11-30: no study with human participants will be run (not required)."},
        {"H2", "Owner decision 2026-11-30: no usability sessions with participants will be run (not required)."},
    };
    return m;
}
struct Owner {
    const char *id, *title, *waits, *ev, *unblock;
};
const std::vector<Owner>& owners() {
    static const std::vector<Owner> o = {
        {"H1", "Blinded listening study (preregistered, owner-run)",
         "consented ratings from the owner-run study in docs/lab/engineering/protocol/human-evidence.json (status complete)",
         "docs/lab/engineering/protocol/human-evidence.json",
         "owner runs the MG-285 study under preregistration v2 and records the ratings; then the owner reviews them"},
        {"H2", "Usability sessions (owner-run)", "owner-recorded results of at least 5 sessions x 5 tasks",
         "docs/lab/engineering/release/owner-evidence/usability.json",
         "owner runs the sessions on a clean install and records task outcomes without personal data"},
        {"O1", "Real-model runs (local LLM, Claude direct MGL, Claude tools, A4)",
         "owner consent, credentials, endpoint and budget; recorded runs with cost",
         "tests/regression/benchmarks/round2-comparative-tuning.json",
         "owner enables a provider and runs the blocked arms on the tuning set, then the holdout"},
        {"O2", "Sealed holdout final evaluation", "the one-time owner-run final evaluation report",
         "docs/lab/engineering/benchmarks/final-evaluation.json", "owner runs compare_tool final-evaluation once, after tuning is finished"},
        {"O3", "Clean-machine install", "owner-recorded install and first-run on a clean Windows machine",
         "docs/lab/engineering/release/owner-evidence/clean-install.json",
         "owner installs the package on a clean machine and records the result"},
        {"O4", "DAW imports", "owner-recorded imports of exported MIDI/MusicXML into named DAWs and notation programs",
         "docs/lab/engineering/release/owner-evidence/daw-imports.json",
         "owner imports the reference exports and records what opened correctly"},
    };
    return o;
}
const Value& minimumHumanEvidence() {
    static const Value v = *py::loads(
        R"MHE({"listening": {"protocol": "docs/lab/engineering/protocol/preregistration-v2.json (draft) on the frozen v1 outcomes and arms", "design": "blinded, loudness-matched, randomised order; anonymised stimulus codes; key opened once after all forms are locked", "raters": "at least 8 (target 12), consented", "pairs": "30 holdout prompt-seed pairs per comparison", "scales": "R1 coherence and R2 prompt fit, 7 levels (X1..X5 exploratory)", "decision": "a good-music claim needs A1 vs A0 on R1 rejected by the preregistered Holm-corrected Wilcoxon signed-rank test with a positive effect, Krippendorff alpha (interval) >= 0.667 on R1, and owner acceptance", "threshold_status": "0.667 is a project default, reversible by the owner; the rest is preregistered", "evidence_file": "docs/lab/engineering/protocol/human-evidence.json"}, "usability": {"sessions": "at least 5 owner-run sessions with distinct participants on a clean install", "tasks": ["generate from a prompt", "lock a track and regenerate", "edit and recompile MGL", "export MIDI", "export MusicXML"], "decision": "each task completed without help by at least 4 of 5 participants", "privacy": "recorded consent; no personal data in the repository", "threshold_status": "project default, reversible by the owner", "evidence_file": "docs/lab/engineering/release/owner-evidence/usability.json"}, "sources": ["S033", "S041", "S042", "S087"]})MHE");
    return v;
}

Value strList(const std::vector<std::string>& v) {
    Value a = Value::array();
    for (const auto& s : v) a.push(Value::string(s));
    return a;
}
std::string nativeStr(fs::path p) {
    p.make_preferred();
    const std::u8string u = p.u8string();
    return std::string(reinterpret_cast<const char*>(u.data()), u.size());
}
std::string join(const std::vector<std::string>& v, const std::string& sep) {
    std::string out;
    for (std::size_t i = 0; i < v.size(); ++i) out += (i ? sep : "") + v[i];
    return out;
}

// ---- test run ----
std::vector<std::string> registeredTests(const std::string& json) {
    std::string err;
    const auto d = py::loads(json, &err);
    if (!d) throw std::runtime_error(err);
    std::vector<std::string> out;
    for (const Value list_t = d->get("tests", Value::array()); const auto& t : list_t.items()) {
        const std::string n = t["name"].str();
        if (!isSelfTest(n)) out.push_back(n);
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<std::pair<std::string, std::string>> parseJunit(const std::string& text, std::string& err) {
    std::vector<std::pair<std::string, std::string>> results;
    const auto root = xml::parse(text, &err);
    if (!root) return {};
    xml::iter(*root, [&](const xml::Node& n) {
        if (n.tag != "testcase") return;
        const std::string name = n.getOr("name");
        if (name.empty() || isSelfTest(name)) return;
        const std::string status = asciiLower(n.getOr("status", "run"));
        bool failure = false, skipped = false;
        for (const auto& c : n.children) {
            failure = failure || c.tag == "failure" || c.tag == "error";
            skipped = skipped || c.tag == "skipped";
        }
        std::string r = "passed";
        if (failure || status == "fail") r = "failed";
        else if (skipped || status == "notrun" || status == "disabled") r = "not run";
        for (auto& [k, v] : results)
            if (k == name) {
                v = r;
                return;
            }
        results.emplace_back(name, r);
    });
    return results;
}

Value testRunRecord(const std::vector<std::pair<std::string, std::string>>& results, const std::string& config) {
    std::vector<std::string> tests, failed, notRun;
    for (const auto& [k, v] : results) {
        tests.push_back(k);
        if (v == "failed") failed.push_back(k);
        if (v == "not run") notRun.push_back(k);
    }
    std::sort(tests.begin(), tests.end());
    std::sort(failed.begin(), failed.end());
    std::sort(notRun.begin(), notRun.end());
    Value r = Value::object();
    r.set("config", Value::string(config));
    r.set("total", Value::integer(static_cast<long long>(tests.size())));
    r.set("passed", Value::integer(static_cast<long long>(tests.size() - failed.size() - notRun.size())));
    r.set("failed", strList(failed));
    r.set("not_run", strList(notRun));
    r.set("tests", strList(tests));
    return r;
}

// probe_counts from the driver's capture: None when the probe did not run or failed.
std::optional<Value> probeCounts(const std::optional<fs::path>& output, const std::string& exitCode) {
    if (!output || exitCode != "0") return std::nullopt;
    const auto text = py::readText(*output);
    if (!text) return std::nullopt;
    const auto lines = splitLines(py::strip(*text));
    if (lines.empty()) throw py::Error(py::ErrorKind::Index, "list index out of range");
    std::string err;
    const auto d = py::loads(lines[0], &err);
    if (!d) throw py::Error(py::ErrorKind::Value, err);
    Value p = Value::object();
    p.set("metrics", Value::integer((*d)["metrics"].integer()));
    p.set("role_profiles", Value::integer((*d)["role_profiles"].integer()));
    return p;
}

// ---- evaluation ----
std::vector<std::string> testsOutcome(const Value& run, const std::vector<std::string>& names) {
    std::map<std::string, std::string> status;  // repr(key) -> status
    for (const auto& t : run["tests"].items()) status[py::repr(t)] = "passed";
    for (const auto& t : run["failed"].items()) status[py::repr(t)] = "failed";
    for (const auto& t : run["not_run"].items()) status[py::repr(t)] = "not run";
    std::vector<std::string> bad;
    for (const auto& n : names) {
        const auto it = status.find(py::reprString(n));
        if (it == status.end()) bad.push_back(n + " not in the recorded run");
        else if (it->second != "passed") bad.push_back(n + " " + it->second);
    }
    return bad;
}

std::pair<Value, Value> evaluate(const ScanInput& in, const Value& run, const std::optional<Value>& probe) {
    Value crit = Value::array();
    const auto [wording, wscope] = scanWording(in);
    const auto [secrets, sscope] = scanSecrets(in);
    for (const auto& a : automatic()) {
        std::vector<std::string> bad;
        std::string detail;
        bool isStatic = false;
        const std::string cid = a.id;
        if (cid == "T01") {
            if (py::eq(run["total"], Value::integer(0))) bad.push_back("no recorded tests");
            for (const auto& t : run["failed"].items()) bad.push_back(py::str(t) + " failed");
            for (const auto& t : run["not_run"].items()) bad.push_back(py::str(t) + " not run");
            detail = py::str(run["passed"]) + " of " + py::str(run["total"]) + " recorded tests passed (" + py::str(run["config"]) + ")";
        } else if (cid == "T02") {
            bad = testsOutcome(run, a.tests);
            if (!probe) {
                bad.push_back("probe unavailable");
                detail = "probe unavailable";
            } else {
                for (const auto& [k, target] : kTargets)
                    if ((*probe)[k].num() < static_cast<double>(target))
                        bad.push_back(k + " " + py::str((*probe)[k]) + " < " + std::to_string(target));
                detail = "strategies: catalog.integration (target 250); metrics " + py::str((*probe)["metrics"]) +
                         " (target 100); role profiles " + py::str((*probe)["role_profiles"]) + " (target 20)";
            }
        } else if (cid == "T10") {
            isStatic = true;
            bad = wording;
            detail = wording.empty() ? "0 hits" : std::to_string(wording.size()) + " hit(s)";
        } else if (cid == "T11") {
            isStatic = true;
            bad = testsOutcome(run, a.tests);
            bad.insert(bad.end(), secrets.begin(), secrets.end());
            detail = secrets.empty() ? "0 hits" : std::to_string(secrets.size()) + " hit(s)";
        } else {
            bad = testsOutcome(run, a.tests);
            detail = std::to_string(a.tests.size() - bad.size()) + " of " + std::to_string(a.tests.size()) + " mapped tests passed";
        }
        std::vector<std::string> evidence = a.tests;
        if (cid == "T10") evidence = {kScanEvidenceT10};
        if (cid == "T11") evidence.push_back(kScanEvidenceT11);
        Value c = Value::object();
        c.set("id", Value::string(cid));
        c.set("title", Value::string(a.title));
        c.set("kind", Value::string("automatic"));
        c.set("status", Value::string(bad.empty() ? "pass" : "fail"));
        c.set("evidence", strList(evidence));
        c.set("detail", Value::string(detail));
        c.set("problems", strList(bad));
        c.set("static", Value::boolean(isStatic));
        crit.push(c);
    }
    Value scopes = Value::object();
    scopes.set("T10", Value::string(wscope));
    scopes.set("T11", Value::string(sscope));
    return {crit, scopes};
}

std::optional<Value> readJsonOpt(const fs::path& p) {
    const auto t = py::readText(p);
    if (!t) return std::nullopt;
    return py::loads(*t);
}

Value ownerCriteria(const fs::path& root) {
    Value out = Value::array();
    for (const auto& o : owners()) {
        std::string status = "blocked", note = "no owner evidence";
        const fs::path p = root / pathFromUtf8(o.ev);
        const std::string cid = o.id;
        std::error_code ec;
        if (notRequired().count(cid)) {
            status = "not required";
            note = notRequired().at(cid);
        } else if (cid == "H1") {
            const auto d = readJsonOpt(p);
            const Value st = d && d->isObj() ? d->get("status") : Value();
            note = "human evidence status: " + py::str(st);
            if (py::eq(st, Value::string("complete"))) status = "owner review";
        } else if (cid == "O1") {
            const auto d = readJsonOpt(p);
            const Value arms = d && d->isObj() ? d->get("blocked_arms", Value::array()) : Value::array();
            std::vector<std::string> blocked;
            for (const auto& a : arms.items())
                if (py::eq(a.get("status"), Value::string("blocked"))) blocked.push_back(py::str(a.get("id", Value::string("?"))));
            note = "blocked arms: " + (blocked.empty() ? std::string("none recorded") : join(blocked, ", "));
            if (blocked.empty()) status = "owner review";
        } else if (fs::is_regular_file(p, ec)) {
            status = "owner review";
            note = "owner evidence file present; awaiting owner acceptance";
        }
        Value c = Value::object();
        c.set("id", Value::string(cid));
        c.set("title", Value::string(o.title));
        c.set("kind", Value::string("owner"));
        c.set("status", Value::string(status));
        c.set("waits_for", Value::string(o.waits));
        c.set("evidence_file", Value::string(o.ev));
        c.set("note", Value::string(note));
        c.set("unblock", Value::string(o.unblock));
        out.push(c);
    }
    return out;
}

Value limitations(const fs::path& root) {
    std::vector<std::string> out = {
        "No automatic criterion measures musical quality; conformance metrics are diagnostics (S041, S042).",
        "Owner-blocked criteria are never passed by automation; the release stays a research preview until the owner accepts the human and owner evidence.",
        "The test run is recorded on one development machine and configuration; it is evidence for this revision only.",
        "Benchmark and validity results are exploratory tuning-set results; the sealed holdout has not been evaluated.",
    };
    try {
        const auto b = readJsonOpt(root / "tools/repo_check/data/research/round2-backlog.json");
        if (!b) throw py::Error(py::ErrorKind::Value, "unreadable");
        std::vector<std::string> open;
        for (const auto& i : (*b)["items"].items())
            if (!py::eq(i["status"], Value::string("fixed"))) open.push_back(py::str(i["id"]) + " (" + py::str(i["status"]) + ")");
        out.push_back("Unresolved research backlog items: " + join(open, ", ") + ".");
    } catch (const py::Error& e) {
        if (e.kind == py::ErrorKind::Type || e.kind == py::ErrorKind::Index) throw;
        out.push_back("Research backlog unreadable.");
    }
    return strList(out);
}

Value buildReport(const ScanInput& in, const Value& run, const std::optional<Value>& probe, const Value& baseRevision) {
    auto [crit, scopes] = evaluate(in, run, probe);
    const Value own = ownerCriteria(in.root);
    bool allPass = true;
    for (const auto& c : crit.items()) allPass = allPass && c["status"].str() == "pass";
    Value r = Value::object();
    r.set("schema", Value::string(kSchema));
    r.set("version", Value::integer(1));
    r.set("base_revision", baseRevision);
    r.set("test_run", run);
    r.set("probe", probe ? *probe : Value());
    r.set("criteria", crit);
    r.set("scan_scope", scopes);
    r.set("owner_criteria", own);
    r.set("technical_gate", Value::string(allPass ? "pass" : "fail"));
    r.set("release_status", Value::string(kReleaseStatus));
    r.set("good_music_claim", Value::string(kClaim));
    r.set("minimum_human_evidence", minimumHumanEvidence());
    r.set("limitations", limitations(in.root));
    return r;
}

// ---- markdown ----
std::string toMarkdown(const Value& rep) {
    const auto s = [](const Value& v) { return py::str(v); };
    const Value& tr = rep["test_run"];
    std::vector<std::string> L = {
        "# Quality release gate (MG-291)", "",
        "> Generated by `mg_repo_check quality-gate run` (cmake/QualityGate.cmake MODE=run); checked by CTest "
        "`governance.quality_gate`. Do not edit by hand.",
        "",
        "**Release status: " + s(rep["release_status"]) + ".** Good-music claim: **" + s(rep["good_music_claim"]) +
            "**. Technical gate: **" + s(rep["technical_gate"]) + "**.",
        "",
        "Recorded test run: " + s(tr["config"]) + ", " + s(tr["passed"]) + " of " + s(tr["total"]) + " passed, " +
            std::to_string(tr["failed"].size()) + " failed, " + std::to_string(tr["not_run"].size()) + " not run; base revision `" +
            s(rep["base_revision"]) + "` plus the working tree it was recorded from. Runs recorded after that revision are not counted here.",
        "", "## Automatic criteria", "", "| Id | Criterion | Status | Detail | Problems |", "|---|---|---|---|---|"};
    for (const auto& c : rep["criteria"].items()) {
        std::vector<std::string> probs;
        for (const auto& p : c["problems"].items()) probs.push_back(p.str());
        L.push_back("| " + s(c["id"]) + " | " + s(c["title"]) + " | " + s(c["status"]) + " | " + s(c["detail"]) + " | " +
                    (probs.empty() ? std::string("-") : join(probs, "; ")) + " |");
    }
    for (const char* x : {"", "Evidence per criterion is listed in the JSON report (`criteria[].evidence`).", "",
                          "## Owner-blocked criteria (never passed by automation)", "",
                          "| Id | Criterion | Status | Waits for | Evidence file | How to unblock |", "|---|---|---|---|---|---|"})
        L.push_back(x);
    for (const auto& c : rep["owner_criteria"].items())
        L.push_back("| " + s(c["id"]) + " | " + s(c["title"]) + " | " + s(c["status"]) + " (" + s(c["note"]) + ") | " +
                    s(c["waits_for"]) + " | `" + s(c["evidence_file"]) + "` | " + s(c["unblock"]) + " |");
    const Value& m = rep["minimum_human_evidence"];
    const Value &li = m["listening"], &us = m["usability"];
    std::vector<std::string> src, liParts, tasks;
    for (const auto& x : m["sources"].items()) src.push_back(x.str());
    for (const char* k : {"protocol", "design", "raters", "pairs", "scales", "decision", "threshold_status", "evidence_file"})
        liParts.push_back(std::string(k) + ": " + s(li[k]));
    for (const auto& x : us["tasks"].items()) tasks.push_back(x.str());
    L.push_back("");
    L.push_back("## Minimum human evidence before any good-music claim");
    L.push_back("");
    L.push_back("Defined before any data exist. Sources: " + join(src, ", ") + " (register).");
    L.push_back("");
    L.push_back("**Listening.** " + join(liParts, "; ") + ".");
    L.push_back("");
    L.push_back("**Usability.** sessions: " + s(us["sessions"]) + "; tasks: " + join(tasks, ", ") + "; decision: " + s(us["decision"]) +
                "; privacy: " + s(us["privacy"]) + "; threshold_status: " + s(us["threshold_status"]) +
                "; evidence_file: " + s(us["evidence_file"]) + ".");
    L.push_back("");
    L.push_back("## Unresolved limitations");
    L.push_back("");
    for (const auto& x : rep["limitations"].items()) L.push_back("- " + s(x));
    return join(L, "\n") + "\n";
}

// ---- check ----
struct CheckOptions {
    std::optional<std::string> registeredJson;  // ctest -N json
    std::optional<std::string> registeredError;
    bool probeGiven = false;
    std::optional<Value> probe;
};

std::vector<std::string> checkReport(const Value& rep, const ScanInput& in, const CheckOptions& opt, std::ostream& os) {
    std::vector<std::string> errs;
    if (!rep.isObj() || !py::eq(rep.get("schema"), Value::string(kSchema)) || !py::eq(rep.get("version"), Value::integer(1)))
        return {std::string("ERROR schema: must be midigenesis.quality_gate version 1")};
    // ordered dicts keyed by id (repr), last value wins
    auto byId = [](const Value& list) {
        std::vector<std::pair<std::string, Value>> out;
        if (!list.isArr()) return out;
        for (const auto& c : list.items()) {
            if (!c.isObj()) continue;
            const std::string k = py::repr(c.get("id"));
            bool found = false;
            for (auto& [kk, vv] : out)
                if (kk == k) {
                    vv = c;
                    found = true;
                }
            if (!found) out.emplace_back(k, c);
        }
        return out;
    };
    const Value critList = rep.get("criteria", Value::array());
    const Value ownList = rep.get("owner_criteria", Value::array());
    const auto crit = byId(critList);
    const auto own = byId(ownList);
    auto has = [](const auto& d, const std::string& id) {
        return std::any_of(d.begin(), d.end(), [&](const auto& kv) { return kv.first == py::reprString(id); });
    };
    for (const auto& a : automatic())
        if (!has(crit, a.id)) errs.push_back(std::string("ERROR ") + a.id + ": missing");
    for (const auto& o : owners())
        if (!has(own, o.id)) errs.push_back(std::string("ERROR ") + o.id + ": missing");
    if (critList.size() != crit.size() || ownList.size() != own.size()) errs.push_back("ERROR criteria: duplicate ids");
    for (const auto& [k, c] : own) {
        const std::string cid = py::str(c.get("id"));
        const bool nr = c.get("id").isStr() && notRequired().count(cid);
        const Value st = c.get("status");
        const bool ok = py::eq(st, Value::string("blocked")) || py::eq(st, Value::string("owner review")) ||
                        (nr && py::eq(st, Value::string("not required")));
        if (!ok)
            errs.push_back("ERROR " + cid + ": owner criterion status must be one of " +
                           (nr ? "('blocked', 'owner review', 'not required')" : "('blocked', 'owner review')") + ", never " +
                           py::repr(st));
    }
    bool allPass = !crit.empty();
    for (const auto& [k, c] : crit) allPass = allPass && py::eq(c.get("status"), Value::string("pass"));
    const std::string tech = allPass ? "pass" : "fail";
    if (!py::eq(rep.get("technical_gate"), Value::string(tech)))
        errs.push_back("ERROR technical_gate: inconsistent with the criteria (expected " + tech + ")");
    if (!py::eq(rep.get("release_status"), Value::string(kReleaseStatus)))
        errs.push_back(std::string("ERROR release_status: must be '") + kReleaseStatus + "' (automation cannot accept owner evidence)");
    if (!py::eq(rep.get("good_music_claim"), Value::string(kClaim)))
        errs.push_back(std::string("ERROR good_music_claim: must be '") + kClaim + "'");
    const Value run = rep.get("test_run");
    if (!run.isObj() || !run.get("tests").isArr()) {
        errs.push_back("ERROR test_run: missing");
        return errs;
    }
    if (opt.registeredJson || opt.registeredError) {
        try {
            if (opt.registeredError) throw std::runtime_error(*opt.registeredError);
            for (const auto& t : registeredTests(*opt.registeredJson)) {
                const auto& tests = run["tests"].items();
                if (std::none_of(tests.begin(), tests.end(), [&](const Value& v) { return py::eq(v, Value::string(t)); }))
                    errs.push_back("ERROR stale: registered test " + t + " is not in the recorded run (re-run the gate)");
            }
        } catch (const std::exception& e) {
            errs.push_back(std::string("ERROR stale-check: ") + e.what());
        }
    } else {
        os << "stale-check: skipped (no --build-dir)\n";
    }
    std::optional<Value> probe;
    if (opt.probeGiven) {
        probe = opt.probe;
        if (!probe) errs.push_back("ERROR probe: could not run the probe");
    } else {
        const Value p = rep.get("probe");
        if (!p.isNull()) probe = p;
    }
    const Value fresh = buildReport(in, run, probe, rep.get("base_revision"));
    const char* fields[] = {"title", "kind", "evidence", "detail", "problems", "static"};
    for (const auto& [k, c] : crit) {
        const std::string cid = py::str(c.get("id"));
        const Value* f = nullptr;
        for (const auto& fc : fresh["criteria"].items())
            if (py::eq(fc["id"], c.get("id"))) f = &fc;
        if (!f) {
            errs.push_back("ERROR " + cid + ": unknown criterion");
        } else if (!py::eq(c.get("status"), (*f)["status"])) {
            errs.push_back("ERROR " + cid + ": status does not follow the recorded run and current checks (expected " + (*f)["status"].str() + ")");
        } else {
            bool same = true;
            for (const char* fld : fields) same = same && py::eq(c.get(fld), (*f)[fld]);
            if (!same) errs.push_back("ERROR " + cid + ": differs from a fresh recomputation");
        }
    }
    for (const auto& [k, c] : own) {
        const Value* f = nullptr;
        for (const auto& fo : fresh["owner_criteria"].items())
            if (py::eq(fo["id"], c.get("id"))) f = &fo;
        const Value st = c.get("status");
        if (f && !py::eq(c, *f) && (py::eq(st, Value::string("blocked")) || py::eq(st, Value::string("owner review"))))
            errs.push_back("ERROR " + py::str(c.get("id")) + ": differs from the current owner evidence");
    }
    if (!py::eq(rep.get("minimum_human_evidence"), minimumHumanEvidence()))
        errs.push_back("ERROR minimum_human_evidence: differs from the defined minimum");
    if (!py::eq(rep.get("limitations"), fresh["limitations"]))
        errs.push_back("ERROR limitations: differ from the current limitations (re-run the gate)");
    const fs::path md = in.root / kSummary;
    std::error_code ec;
    if (fs::is_regular_file(md, ec)) {
        const auto text = py::readText(md).value_or("");
        if (text != toMarkdown(rep)) errs.push_back("ERROR summary: docs/lab/engineering/release/quality-gate.md does not match the report");
    }
    return errs;
}

// ---- arguments ----
struct Args {
    std::string cmd;
    std::string config = "Release";
    std::optional<fs::path> junit, file, registered, probeOutput, commits;
    std::optional<std::string> registeredError;
    std::string probeExit = "0";
    std::string revision = "unknown";
    std::string error;
};
fs::path absPath(const std::string& s) {
    std::error_code ec;
    return fs::absolute(pathFromUtf8(s), ec);
}
Args parseArgs(const std::vector<std::string>& a) {
    Args r;
    if (a.empty()) {
        r.error = "quality-gate: a mode is required (run, check, scan, negative)";
        return r;
    }
    r.cmd = a[0];
    for (std::size_t i = 1; i < a.size(); ++i) {
        const std::string& k = a[i];
        if (i + 1 >= a.size()) {
            r.error = "quality-gate: " + k + " needs a value";
            return r;
        }
        const std::string v = a[++i];
        if (k == "--config") r.config = v;
        else if (k == "--junit") r.junit = absPath(v);
        else if (k == "--file") r.file = absPath(v);
        else if (k == "--registered") r.registered = absPath(v);
        else if (k == "--registered-error") r.registeredError = v;
        else if (k == "--probe-output") r.probeOutput = absPath(v);
        else if (k == "--probe-exit") r.probeExit = v;
        else if (k == "--commits") r.commits = absPath(v);
        else if (k == "--revision") r.revision = v;
        else {
            r.error = "quality-gate: unknown argument " + k;
            return r;
        }
    }
    return r;
}

CheckOptions checkOptions(const Args& a) {
    CheckOptions o;
    if (a.registeredError) o.registeredError = a.registeredError;
    else if (a.registered) {
        if (const auto t = u::readBytes(*a.registered)) o.registeredJson = *t;
        else o.registeredError = "ctest -N failed: cannot read " + utf8(*a.registered);
    }
    if (a.probeOutput) {
        o.probeGiven = true;
        o.probe = probeCounts(a.probeOutput, a.probeExit);
    }
    return o;
}

int cmdScan(const ScanInput& in) {
    const auto [w, ws] = scanWording(in);
    const auto [s, ss] = scanSecrets(in);
    for (const auto& h : w) std::cout << h << "\n";
    for (const auto& h : s) std::cout << h << "\n";
    std::cout << "scan: " << w.size() << " wording hit(s) (" << ws << "); " << s.size() << " secret hit(s) (" << ss << ")\n";
    return (w.empty() && s.empty()) ? kExitOk : kExitDefects;
}

int cmdRun(const ScanInput& in, const Args& a) {
    if (!a.junit) {
        std::cout << "ERROR run needs --junit (cmake/QualityGate.cmake MODE=run records the ctest run first)\n";
        return kExitError;
    }
    const auto text = u::readBytes(*a.junit);
    std::string err;
    std::vector<std::pair<std::string, std::string>> results;
    if (!text) err = "[Errno 2] No such file or directory: " + py::reprString(nativeStr(*a.junit));
    else results = parseJunit(*text, err);
    if (!err.empty()) {
        std::cout << "ERROR cannot read JUnit results: " << err << "\n";
        return kExitError;
    }
    const std::optional<Value> probe = a.probeOutput ? probeCounts(a.probeOutput, a.probeExit) : std::nullopt;
    const Value rep = buildReport(in, testRunRecord(results, a.config), probe, Value::string(a.revision));
    py::writeText(in.root / kReport, py::dumps(rep, 1, false) + "\n");
    py::writeText(in.root / kSummary, toMarkdown(rep));
    for (const auto& c : rep["criteria"].items()) {
        std::string status = c["status"].str();
        while (status.size() < 4) status += ' ';
        std::vector<std::string> probs;
        for (const auto& p : c["problems"].items())
            if (probs.size() < 5) probs.push_back(p.str());
        std::cout << c["id"].str() << " " << status << " " << c["title"].str() << (probs.empty() ? "" : "  [" + join(probs, "; ") + "]") << "\n";
    }
    for (const auto& c : rep["owner_criteria"].items()) std::cout << c["id"].str() << " " << c["status"].str() << " " << c["title"].str() << "\n";
    std::cout << "quality gate: technical " << rep["technical_gate"].str() << "; release: " << rep["release_status"].str()
              << "; good-music claim: " << rep["good_music_claim"].str() << "\n";
    return kExitOk;
}

int cmdCheck(const ScanInput& in, const Args& a) {
    const fs::path path = a.file ? *a.file : in.root / kReport;
    const auto text = py::readText(path);
    std::string err;
    std::optional<Value> rep;
    if (!text) err = "[Errno 2] No such file or directory: " + py::reprString(nativeStr(path));
    else rep = py::loads(*text, &err);
    if (!rep) {
        std::cout << "ERROR cannot read " << nativeStr(path) << ": " << err << "\n";
        return kExitError;
    }
    const auto errs = checkReport(*rep, in, checkOptions(a), std::cout);
    for (const auto& e : errs) std::cout << e << "\n";
    if (!errs.empty()) {
        std::cout << "quality gate report: " << errs.size() << " violation(s)\n";
        return kExitDefects;
    }
    std::cout << "quality gate report: OK (technical " << py::str((*rep)["technical_gate"]) << "; release: "
              << py::str((*rep)["release_status"]) << "; good-music claim: " << py::str((*rep)["good_music_claim"]) << ")\n";
    return kExitOk;
}

int dispatch(const Context& ctx);
int cmdNegative(const Context& ctx, const Args& a);

int run(const Context& ctx) {
    try {
        return dispatch(ctx);
    } catch (const py::Error& e) {
        std::cerr << "Traceback (Python-compatible): " << e.what() << "\n";
        return kExitDefects;
    }
}

int dispatch(const Context& ctx) {
    const Args a = parseArgs(ctx.args);
    if (!a.error.empty()) {
        std::cout << a.error << "\n";
        return kExitError;
    }
    const ScanInput in{ctx.root, ctx.files, a.commits};
    if (a.cmd == "scan") return cmdScan(in);
    if (a.cmd == "run") return cmdRun(in, a);
    if (a.cmd == "check") return cmdCheck(in, a);
    if (a.cmd == "negative") return cmdNegative(ctx, a);
    std::cout << "quality-gate: unknown mode " << a.cmd << " (run, check, scan, negative)\n";
    return kExitError;
}

// ---------------------------------------------------------------- negative suite (was tests/scripts/test_quality_gate.py)
const std::string kTermA = std::string("pat") + "ent";
const std::string kTermB = std::string("I") + "P pol" + "icy";

// The tests a criterion names.
std::vector<std::string> criterionTests(const std::string& id) {
    for (const auto& a : automatic())
        if (id == a.id) return a.tests;
    return {};
}

struct Neg {
    int total = 0, failed = 0, skipped = 0;
    void expect(const std::string& name, bool ok, const std::string& why) {
        ++total;
        if (!ok) {
            ++failed;
            std::cout << "FAIL " << name << ": " << why << "\n";
        }
    }
};

Outcome runArgs(const Context& base, std::vector<std::string> args, const std::optional<fs::path>& root = std::nullopt) {
    Context c = base;
    c.args = std::move(args);
    if (root) {
        c.root = *root;
        c.files.reset();
    }
    return runCaptured(&run, c);
}
std::string joinedLines(const Outcome& o) { return join(o.lines, "\n"); }

int cmdNegative(const Context& ctx, const Args& a) {
    const auto text = py::readText(ctx.root / kReport);
    const auto base = text ? py::loads(*text) : std::nullopt;
    if (!base) {
        std::cout << "ERROR cannot read " << kReport << "\n";
        return kExitError;
    }
    TempTree tmp("quality_gate_negative");
    std::vector<std::string> commitArgs;
    if (a.commits) commitArgs = {"--commits", utf8(*a.commits)};
    std::vector<std::string> full;
    if (a.registered) full.insert(full.end(), {"--registered", utf8(*a.registered)});
    if (a.registeredError) full.insert(full.end(), {"--registered-error", *a.registeredError});
    if (a.probeOutput) full.insert(full.end(), {"--probe-output", utf8(*a.probeOutput), "--probe-exit", a.probeExit});
    Neg n;
    auto check = [&](const std::string& name, const Value& d, bool withFull) {
        const fs::path p = tmp.root() / (name + ".json");
        py::writeText(p, py::dumps(d, 1));
        std::vector<std::string> args = {"check", "--file", utf8(p)};
        args.insert(args.end(), commitArgs.begin(), commitArgs.end());
        if (withFull) args.insert(args.end(), full.begin(), full.end());
        return runArgs(ctx, args);
    };
    auto rejected = [&](const std::string& name, const Value& d, const std::string& needle, bool withFull = false) {
        const Outcome o = check(name, d, withFull);
        n.expect(name, o.exit == 1 && o.contains(needle), "expected exit 1 and '" + needle + "', got exit " + std::to_string(o.exit) + ":\n" + joinedLines(o));
    };
    auto findIn = [](Value& list, const std::string& id) -> Value& {
        for (auto& c : list.items())
            if (c["id"].str() == id) return c;
        throw py::Error(py::ErrorKind::Value, "no criterion " + id);
    };
    {
        const Outcome o = check("committed_report_passes", *base, false);
        n.expect("committed_report_passes", o.exit == 0 && o.contains("quality gate report: OK"), joinedLines(o));
    }
    {
        Value d = *base;
        findIn(d["owner_criteria"], "H1").set("status", Value::string("pass"));
        rejected("owner_criterion_marked_pass", d, "H1: owner criterion status must be");
    }
    {
        Value d = *base;
        auto& items = d["criteria"].items();
        items.erase(std::remove_if(items.begin(), items.end(), [](const Value& c) { return c["id"].str() == "T07"; }), items.end());
        rejected("criterion_removed", d, "T07: missing");
    }
    {
        Value d = *base;
        auto& items = d["owner_criteria"].items();
        items.erase(std::remove_if(items.begin(), items.end(), [](const Value& c) { return c["id"].str() == "O4"; }), items.end());
        rejected("owner_criterion_removed", d, "O4: missing");
    }
    {
        Value d = *base;
        findIn(d["criteria"], "T10").set("detail", Value::string("edited"));
        rejected("static_result_edited", d, "T10: differs from a fresh recomputation");
    }
    if (!a.registered && !a.registeredError) {
        ++n.total;
        ++n.skipped;
        std::cout << "skip recorded_run_missing_registered_test: needs --registered (run under CTest)\n";
    } else {
        Value d = *base;
        auto& tests = d["test_run"]["tests"].items();
        tests.erase(std::remove_if(tests.begin(), tests.end(), [](const Value& t) { return t.str() == "core.planner_inline_forms"; }), tests.end());
        rejected("recorded_run_missing_registered_test", d, "stale: registered test core.planner_inline_forms is not in the recorded run", true);
    }
    // MG-5343: a criterion that names a test the build no longer has can never be met.
    if (!a.registered && !a.registeredError) {
        ++n.total;
        ++n.skipped;
        std::cout << "skip t05_names_registered_tests: needs --registered (run under CTest)\n";
    } else {
        std::string why = a.registeredError.value_or("");
        if (a.registered) {
            const auto json = py::readText(*a.registered);
            if (!json) {
                why = "cannot read " + utf8(*a.registered);
            } else {
                try {
                    const auto names = registeredTests(*json);
                    for (const auto& t : criterionTests("T05"))
                        if (std::find(names.begin(), names.end(), t) == names.end()) why += (why.empty() ? "" : ", ") + t + " is not registered";
                } catch (const std::exception& e) {
                    why = e.what();
                }
            }
        }
        n.expect("t05_names_registered_tests", why.empty(), why);
    }
    {
        Value d = *base;
        auto& tests = d["test_run"]["tests"].items();
        tests.erase(std::remove_if(tests.begin(), tests.end(), [](const Value& t) { return t.str() == "governance.threat_model"; }), tests.end());
        rejected("t05_test_missing", d, "T05: status does not follow the recorded run");
    }
    {
        Value d = *base;
        d.set("technical_gate", Value::string(d["technical_gate"].str() == "fail" ? "pass" : "fail"));
        rejected("technical_verdict_inconsistent", d, "technical_gate: inconsistent");
    }
    {
        Value d = *base;
        d.set("release_status", Value::string("release"));
        rejected("release_status_overclaim", d, "release_status: must be 'research preview'");
    }
    {
        Value d = *base;
        d.set("good_music_claim", Value::string("permitted"));
        rejected("good_music_claim_overclaim", d, "good_music_claim: must be 'not permitted'");
    }
    {
        Value d = *base;
        Value& tr = d["test_run"];
        if (!tr["failed"].truthy()) tr.set("failed", Value::array({tr["tests"].at(0)}));
        findIn(d["criteria"], "T01").set("status", Value::string("pass"));
        rejected("failed_test_hidden", d, "T01: status does not follow");
    }
    {
        TempTree d("quality_gate_scanroot");
        std::string upper = kTermA;
        for (auto& ch : upper) ch = static_cast<char>(ch - 'a' + 'A');
        d.write("a.md", "line one\nthe " + upper + " office\n");
        d.write("b.txt", "an " + kTermB + " here\n");
        d.write("c.txt", "clean text\n");
        const Outcome o = runArgs(ctx, {"scan"}, d.root());
        const std::string out = joinedLines(o);
        n.expect("scan_finds_terms_without_printing_them",
                 o.exit == 1 && o.contains("a.md:2") && o.contains("b.txt:1") && !o.contains("c.txt") &&
                     asciiLower(out).find(kTermA) == std::string::npos,
                 out);
    }
    {
        TempTree d("quality_gate_secretroot");
        const std::string key = keyPrefix() + "api03-" + "A1b2C3d4E5f6G7h8I9j0K1l2M3n4";
        d.write("config.txt", "key=" + key + "\n");
        d.write(keyFile(), "never opened\n");
        d.write("fixture.txt", "key=" + key + "-fake\n");
        const Outcome o = runArgs(ctx, {"scan"}, d.root());
        const std::string out = joinedLines(o);
        n.expect("scan_finds_key_shaped_string_and_key_file",
                 o.exit == 1 && o.contains("config.txt:1") && o.contains("credential file") && !o.contains("fixture.txt") &&
                     out.find(key) == std::string::npos,
                 out);
    }
    {
        std::vector<std::string> args = {"scan"};
        args.insert(args.end(), commitArgs.begin(), commitArgs.end());
        const Outcome o = runArgs(ctx, args);
        n.expect("repository_scan_is_clean", o.exit == 0, joinedLines(o));
    }
    if (n.failed) {
        std::cout << "quality-gate negative: " << n.failed << " of " << n.total << " cases failed\n";
        return kExitDefects;
    }
    std::cout << "quality-gate negative: OK (" << n.total << " cases" << (n.skipped ? ", " + std::to_string(n.skipped) + " skipped" : "")
              << ")\n";
    return kExitOk;
}

// ---------------------------------------------------------------- framework self-test (mini root, no repository scan)
void selfTest(Cases& c, const Context&) {
    TempTree t("quality_gate_mini");
    t.write("tools/repo_check/data/research/round2-backlog.json",
            R"({"items": [{"id": "B1", "status": "fixed"}, {"id": "B2", "status": "open"}]})");
    t.write("tests/regression/benchmarks/round2-comparative-tuning.json",
            R"({"blocked_arms": [{"id": "A2", "status": "blocked"}, {"id": "A9", "status": "done"}]})");
    t.write("docs/lab/engineering/release/owner-evidence/daw-imports.json", "{}\n");
    t.write("src/clean.txt", "nothing to see\n");
    t.write("build/ignored.txt", std::string("the ") + "pat" + "ent office\n");  // pruned walk
    std::string junit = "<testsuite>";
    for (const auto& a : automatic())
        for (const auto& name : a.tests) junit += "<testcase name=\"" + name + "\" status=\"run\"/>";
    junit += "<testcase name=\"governance.quality_gate\" status=\"run\"/><testcase name=\"x.failed\"><failure/></testcase>"
             "<testcase name=\"x.skipped\"><skipped/></testcase></testsuite>";
    t.write("junit.xml", junit);
    Context ctx;
    ctx.root = t.root();
    ctx.args = {"run", "--junit", utf8(t.root() / "junit.xml"), "--revision", "abc1234"};
    const Outcome r = runCaptured(&run, ctx);
    c.expect("run/writes-report", r.exit == 0 && r.contains("quality gate: technical fail") && r.contains("T01 fail") &&
                                      r.contains("O1 blocked") && r.contains("O4 owner review"),
             "run output: " + join(r.lines, " | "));
    const auto repText = py::readText(t.root() / kReport);
    const auto rep = repText ? py::loads(*repText) : std::nullopt;
    // 24 recorded tests: the 22 tests the criteria name (MG-5343 and MG-138: four of them for T05) and the two planted x tests
    c.expect("run/report-shape", rep && (*rep)["test_run"]["total"].integer() == 24 && (*rep)["test_run"]["not_run"].size() == 1 &&
                                     (*rep)["probe"].isNull() && (*rep)["scan_scope"]["T10"].str() == "5 walked files; commit messages not available",
             "report shape differs");
    // MG-5343: T05 is met by its four tests; without one of them it is not met and names it.
    const std::string summary = py::readText(t.root() / kSummary).value_or("");
    c.expect("run/t05-met",
             summary.find("| T05 | Threat model, ledger, scope and architecture checks clean | pass | 4 of 4 mapped tests passed | - |") != std::string::npos,
             "summary: " + summary);
    for (const std::string gone : {"governance.threat_model", "governance.active_scope"}) {
        TempTree m("quality_gate_t05");
        m.write("docs/lab/engineering/release/owner-evidence/daw-imports.json", "{}\n");
        const std::string entry = "<testcase name=\"" + gone + "\" status=\"run\"/>";
        std::string less = junit;
        if (const auto at = less.find(entry); at != std::string::npos) less.erase(at, entry.size());
        m.write("junit.xml", less);
        Context mc;
        mc.root = m.root();
        mc.args = {"run", "--junit", utf8(m.root() / "junit.xml"), "--revision", "abc1234"};
        const Outcome o = runCaptured(&run, mc);
        c.expect("run/t05-test-missing/" + gone, o.exit == 0 && o.contains("T05 fail") && o.contains("[" + gone + " not in the recorded run]"),
                 "run output: " + join(o.lines, " | "));
    }
    ctx.args = {"check"};
    const Outcome ok = runCaptured(&run, ctx);
    c.expect("check/clean", ok.exit == 0 && ok.contains("stale-check: skipped (no --build-dir)") && ok.contains("quality gate report: OK"),
             "fresh report refused: " + join(ok.lines, " | "));
    if (rep) {
        Value d = *rep;
        for (auto& cr : d["criteria"].items())
            if (cr["id"].str() == "T10") cr.set("detail", Value::string("edited"));
        py::writeText(t.root() / "t.json", py::dumps(d, 1));
        ctx.args = {"check", "--file", utf8(t.root() / "t.json")};
        const Outcome o = runCaptured(&run, ctx);
        c.expect("check/static-edited", o.exit == 1 && o.contains("ERROR T10: differs from a fresh recomputation"), "T10 edit accepted");
        Value e = *rep;
        for (auto& cr : e["owner_criteria"].items())
            if (cr["id"].str() == "O2") cr.set("status", Value::string("pass"));
        py::writeText(t.root() / "t.json", py::dumps(e, 1));
        const Outcome o2 = runCaptured(&run, ctx);
        c.expect("check/owner-pass", o2.exit == 1 && o2.contains("ERROR O2: owner criterion status must be one of ('blocked', 'owner review'), never 'pass'"),
                 "owner pass accepted");
        py::writeText(t.root() / "t.json", py::dumps(*rep, 1));
        t.write("reg.json", R"({"tests": [{"name": "catalog.integration"}, {"name": "governance.quality_gate_negative"}, {"name": "new.test"}]})");
        ctx.args = {"check", "--file", utf8(t.root() / "t.json"), "--registered", utf8(t.root() / "reg.json")};
        const Outcome o3 = runCaptured(&run, ctx);
        c.expect("check/stale", o3.exit == 1 && o3.contains("ERROR stale: registered test new.test is not in the recorded run (re-run the gate)") &&
                                    !o3.contains("governance.quality_gate_negative is not"),
                 "stale check: " + join(o3.lines, " | "));
        t.write("probe.txt", "{\"metrics\": 99, \"role_profiles\": 20}\n");
        ctx.args = {"check", "--probe-output", utf8(t.root() / "probe.txt"), "--probe-exit", "0"};
        const Outcome o4 = runCaptured(&run, ctx);
        c.expect("check/probe-target", o4.exit == 1 && o4.contains("ERROR T02: differs from a fresh recomputation"),
                 "probe below target: " + join(o4.lines, " | "));
        ctx.args = {"check", "--probe-output", utf8(t.root() / "probe.txt"), "--probe-exit", "1"};
        c.expect("check/probe-failed", runCaptured(&run, ctx).contains("ERROR probe: could not run the probe"), "failed probe not reported");
    }
    ctx.args = {"run", "--junit", utf8(t.root() / "missing.xml")};
    c.expect("run/unreadable-junit", runCaptured(&run, ctx).exit == 2, "unreadable JUnit not exit 2");
    ctx.args = {"check", "--file", utf8(t.root() / "missing.json")};
    c.expect("check/unreadable-report", runCaptured(&run, ctx).exit == 2, "unreadable report not exit 2");
    // Scan matching edge cases (Python \b, \s, IGNORECASE; fake markers; armour with key material only).
    const std::string pa = std::string("pat") + "ent";
    const std::string ip = std::string("ip") + " pol" + "icy";
    struct Plant {
        const char* name;
        std::string text;
        bool wording, secret;
    };
    const std::string key = keyPrefix() + "api03-" + "A1b2C3d4E5f6G7h8I9j0K1l2M3n4";
    const std::string b64(64, 'Q');
    const std::vector<Plant> plants = {
        {"upper", "THE " + std::string("PAT") + "ENT\n", true, false},
        {"word-before", "x" + pa + "\n", false, false},
        {"letter-before-utf8", "\xC3\xA9" + pa + "\n", false, false},
        {"dash-before-utf8", "\xE2\x80\x94" + pa + "\n", true, false},
        {"suffix-ok", pa + "ed\n", true, false},
        {"nbsp-between", std::string("ip") + "\xC2\xA0" + "pol" + "icy\n", true, false},
        {"newline-between", std::string("ip") + "\npol" + "icy\n", false, false},
        {"two-spaces", std::string("IP") + "  POL" + "ICY\n", true, false},
        {"key", "k=" + key + "\n", false, true},
        {"key-fake", "k=" + key + " fake\n", false, false},
        {"key-short-tail", "k=" + keyPrefix() + "api03-" + "short\n", false, false},
        {"armour-bare", armourHead() + "RSA " + armourTail() + "\n", false, false},
        {"armour-block", armourHead() + "RSA " + armourTail() + "\n" + b64 + "\n", false, true},
        {"armour-plain-block", armourHead() + armourTail() + "\n  " + b64 + "  \n", false, true},
        {"access-key", "id " + accessPrefix() + "ABCDEFGHIJKLMNOP\n", false, true},
        {"access-key-embedded", "X" + accessPrefix() + "ABCDEFGHIJKLMNOP\n", false, false},
        {"access-key-long", accessPrefix() + "ABCDEFGHIJKLMNOPQ\n", false, false},
    };
    for (const auto& p : plants) {
        TempTree s("quality_gate_plant");
        s.write("f.txt", p.text);
        Context sc;
        sc.root = s.root();
        sc.args = {"scan"};
        const Outcome o = runCaptured(&run, sc);
        const bool w = o.contains("forbidden term"), k = o.contains("key-shaped string") || o.contains("private key block");
        c.expect(std::string("scan/") + p.name, w == p.wording && k == p.secret && o.exit == ((p.wording || p.secret) ? 1 : 0),
                 "output: " + join(o.lines, " | "));
    }
    {
        TempTree s("quality_gate_creds");
        for (const char* n : {".env", ".env.local", "x.pem", "a.keys.txt", "b-api-keys.txt", "id_rsa", "Cert.PFX"}) s.write(n, "x\n");
        s.write("fine.txt", "x\n");
        Context sc;
        sc.root = s.root();
        sc.args = {"scan"};
        const Outcome o = runCaptured(&run, sc);
        int creds = 0;
        for (const auto& l : o.lines) creds += l.find("credential file name (not opened)") != std::string::npos;
        c.expect("scan/credential-names", creds == 7 && !o.contains("fine.txt"), "credential names: " + join(o.lines, " | "));
    }
    {
        TempTree s("quality_gate_commits");
        s.write("a.txt", "clean\n");
        s.write("list.txt", std::string("a.txt") + '\0');
        s.write("log.txt", std::string("abc1234") + '\0' + "subject\n\nCo-Auth" + "ored-By: someone\n" + '\x1e' + "\n" + "def5678" + '\0' +
                               "fine\n" + '\x1e' + "\n");
        Context sc;
        sc.root = s.root();
        sc.files = s.root() / "list.txt";
        sc.args = {"scan", "--commits", utf8(s.root() / "log.txt")};
        const Outcome o = runCaptured(&run, sc);
        c.expect("scan/commit-attribution", o.exit == 1 && o.contains("commit abc1234: attribution line #1") &&
                                                o.contains("1 tracked files; 2 commit messages"),
                 "commit scan: " + join(o.lines, " | "));
    }
}

}  // namespace

MG_REPO_CHECK(quality_gate, "quality-gate",
              "quality release gate: run, check, scan and the negative suite (was scripts/quality_gate.py)", run, selfTest);

}  // namespace mg::repo_check
