// release-readiness (CTest governance.release_readiness, governance.release_readiness_negative): MG-571 release
// readiness gate. Port of scripts/release_readiness.py (MG-857) with the same rules, lines, report bytes and
// exit codes; the planted cases below are the former tests/scripts/test_release_readiness.py.
//   mg_repo_check release-readiness verify|write|check|summary [--root DIR] [--ledger PATH]
//   mg_repo_check release-readiness --self-test [--keep DIR]
// Aggregates the recorded evidence into one status per readiness area and states the release decision, which is always
// HOLD (owner decision OD-4). Inputs: .autonomy/ledger.json, the evidence logs and their SHA-256 digests, the MG-551
// performance gate manifest, the newest MG-570 gate evidence report (verify-*.json), the hosted CI workflow files and
// the MG-299 packaging review. verify: exit 1 on an integrity error, 2 when an input is missing or unreadable; write:
// docs/lab/engineering/release/release-readiness.json and .md (byte-identical to the Python tool); check: exit 1 when
// stale; summary: one JSON line for the ledger extension tests (MG-867: the final reconciliation that read it is retired).
// Rules: RR1 area ID not in the ledger; RR2 fake pass; RR3 real-validation pass without real evidence or with mock
// evidence; RR4 a git tag exists or MG-135 is recorded as pass. Tags are read from the repository files (loose refs and
// packed-refs), so the program starts no process. Never contacts a network service, never creates tags or releases.
#include <algorithm>
#include <cstdio>
#include <iostream>
#include <map>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>

#include "midigenesis/core/project.h"  // MG-1026: product SHA-256 (was the oracle copy)
#include "helpers/py_json.h"
#include "repo_check.h"
#include "midigenesis/core/platform.h"

namespace mg::repo_check {
namespace {

using py::Value;

const char* const SCHEMA = "midigenesis.release_readiness";
const char* const LEDGER = ".autonomy/ledger.json";
// Owner 2026-12-05: .autonomy/evidence/ is local only (not in git). The page reads CI verdicts (MG-570 verify-*.json)
// from this tracked folder, so it is the same in every checkout; copy a new verdict here to publish it.
const char* const CI_VERDICTS = "docs/lab/engineering/release/ci-verdicts";
// Gate evidence is local only: a recorded log or real-validation file that is absent here is not checked; a present one
// is hash-checked.
const char* const LOCAL_EVIDENCE = ".autonomy/evidence/";
const char* const PERF_MANIFEST = "docs/lab/engineering/rounds/round3/performance/gate-manifest.json";
const char* const WORKFLOWS = ".github/workflows";
const char* const PACKAGING = "docs/lab/engineering/licenses-review/packaging-review.md";
const char* const OUT_JSON = "docs/lab/engineering/release/release-readiness.json";
const char* const OUT_MD = "tests/resources/generated/engineering/release/release-readiness.md";
const char* const RELEASE_REASON =
    "Owner decision OD-4 (2026-11-30, reaffirmed 2026-12-01): hold. No tag, no release and no "
    "publication without the owner's separate, explicit authorization. This tool cannot change it.";
const char* const QUALITY =
    "This gate reconciles recorded engineering evidence. It makes no claim about musical quality, usability or "
    "listening; automated checks are not user research, and owner-pending items are not done.";

// NON_MOCK_KINDS of scripts/ledger.py minus "native-windows" (verbatim copy).
const std::set<std::string> REAL_KINDS = {"real-model",       "real-audio-device", "daw",          "human-listening",
                                          "clean-vm",         "real-integration",  "real-desktop", "real-performance",
                                          "real-recovery",    "real-midi-device"};
// REAL_GATES of scripts/ledger.py (verbatim copy; also in tools/ledger/commands.cpp).
const std::map<std::string, std::string>& realGates() {
    static const std::map<std::string, std::string> g = {
        {"MG-063", "real local Qwen run"}, {"MG-070", "real Text2midi inference"},
        {"MG-071", "real MIDI-LLM inference"}, {"MG-072", "real MIDI-GPT inference"},
        {"MG-073", "real anticipatory model inference"}, {"MG-074", "real Magenta audio preview"},
        {"MG-075", "installed native backend benchmark"}, {"MG-092", "real rendered audio comparison"},
        {"MG-093", "human blind listening"}, {"MG-098", "approved SoundFont + FluidSynth"},
        {"MG-099", "real audio device smoke"}, {"MG-104", "observed DAW imports"},
        {"MG-119", "manual accessibility review"}, {"MG-123", "clean Windows VM launch"},
        {"MG-127", "human listening review"}, {"MG-128", "real model hybrid run"},
        {"MG-129", "real overnight campaign"}, {"MG-130", "real VisualCore/projectM integration"},
        {"MG-135", "clean machine install"}, {"MG-142", "real CI and MusicXML validation"},
        {"MG-181", "real Claude and local Qwen run"}, {"MG-201", "real Claude MCP client session"},
        {"MG-285", "human blind listening"}, {"MG-286", "real model and human comparison"},
        {"MG-287", "human metric validation"}, {"MG-294", "real speaker and approved instrument validation"},
        {"MG-295", "actual DAW import"}, {"MG-296", "real VisualCore/projectM integration"},
        {"MG-298", "real authorized Claude smoke"}, {"MG-299", "clean Windows VM"},
        {"MG-302", "native actual GUI screenshot inventory"}, {"MG-314", "native measured task baseline"},
        {"MG-351", "optional actual hardware power-cut validation; simulated tests separate"},
        {"MG-375", "approved real Claude/Qwen full-song run"}, {"MG-429", "native GPU and remote desktop evidence"},
        {"MG-431", "native visual/interaction smoke"}, {"MG-496", "approved real Claude/Qwen smoke if needed"},
        {"MG-521", "actual MIDI input device"}, {"MG-523", "actual MIDI output device"},
        {"MG-526", "actual speaker/DAW validation as available"}, {"MG-540", "owner Narrator walkthrough"},
        {"MG-541", "owner accessibility walkthrough"}, {"MG-567", "clean machine transfer if available"},
        {"MG-569", "owner feedback/listening, optional"}, {"MG-571", "owner release approvals and real validation"},
        {"MG-579", "clean Windows VM and distribution rights"},
        {"MG-607", "approved real Claude and local Qwen connect run within the owner spend cap"},
        {"MG-608", "owner Narrator checks"}, {"MG-609", "owner visual review of native screenshots"},
        {"MG-642", "approved real Claude and local Qwen song and album production run within a new owner spend cap"},
    };
    return g;
}
// ROUND4_AMENDMENTS, MOCK_KEYS, MOCK_PROVIDERS of the retired final reconciliation (verbatim copies).
const std::vector<std::string> ROUND4_AMENDMENTS = {"MG-611"};
const std::set<std::string> MOCK_KEYS = {"mock", "is_mock", "fake", "is_fake", "simulated", "is_simulated"};
const std::set<std::string> MOCK_PROVIDERS = {"mock", "fake", "simulated", "stub"};
const std::map<std::string, std::string> OWNER_HOLDS = {{"MG-010", "withdrawn by owner decision"},
                                                        {"MG-135", "release candidate held by owner decision OD-4"}};
const std::vector<std::string> ROUND4_OWNER_GATES = {"MG-607", "MG-608", "MG-609"};
const std::vector<std::string> ROUND5_OWNER_GATES = {"MG-642"};

struct Fatal : std::runtime_error {
    using std::runtime_error::runtime_error;
};

// MOCK_WORD of the retired final reconciliation: re.compile(r"mock|fake|simulat", re.I)
bool mockWord(std::string_view s) {
    const std::string l = asciiLower(s);
    return l.find("mock") != std::string::npos || l.find("fake") != std::string::npos ||
           l.find("simulat") != std::string::npos;
}

// mock_marker of the retired final reconciliation
std::optional<std::string> mockMarker(const Value& obj, int depth = 0) {
    if (depth > 40) return std::nullopt;
    if (obj.isObj()) {
        for (std::size_t i = 0; i < obj.keys().size(); ++i) {
            const std::string& k = obj.keys()[i];
            const Value& v = obj.values()[i];
            const std::string kl = asciiLower(k);
            if (MOCK_KEYS.count(kl) && ((v.isBool() && v.boolean()) || asciiLower(py::str(v)) == "true"))
                return "field '" + k + "' is true";
            if ((kl == "provider" || kl == "backend") && v.isStr() && MOCK_PROVIDERS.count(asciiLower(v.str())))
                return k + " '" + v.str() + "'";
            if (kl == "kind" && v.isStr() && mockWord(v.str())) return "kind '" + v.str() + "'";
            if (auto r = mockMarker(v, depth + 1)) return r;
        }
    } else if (obj.isArr()) {
        for (const auto& v : obj.items())
            if (auto r = mockMarker(v, depth + 1)) return r;
    }
    return std::nullopt;
}

std::vector<std::string> ids(long long lo, long long hi) {
    std::vector<std::string> out;
    for (long long i = lo; i <= hi; ++i) {
        char buf[32];
        std::snprintf(buf, sizeof buf, "MG-%03lld", i);
        out.emplace_back(buf);
    }
    return out;
}

struct AreaDef {
    std::string key, title;
    std::vector<std::string> members, owner;
};

std::vector<std::string> cat(std::vector<std::string> a, const std::vector<std::string>& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}

const std::vector<AreaDef>& baseAreas() {
    static const std::vector<AreaDef> a = {
        {"workspace", "Workspace and durability (MG-317..MG-356)", ids(317, 356), {"MG-351"}},
        {"provider", "Provider safety and privacy (MG-357..MG-376, MG-566, MG-576)", cat(ids(357, 376), {"MG-566", "MG-576"}),
         {"MG-286", "MG-375", "MG-496"}},
        {"performance", "Performance (MG-542..MG-551)", ids(542, 551), {"MG-429"}},
        {"accessibility", "Accessibility (MG-537..MG-541, MG-568)", cat(ids(537, 541), {"MG-568"}), {"MG-540", "MG-541"}},
        {"faults", "Fault suites (MG-558..MG-567)", ids(558, 567), {"MG-567"}},
        {"journeys", "Journeys (MG-466, MG-481, MG-511, MG-552..MG-557)", cat({"MG-466", "MG-481", "MG-511"}, ids(552, 557)),
         {"MG-431", "MG-569"}},
        {"docs", "Documentation (MG-572..MG-578)", ids(572, 578), {}},
        {"ci", "Continuous integration (MG-570)", {"MG-570"}, {"MG-142"}},
        {"licensing", "Licensing and distribution (MG-123, MG-133, MG-135, MG-299)", {"MG-123", "MG-133", "MG-135", "MG-299"},
         {"MG-123", "MG-135", "MG-299", "MG-579"}},
    };
    return a;
}

bool pyInt(const Value* v) { return v && (v->isInt() || v->isBool()); }

std::vector<std::string> filterIn(const std::vector<std::string>& gates, const std::vector<std::string>& members) {
    std::vector<std::string> out;
    for (const auto& g : gates)
        if (std::find(members.begin(), members.end(), g) != members.end()) out.push_back(g);
    return out;
}

std::vector<AreaDef> round4Area(const Value& ledger) {
    const Value* r4 = ledger.isObj() ? ledger.find("round4") : nullptr;
    if (!(r4 && r4->isObj() && pyInt(r4->find("baseline_count")) && pyInt(r4->find("new_count")))) return {};
    const long long first = (*r4)["baseline_count"].integer() + 1;
    const long long last = (*r4)["baseline_count"].integer() + (*r4)["new_count"].integer();
    std::set<std::string> present;
    const Value feats = ledger.get("features");
    if (feats.isArr())
        for (const auto& f : feats.items())
            if (f.isObj()) present.insert(py::str(f.get("id")));
    auto members = ids(first, last);
    for (const auto& a : ROUND4_AMENDMENTS)
        if (present.count(a)) members.push_back(a);
    if (members.empty()) throw std::runtime_error("list index out of range");
    return {{"round4", "Round 4 AI-first studio (" + members.front() + ".." + members.back() + ")", members,
             filterIn(ROUND4_OWNER_GATES, members)}};
}

std::vector<AreaDef> round5Area(const Value& ledger) {
    const Value* block = ledger.isObj() ? ledger.find("round5") : nullptr;
    if (!(block && block->isObj() && pyInt(block->find("baseline_count")) && pyInt(block->find("new_count"))))
        return {};
    const auto members = ids((*block)["baseline_count"].integer() + 1,
                             (*block)["baseline_count"].integer() + (*block)["new_count"].integer());
    if (members.empty()) throw std::runtime_error("list index out of range");
    return {{"round5", "Round 5 full songs and albums (" + members.front() + ".." + members.back() + ")", members,
             filterIn(ROUND5_OWNER_GATES, members)}};
}

// Python " ".join(str(s or "").split()) truncated to n code points with "...".
std::string shortText(const Value& s, std::size_t n = 240) {
    const std::string text = s.truthy() ? py::str(s) : std::string();
    std::string joined;
    for (const auto& part : py::split(text)) joined += (joined.empty() ? "" : " ") + part;
    if (py::cpLen(joined) <= n) return joined;
    return py::cpPrefix(joined, n - 3) + "...";
}
std::string shortText(const std::string& s, std::size_t n = 240) { return shortText(Value::string(s), n); }

std::string cell(const Value& s) {
    std::string t = s.isNull() ? std::string() : py::str(s);
    t = py::replaceAll(t, "|", "/");
    return py::replaceAll(t, "\n", " ");
}
[[maybe_unused]] std::string cell(const std::string& s) { return cell(Value::string(s)); }

// pathlib Path(path).parts (Windows flavour: both separators).
std::vector<std::string> pathParts(const std::string& p) {
    std::vector<std::string> out;
    std::string cur;
    for (char ch : p) {
        if (ch == '/' || ch == '\\') {
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
        } else {
            cur += ch;
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

std::string readBytes(const fs::path& p, bool* ok) {
    auto t = readText(p);
    *ok = t.has_value();
    return t.value_or(std::string());
}

std::string stripBom(std::string s) {
    if (s.size() >= 3 && s.compare(0, 3, "\xEF\xBB\xBF") == 0) s.erase(0, 3);
    return s;
}

// Tags as `git for-each-ref --format=%(refname:short) refs/tags`, read from the repository files.
std::vector<std::string> readTags(const fs::path& root) {
    std::error_code ec;
    fs::path gitdir = root / ".git";
    if (fs::is_regular_file(gitdir, ec)) {
        const auto text = py::readText(gitdir).value_or("");
        const std::string line = trim(text.substr(0, text.find('\n')));
        if (line.rfind("gitdir:", 0) != 0) return {};
        fs::path g = pathFromUtf8(trim(line.substr(7)));
        gitdir = g.is_absolute() ? g : (root / g);
    } else if (!fs::is_directory(gitdir, ec)) {
        return {};
    }
    fs::path common = gitdir;
    if (auto cd = py::readText(gitdir / "commondir")) {
        fs::path c = pathFromUtf8(trim(*cd));
        common = (c.is_absolute() ? c : gitdir / c).lexically_normal();
    }
    std::set<std::string> refs;
    const fs::path tagsDir = common / "refs" / "tags";
    if (fs::is_directory(tagsDir, ec))
        for (fs::recursive_directory_iterator it(tagsDir, ec), end; !ec && it != end; it.increment(ec))
            if (it->is_regular_file(ec)) refs.insert("refs/tags/" + relPosix(tagsDir, it->path()));
    if (auto packed = py::readText(common / "packed-refs"))
        for (const auto& ln : splitLines(*packed)) {
            if (ln.empty() || ln[0] == '#' || ln[0] == '^') continue;
            const auto sp = ln.find(' ');
            if (sp == std::string::npos) continue;
            const std::string name = trim(ln.substr(sp + 1));
            if (name.rfind("refs/tags/", 0) == 0) refs.insert(name);
        }
    std::vector<std::string> out;
    for (const auto& r : refs) out.push_back(r.substr(10));
    return out;
}

std::string idStr(const Value& v) { return py::str(v); }

class Gate {
public:
    Gate(fs::path root, std::string ledgerRel) : root_(std::move(root)), ledgerRel_(std::move(ledgerRel)) {}

    Value run();
    const std::vector<Value>& errors() const { return errors_; }

private:
    fs::path root_;
    std::string ledgerRel_;
    std::vector<Value> errors_;
    std::map<std::string, std::optional<std::string>> hash_;

    fs::path at(const std::string& rel) const { return root_ / pathFromUtf8(rel); }

    void err(const std::string& rule, const Value& ident, const std::string& msg) {
        Value e = Value::object();
        e.set("rule", Value::string(rule));
        e.set("id", ident);
        e.set("message", Value::string(msg));
        for (const auto& x : errors_)
            if (py::eq(x, e)) return;
        errors_.push_back(std::move(e));
    }

    // A recorded path under .autonomy/evidence/ whose file is not in this checkout (owner 2026-12-05: local only).
    bool absentLocal(const std::string& rel) {
        std::error_code ec;
        return rel.rfind(LOCAL_EVIDENCE, 0) == 0 && !fs::exists(at(rel), ec);
    }

    std::optional<std::string> digest(const std::string& rel) {
        auto it = hash_.find(rel);
        if (it != hash_.end()) return it->second;
        std::optional<std::string> h;
        std::error_code ec;
        if (!rel.empty() && fs::is_regular_file(at(rel), ec)) {
            bool ok = false;
            const std::string bytes = readBytes(at(rel), &ok);
            if (ok) h = mg::sha256Hex(std::string(bytes));
        }
        hash_[rel] = h;
        return h;
    }

    Value loadJson(const std::string& rel) {
        std::error_code ec;
        if (!fs::is_regular_file(at(rel), ec)) throw Fatal("missing input file " + rel);
        bool ok = false;
        const std::string text = stripBom(readBytes(at(rel), &ok));
        std::string perr;
        auto v = py::loads(text, &perr);
        if (!ok || !v) throw Fatal("unreadable input file " + rel + ": " + perr);
        return *v;
    }

    bool passOk(const Value& f);
    void realOk(const Value& f);
    std::optional<Value> ciVerdict();
    std::vector<std::string> workflowQt();
    Value ownerDecisions();
};

bool Gate::passOk(const Value& f) {
    const Value fid = f["id"];
    const Value checksV = f.get("checks");
    const std::vector<Value> checks = checksV.truthy() && checksV.isArr() ? checksV.items() : std::vector<Value>{};
    bool ok = true;
    if (checks.empty()) {
        err("RR2", fid, "pass with no checks (fake pass)");
        return false;
    }
    if (!std::any_of(checks.begin(), checks.end(), [](const Value& c) {
            const Value k = c.get("kind");
            return k.isStr() && k.str() == "native-windows";
        })) {
        err("RR2", fid, "pass without a native-windows check");
        ok = false;
    }
    for (const auto& c : checks) {
        const std::string name = py::str(c.get("name"));
        const Value ec = c.get("exit_code");
        if (!py::eq(ec, Value::integer(0))) {
            err("RR2", fid, "check '" + name + "' exit code " + py::str(ec));
            ok = false;
        }
        const Value logV = c.get("log");
        const std::string log = logV.truthy() ? py::str(logV) : std::string();
        const auto h = log.empty() ? std::nullopt : digest(log);
        const Value want = c.get("log_sha256");
        if (!h && absentLocal(log)) continue;  // local evidence not available (not in git): checked where present
        if (!h) {
            err("RR2", fid, "check '" + name + "' log missing: " + log);
            ok = false;
        } else if (!(want.isStr() && want.str() == *h)) {
            err("RR2", fid, "check '" + name + "' log digest mismatch: " + log);
            ok = false;
        }
    }
    if (!f.get("source_revision").truthy()) {
        err("RR2", fid, "pass without a source revision");
        ok = false;
    }
    return ok;
}

void Gate::realOk(const Value& f) {
    const Value fid = f["id"];
    const Value rvRaw = f.get("real_validation");
    const Value rv = rvRaw.truthy() ? rvRaw : Value::object();
    const Value st = rv.get("state");
    if (!(st.isStr() && st.str() == "pass")) return;
    std::vector<Value> evs;
    const Value evRaw = rv.get("evidence");
    if (evRaw.truthy() && evRaw.isArr())
        for (const auto& e : evRaw.items())
            if (e.isObj()) evs.push_back(e);
    if (!std::any_of(evs.begin(), evs.end(), [](const Value& e) { return REAL_KINDS.count(py::str(e.get("kind"))) > 0; }))
        err("RR3", fid, "real-validation pass without real evidence");
    for (const auto& e : evs) {
        const Value kv = e.get("kind"), pv = e.get("path");
        const std::string kind = kv.truthy() ? py::str(kv) : std::string();
        const std::string path = pv.truthy() ? py::str(pv) : std::string();
        const auto h = path.empty() ? std::nullopt : digest(path);
        if (!h && absentLocal(path)) continue;  // local evidence not available (not in git): checked where present
        if (!h) {
            err("RR3", fid, "real-validation evidence missing: " + path);
            continue;
        }
        const Value want = e.get("sha256");
        if (want.truthy() && !(want.isStr() && want.str() == *h))
            err("RR3", fid, "real-validation evidence digest mismatch: " + path);
        std::optional<std::string> reason;
        const auto parts = pathParts(path);
        std::error_code ec;
        if (mockWord(kind) || !REAL_KINDS.count(kind)) {
            reason = "kind '" + kind + "' is not a real evidence kind";
        } else if (std::any_of(parts.begin(), parts.end(), [](const std::string& p) { return mockWord(p); })) {
            reason = "mock path " + path;
        } else if (py::endsWith(asciiLower(path), ".json") && fs::file_size(at(path), ec) < (16u << 20) && !ec) {
            bool ok = false;
            const std::string text = stripBom(readBytes(at(path), &ok));
            if (ok)
                if (auto doc = py::loads(text))
                    if (auto m = mockMarker(*doc)) reason = "mock marker: " + *m;
        }
        if (reason) err("RR3", fid, "mock evidence labelled real (" + *reason + ")");
    }
}

bool runIdOk(const std::string& s) {
    static const std::regex re(R"(^\d{8}T\d{6}Z\n?$)");
    return std::regex_match(s, re);
}

bool verifyName(const std::string& name) {
    // Path.rglob is case-insensitive on Windows
    const std::string n = mg::platform::kCaseInsensitiveFileNames ? asciiLower(name) : name;
    return n.size() >= 12 && n.rfind("verify-", 0) == 0 && n.compare(n.size() - 5, 5, ".json") == 0;
}

std::optional<Value> Gate::ciVerdict() {
    const fs::path base = at(CI_VERDICTS);
    std::error_code ec;
    if (!fs::is_directory(base, ec)) return std::nullopt;
    std::vector<fs::path> files;
    for (fs::recursive_directory_iterator it(base, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_regular_file(ec) && verifyName(utf8(it->path().filename()))) files.push_back(it->path());
    std::optional<std::pair<std::string, std::string>> bestKey;
    Value best;
    std::string bestRel;
    for (const auto& p : files) {
        bool ok = false;
        const std::string text = stripBom(readBytes(p, &ok));
        if (!ok) continue;
        auto d = py::loads(text);
        if (!d || !d->isObj()) continue;
        const Value schema = d->get("schema");
        if (!(schema.isStr() && schema.str() == "midigenesis.gate-evidence")) continue;
        const Value runV = d->get("run_id");
        const std::string run = runV.truthy() ? py::str(runV) : std::string();
        if (!runIdOk(run)) continue;
        const std::string rel = relPosix(root_, p);
        const auto key = std::make_pair(run, rel);
        if (!bestKey || key > *bestKey) {
            bestKey = key;
            best = *d;
            bestRel = rel;
        }
    }
    if (!bestKey) return std::nullopt;
    Value out = Value::object();
    out.set("path", Value::string(bestRel));
    out.set("feature", best.get("feature"));
    out.set("run_id", best.get("run_id"));
    out.set("source_revision", best.get("source_revision"));
    out.set("verdict", best.get("verdict"));
    const Value ci = best.get("ci");
    out.set("ci_conclusion", ci.truthy() && ci.isObj() ? ci.get("conclusion") : Value());
    Value findings = Value::array();
    const Value fv = best.get("findings");
    if (fv.truthy() && fv.isArr())
        for (const auto& x : fv.items())
            if (findings.items().size() < 5) findings.push(Value::string(shortText(x, 160)));
    out.set("findings", findings);
    return out;
}

std::vector<std::string> Gate::workflowQt() {
    const fs::path base = at(WORKFLOWS);
    std::error_code ec;
    std::set<std::string> vers;
    if (!fs::is_directory(base, ec)) return {};
    static const std::regex re(R"(version:\s*'(\d+\.\d+\.\d+)')");
    for (fs::directory_iterator it(base, ec), end; !ec && it != end; it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        std::string name = utf8(it->path().filename());
        if constexpr (mg::platform::kCaseInsensitiveFileNames) name = asciiLower(name);
        if (!py::endsWith(name, ".yml")) continue;
        const std::string text = py::readText(it->path()).value_or("");
        for (std::sregex_iterator m(text.begin(), text.end(), re), e; m != e; ++m) vers.insert((*m)[1].str());
    }
    return {vers.begin(), vers.end()};
}

Value Gate::ownerDecisions() {
    std::error_code ec;
    if (!fs::is_regular_file(at(PACKAGING), ec)) throw Fatal(std::string("missing input file ") + PACKAGING);
    const std::string text = py::readText(at(PACKAGING)).value_or("");
    const auto lines = splitLines(text);
    static const std::regex odRe(R"(^- \*\*(OD-\d+)\*\*\s*(.+)$)");
    Value res = Value::object();
    for (const auto& [key, head] : std::vector<std::pair<std::string, std::string>>{
             {"open", "## Open owner decisions"}, {"decided", "## Decided owner decisions"}}) {
        std::vector<std::string> sec;
        bool inside = false;
        for (const auto& ln : lines) {
            if (py::strip(ln) == head) {
                inside = true;
                continue;
            }
            if (inside && py::startsWith(ln, "## ")) break;
            if (inside) sec.push_back(ln);
        }
        std::vector<std::pair<std::string, std::string>> items;
        for (const auto& ln : sec) {
            std::smatch m;
            if (std::regex_match(ln, m, odRe)) {
                items.emplace_back(m[1].str(), m[2].str());
            } else if (!items.empty() && py::startsWith(ln, "  ") && !py::strip(ln).empty()) {
                items.back().second += " " + py::strip(ln);
            } else if (py::strip(ln).empty() || py::startsWith(ln, "- ")) {
                if (!items.empty() && py::startsWith(ln, "- ")) items.emplace_back("", "");
            }
        }
        Value arr = Value::array();
        for (const auto& [i, t] : items) {
            if (i.empty()) continue;
            Value o = Value::object();
            o.set("id", Value::string(i));
            o.set("text", Value::string(shortText(t, 200)));
            arr.push(o);
        }
        res.set(key, arr);
    }
    return res;
}

Value strList(const std::vector<std::string>& v) {
    Value a = Value::array();
    for (const auto& s : v) a.push(Value::string(s));
    return a;
}

Value finding(const std::string& source, const std::string& text, bool blocking, bool blockingBeforeText = false) {
    Value f = Value::object();
    f.set("source", Value::string(source));
    if (blockingBeforeText) {
        f.set("blocking", Value::boolean(blocking));
        f.set("text", Value::string(text));
    } else {
        f.set("text", Value::string(text));
        f.set("blocking", Value::boolean(blocking));
    }
    return f;
}

Value Gate::run() {
    const Value ledger = loadJson(ledgerRel_);
    // feats: dict keyed by str(id), first-insertion order with the last value (Python dict semantics)
    std::vector<std::string> order;
    std::map<std::string, Value> feats;
    try {
        for (const auto& f : ledger["features"].items()) {
            const std::string id = py::str(f["id"]);
            if (!feats.count(id)) order.push_back(id);
            feats[id] = f;
        }
    } catch (const py::Error& e) {
        throw Fatal("unreadable ledger " + ledgerRel_ + ": " + e.what());
    }
    const Value manifest = loadJson(PERF_MANIFEST);
    if (!manifest.isObj()) throw Fatal(std::string("unreadable input file ") + PERF_MANIFEST + ": not an object");
    const Value ods = ownerDecisions();
    const auto ci = ciVerdict();
    const auto qt = workflowQt();

    for (const auto& id : order) realOk(feats[id]);
    std::vector<AreaDef> defs = baseAreas();
    for (auto& a : round4Area(ledger)) defs.push_back(a);
    for (auto& a : round5Area(ledger)) defs.push_back(a);
    Value areas = Value::array();
    long long ownerPendingTotal = 0;
    for (const auto& def : defs) {
        const std::size_t before = errors_.size();
        std::vector<std::string> passed, pending, failed, holds;
        for (const auto& fid : def.members) {
            auto it = feats.find(fid);
            if (it == feats.end()) {
                err("RR1", Value::string(fid), "area '" + def.key + "' names " + fid + ", which is not in the ledger");
                failed.push_back(fid);
                continue;
            }
            const Value stV = it->second.get("state");
            const std::string st = stV.isStr() ? stV.str() : std::string("\x01");
            if (st == "pass") {
                (passOk(it->second) ? passed : failed).push_back(fid);
            } else if (st == "blocked" && OWNER_HOLDS.count(fid)) {
                holds.push_back(fid);
            } else if (st == "blocked" || st == "failed") {
                failed.push_back(fid);
            } else {
                pending.push_back(fid);
            }
        }
        Value findings = Value::array();
        std::vector<std::string> context;
        if (def.key == "performance") {
            const Value b = manifest.get("blockers");
            if (b.truthy() && b.isArr())
                for (const auto& x : b.items()) findings.push(finding(PERF_MANIFEST, shortText(x), true));
            const Value rh = manifest.get("reference_host");
            if (!rh.isNull()) context.push_back("reference host: " + shortText(rh, 120));
        }
        if (def.key == "ci") {
            if (!ci) {
                findings.push(finding(CI_VERDICTS, "no recorded CI verdict (MG-570 verify report)", false));
            } else {
                const Value& c = *ci;
                context.push_back("newest gate evidence report: " + c["path"].str() + " (" + py::str(c["feature"]) +
                                  ", run " + py::str(c["run_id"]) + ", verdict " + py::str(c["verdict"]) +
                                  ", hosted CI " + py::str(c["ci_conclusion"]) + ")");
                const Value& v = c["verdict"];
                if (!(v.isStr() && v.str() == "verified")) {
                    std::string joined;
                    for (const auto& x : c["findings"].items()) joined += (joined.empty() ? "" : "; ") + x.str();
                    findings.push(finding(c["path"].str(), "newest CI verdict " + py::str(v) + ": " + joined, true, true));
                }
            }
            if (!qt.empty()) {
                std::string j;
                for (const auto& q : qt) j += (j.empty() ? "" : ", ") + q;
                context.push_back("hosted CI workflow installs Qt " + j);
            }
        }
        if (def.key == "licensing")
            for (const auto& od : ods["open"].items())
                findings.push(finding(PACKAGING, od["id"].str() + " open: " + od["text"].str(), false));
        Value owner = Value::array();
        for (const auto& oid : def.owner) {
            auto it = feats.find(oid);
            if (it == feats.end()) {
                err("RR1", Value::string(oid), "area '" + def.key + "' names owner sub-gate " + oid + ", which is not in the ledger");
                continue;
            }
            const Value rvRaw = it->second.get("real_validation");
            const Value rv = rvRaw.truthy() ? rvRaw : Value::object();
            const Value st = rv.get("state");
            if (st.isNull() || (st.isStr() && (st.str() == "pending" || st.str() == "blocked"))) {
                Value o = Value::object();
                o.set("id", Value::string(oid));
                const Value scope = rv.get("scope");
                auto g = realGates().find(oid);
                o.set("scope", scope.truthy() ? scope : Value::string(g == realGates().end() ? "" : g->second));
                o.set("state", st.truthy() ? st : Value::string("pending"));
                o.set("note", Value::string(shortText(rv.get("note"), 300)));
                owner.push(o);
            }
        }
        const bool erred = errors_.size() > before;
        bool blocking = false;
        for (const auto& x : findings.items()) blocking = blocking || x["blocking"].boolean();
        std::string status;
        if (!failed.empty() || blocking || erred) status = "no-go";
        else if (!pending.empty() || (def.key == "ci" && !ci)) status = "pending";
        else if (!holds.empty() || (def.key == "licensing" && !ods["open"].items().empty())) status = "hold";
        else status = "go";
        ownerPendingTotal += static_cast<long long>(owner.items().size());
        Value a = Value::object();
        a.set("key", Value::string(def.key));
        a.set("title", Value::string(def.title));
        a.set("status", Value::string(status));
        a.set("features", Value::integer(static_cast<long long>(def.members.size())));
        a.set("passed", Value::integer(static_cast<long long>(passed.size())));
        a.set("pending", strList(pending));
        a.set("failed", strList(failed));
        a.set("holds", strList(holds));
        a.set("findings", findings);
        a.set("owner_pending", owner);
        a.set("context", strList(context));
        areas.push(a);
    }
    const auto tagList = readTags(root_);
    for (const auto& t : tagList)
        err("RR4", Value::string(t), "tag '" + t + "' exists; tags and releases need the owner's separate authorization");
    auto m135 = feats.find("MG-135");
    if (m135 != feats.end()) {
        const Value st = m135->second.isObj() ? m135->second.get("state") : Value();
        if (st.isStr() && st.str() == "pass")
            err("RR4", Value::string("MG-135"), "release candidate recorded as pass: a release needs the owner's authorization");
    }
    std::string verdict = "go";
    for (const auto& a : areas.items())
        if (a["status"].str() == "no-go") verdict = "no-go";
    if (verdict != "no-go")
        for (const auto& a : areas.items())
            if (a["status"].str() == "pending") verdict = "pending";
    if (!errors_.empty()) verdict = "no-go";
    Value allOwner = Value::array();
    for (const auto& fid : order) {
        const Value& f = feats[fid];
        const Value rvRaw = f.get("real_validation");
        const Value rv = rvRaw.truthy() ? rvRaw : Value::object();
        const Value st = rv.get("state");
        auto g = realGates().find(fid);
        if (g != realGates().end() && st.isStr() && (st.str() == "pending" || st.str() == "blocked")) {
            Value o = Value::object();
            o.set("id", Value::string(fid));
            const Value scope = rv.get("scope");
            o.set("scope", scope.truthy() ? scope : Value::string(g->second));
            o.set("state", st);
            o.set("note", Value::string(shortText(rv.get("note"), 300)));
            allOwner.push(o);
        }
    }
    Value release = Value::object();
    release.set("decision", Value::string("HOLD"));
    release.set("reason", Value::string(RELEASE_REASON));
    release.set("tags", strList(tagList));
    Value errs = Value::array();
    for (const auto& e : errors_) errs.push(e);
    Value r = Value::object();
    r.set("schema", Value::string(SCHEMA));
    r.set("version", Value::integer(1));
    r.set("ledger_updated_utc", ledger.get("updated_utc"));
    r.set("verdict", Value::string(verdict));
    r.set("areas", areas);
    r.set("release", release);
    r.set("owner_decisions", ods);
    r.set("owner_pending", Value::integer(ownerPendingTotal));
    r.set("owner_pending_all", allOwner);
    r.set("errors", errs);
    r.set("quality_claim", Value::string(QUALITY));
    return r;
}

std::string joinIds(const Value& arr) {
    std::string out;
    for (const auto& x : arr.items()) out += (out.empty() ? "" : ", ") + py::str(x);
    return out;
}

std::string renderMd(const Value& r) {
    std::vector<std::string> L = {
        "# Release readiness (MG-571)", "",
        "Generated by `mg_repo_check release-readiness write`; verify with `check`. Do not edit by hand. "
        "Rules: [release-readiness-gate.md](../../../../../docs/lab/engineering/release/release-readiness-gate.md).",
        "",
        "**Engineering verdict: " + r["verdict"].str() + ". Release: " + r["release"]["decision"].str() + ".**", "",
        "## Release decision", "", r["release"]["reason"].str(), ""};
    const std::string tags = joinIds(r["release"]["tags"]);
    L.push_back("Tags present: " + (tags.empty() ? std::string("none") : tags) + ".");
    for (const char* s : {"", "## Quality statement", ""}) L.emplace_back(s);
    L.push_back(r["quality_claim"].str());
    for (const char* s : {"", "## Areas", "", "| Area | Status | Passed | Pending | Failed | Holds | Owner-pending |",
                          "|---|---|---:|---|---|---|---:|"})
        L.emplace_back(s);
    const auto orDash = [](const std::string& s) { return s.empty() ? std::string("-") : s; };
    for (const auto& a : r["areas"].items())
        L.push_back("| " + cell(a["title"]) + " | " + a["status"].str() + " | " + py::str(a["passed"]) + "/" +
                    py::str(a["features"]) + " | " + orDash(joinIds(a["pending"])) + " | " + orDash(joinIds(a["failed"])) +
                    " | " + orDash(joinIds(a["holds"])) + " | " + std::to_string(a["owner_pending"].items().size()) + " |");
    for (const char* s : {"", "## Findings and context", ""}) L.emplace_back(s);
    for (const auto& a : r["areas"].items()) {
        for (const auto& x : a["findings"].items())
            L.push_back("- " + a["key"].str() + " (" + (x["blocking"].boolean() ? "blocking" : "not blocking") +
                        "): " + cell(x["text"]));
        for (const auto& c : a["context"].items()) L.push_back("- " + a["key"].str() + " (context): " + cell(c));
    }
    for (const char* s : {"", "## Owner-pending real validation (never counted as passed)", "",
                          "| Feature | Scope | State | Note |", "|---|---|---|---|"})
        L.emplace_back(s);
    if (r["owner_pending_all"].items().empty()) L.emplace_back("| none | | | |");
    for (const auto& x : r["owner_pending_all"].items()) {
        const std::string note = cell(x["note"]);
        L.push_back("| " + py::str(x["id"]) + " | " + cell(x["scope"]) + " | " + py::str(x["state"]) + " | " +
                    (note.empty() ? "-" : note) + " |");
    }
    for (const char* s : {"", "## Owner decisions (packaging review)", ""}) L.emplace_back(s);
    if (r["owner_decisions"]["open"].items().empty()) L.emplace_back("- Open: none");
    for (const auto& x : r["owner_decisions"]["open"].items())
        L.push_back("- Open: " + x["id"].str() + " - " + cell(x["text"]));
    for (const auto& x : r["owner_decisions"]["decided"].items())
        L.push_back("- Decided: " + x["id"].str() + " - " + cell(x["text"]));
    for (const char* s : {"", "## Integrity errors", ""}) L.emplace_back(s);
    if (r["errors"].items().empty()) L.emplace_back("None.");
    for (const auto& x : r["errors"].items())
        L.push_back("- [" + py::str(x["rule"]) + "] " + idStr(x["id"]) + ": " + cell(x["message"]));
    std::string out;
    for (std::size_t i = 0; i < L.size(); ++i) out += (i ? "\n" : "") + L[i];
    return out + "\n";
}

std::string renderJson(const Value& r) { return py::dumps(r, 2, false) + "\n"; }

void printReport(const Value& r) {
    for (const auto& a : r["areas"].items()) {
        std::vector<std::string> extra;
        if (!a["pending"].items().empty()) extra.push_back("pending " + joinIds(a["pending"]));
        if (!a["failed"].items().empty()) extra.push_back("failed " + joinIds(a["failed"]));
        if (!a["holds"].items().empty()) extra.push_back("holds " + joinIds(a["holds"]));
        std::string ex;
        for (const auto& e : extra) ex += (ex.empty() ? "" : "; ") + e;
        std::cout << "area " << a["key"].str() << ": " << a["status"].str() << " (" << py::str(a["passed"]) << "/"
                  << py::str(a["features"]) << " passed" << (extra.empty() ? "" : "; " + ex) << "; owner-pending "
                  << a["owner_pending"].items().size() << ")\n";
        for (const auto& x : a["findings"].items())
            std::cout << "  finding [" << (x["blocking"].boolean() ? "blocking" : "not blocking") << "]: " << x["text"].str() << "\n";
        for (const auto& c : a["context"].items()) std::cout << "  context: " << c.str() << "\n";
    }
    for (const auto& a : r["areas"].items())
        for (const auto& x : a["owner_pending"].items()) {
            const std::string note = x["note"].str();
            std::cout << "owner-pending " << py::str(x["id"]) << " (" << a["key"].str() << ") " << py::str(x["scope"]) << ": "
                      << py::str(x["state"]) << " - " << (note.empty() ? "no note" : note) << "\n";
        }
    for (const auto& od : r["owner_decisions"]["open"].items())
        std::cout << "owner decision open: " << od["id"].str() << " " << od["text"].str() << "\n";
    for (const auto& x : r["errors"].items())
        std::cout << "ERROR [" << py::str(x["rule"]) << "] " << idStr(x["id"]) << ": " << py::str(x["message"]) << "\n";
    std::cout << r["quality_claim"].str() << "\n";
    const std::size_t n = r["errors"].items().size();
    std::cout << "release readiness integrity: " << (n == 0 ? std::string("OK") : std::to_string(n) + " error(s)") << "\n";
    std::cout << "release readiness: " << r["verdict"].str() << "; release: " << r["release"]["decision"].str() << " (OD-4)\n";
}

Value summary(const Value& r) {
    Value s = Value::object();
    s.set("verdict", r["verdict"]);
    s.set("decision", r["release"]["decision"]);
    Value areas = Value::object();
    for (const auto& a : r["areas"].items()) areas.set(a["key"].str(), a["status"]);
    s.set("areas", areas);
    s.set("owner_pending", r["owner_pending"]);
    Value errs = Value::array();
    for (const auto& e : r["errors"].items()) errs.push(Value::string("[" + py::str(e["rule"]) + "] " + idStr(e["id"])));
    s.set("errors", errs);
    return s;
}

int run(const Context& ctx) {
    std::string mode, ledger = LEDGER;
    for (std::size_t i = 0; i < ctx.args.size(); ++i) {
        const std::string& a = ctx.args[i];
        if (a == "--ledger" && i + 1 < ctx.args.size()) ledger = ctx.args[++i];
        else if (mode.empty() && (a == "verify" || a == "write" || a == "check" || a == "summary")) mode = a;
        else {
            std::cerr << "usage: mg_repo_check release-readiness verify|write|check|summary [--root DIR] [--ledger PATH]\n"
                      << "release-readiness: error: unrecognized argument " << a << "\n";
            return kExitError;
        }
    }
    if (mode.empty()) {
        std::cerr << "usage: mg_repo_check release-readiness verify|write|check|summary [--root DIR] [--ledger PATH]\n";
        return kExitError;
    }
    try {
        if (mode == "check") {
            std::error_code ec;
            if (!fs::is_regular_file(ctx.root / OUT_JSON, ec) || !fs::is_regular_file(ctx.root / OUT_MD, ec)) {
                std::cout << "STALE " << OUT_JSON << " or " << OUT_MD << " missing; run `release_readiness.py write`\n";
                return kExitDefects;
            }
        }
        Gate g(ctx.root, ledger);
        const Value r = g.run();
        if (mode == "verify") {
            printReport(r);
            return r["errors"].items().empty() ? kExitOk : kExitDefects;
        }
        if (mode == "summary") {
            std::cout << py::dumps(summary(r)) << "\n";
            return kExitOk;
        }
        if (mode == "write") {
            if (!writeText(ctx.root / pathFromUtf8(OUT_JSON), renderJson(r)) ||
                !writeText(ctx.root / pathFromUtf8(OUT_MD), renderMd(r))) {
                std::cerr << "release readiness: error: cannot write the report\n";
                return kExitError;
            }
            std::cout << "wrote " << OUT_JSON << " and " << OUT_MD << " (verdict " << r["verdict"].str() << ", release HOLD, "
                      << r["errors"].items().size() << " error(s))\n";
            return kExitOk;
        }
        // check (Path.read_text: universal newlines)
        std::vector<std::string> stale;
        for (const auto& [p, want] : std::vector<std::pair<std::string, std::string>>{{OUT_JSON, renderJson(r)},
                                                                                       {OUT_MD, renderMd(r)}}) {
            const auto have = py::readText(ctx.root / pathFromUtf8(p));
            if (!have || *have != want) stale.push_back(p);
        }
        if (!stale.empty()) {
            std::string j;
            for (const auto& s : stale) j += (j.empty() ? "" : ", ") + s;
            std::cout << "STALE " << j << " differ(s) from the repository state; run `release_readiness.py write`\n";
            return kExitDefects;
        }
        std::cout << "release readiness report: OK (verdict " << r["verdict"].str() << ", release HOLD)\n";
        return kExitOk;
    } catch (const Fatal& e) {
        std::cerr << "release readiness: error: " << e.what() << "\n";
        return kExitError;
    }
}

// ---- planted cases (the former tests/scripts/test_release_readiness.py) ---------------------------------------------

const char* const kPackaging =
    "# Packaging review\n\n## Open owner decisions\n\n- **OD-3** Qt third-party attribution completeness: stays open.\n\n"
    "## Decided owner decisions\n\n"
    "- **OD-1** LGPL corresponding-source mechanism: **written offer**, requested by a repository issue.\n"
    "- **OD-2** Visual C++ runtime redistribution: **verify, then ship**.\n"
    "- **OD-4** Publication of a binary package: **hold for now**; no tag, no release, no publication.\n"
    "- **OD-5** Local-model naming: **name as a tested example**.\n";
const char* const kWorkflow =
    "name: windows-ci\njobs:\n  build:\n    steps:\n      - name: Install Qt 6.8 (MSVC x64, cached)\n"
    "        uses: jurplel/install-qt-action@v4\n        with:\n          version: '6.8.3'\n";
const char* const kLogRel = ".autonomy/evidence/shared/run1/test-release.log";
const char* const kLogBytes = "100% tests passed, 0 tests failed\n";
const char* const kRev = "0123456789abcdef0123456789abcdef01234567";

Value parse(const std::string& s) { return *py::loads(s); }

struct Fixture {
    Value ledger;
    std::map<std::string, std::string> files;  // rel -> bytes (empty optional means removed)
    std::set<std::string> removed;

    Value& f(const std::string& id) {
        for (auto& x : ledger["features"].items())
            if (x["id"].str() == id) return x;
        throw std::runtime_error("no feature " + id);
    }
    void put(const std::string& rel, const std::string& text) {
        files[rel] = text;
        removed.erase(rel);
    }
    void drop(const std::string& rel) {
        files.erase(rel);
        removed.insert(rel);
    }
    void materialize(const fs::path& root, bool withLedger = true) const {
        for (const auto& [rel, text] : files) writeText(root / pathFromUtf8(rel), text);
        if (withLedger && !removed.count(LEDGER)) writeText(root / pathFromUtf8(LEDGER), py::dumps(ledger, 1));
    }
};

Value checkFor(const std::string& digest) {
    Value c = Value::object();
    c.set("name", Value::string("test-release"));
    c.set("command", Value::string("ctest --preset windows-msvc-release"));
    c.set("exit_code", Value::integer(0));
    c.set("log", Value::string(kLogRel));
    c.set("log_sha256", Value::string(digest));
    c.set("kind", Value::string("native-windows"));
    c.set("run_id", Value::string("run1"));
    return c;
}

Value featureFor(int i, const std::string& digest, const std::string& rvState = "not_applicable") {
    const std::string fid = ids(i, i)[0];
    Value rv = Value::object();
    auto g = realGates().find(fid);
    rv.set("state", Value::string(rvState));
    if (g != realGates().end()) {
        rv.set("scope", Value::string(g->second));
        rv.set("evidence", Value::array());
        rv.set("note", Value::string(rvState == "pending" ? "owner action" : "not needed in fixture"));
    }
    Value f = Value::object();
    f.set("id", Value::string(fid));
    f.set("name", Value::string("Feature " + std::to_string(i)));
    f.set("state", Value::string("pass"));
    f.set("source_revision", Value::string(kRev));
    f.set("blocker", Value());
    f.set("notes", Value::array());
    f.set("real_validation", rv);
    Value checks = Value::array();
    checks.push(checkFor(digest));
    f.set("checks", checks);
    return f;
}

Fixture makeTemplate() {
    Fixture fx;
    const std::string digest = mg::sha256Hex(std::string(kLogBytes));
    fx.put(kLogRel, kLogBytes);
    fx.put("README.md", "fixture\n");
    Value feats = Value::array();
    for (int i = 1; i < 582; ++i) feats.push(featureFor(i, digest));
    fx.ledger = Value::object();
    fx.ledger.set("schema", Value::string("midigenesis.ledger"));
    fx.ledger.set("version", Value::integer(1));
    fx.ledger.set("updated_utc", Value::string("2026-12-01T00:00:00+00:00"));
    fx.ledger.set("features", feats);
    auto block = [&](const char* id, const char* why) {
        Value& f = fx.f(id);
        f.set("state", Value::string("blocked"));
        f.set("blocker", Value::string(why));
        f.set("checks", Value::array());
    };
    block("MG-010", "Withdrawn by owner decision.");
    block("MG-135", "Release hold: clean machine install and owner authorization.");
    fx.put(PERF_MANIFEST, R"({"schema": "mg.performance.gate.manifest.v1", "metrics": [], "blockers": []})");
    fx.put("docs/lab/engineering/release/ci-verdicts/verify-MG-500-20261201T100000Z.json",
           std::string(R"({"schema": "midigenesis.gate-evidence", "version": 1, "feature": "MG-500", "run_id": "20261201T100000Z", "source_revision": ")") +
               kRev + R"(", "verdict": "verified", "ci": {"run_id": 1, "conclusion": "success"}, "findings": []})");
    fx.put(".github/workflows/windows-ci.yml", kWorkflow);
    fx.put(PACKAGING, kPackaging);
    fx.put(".git/HEAD", "ref: refs/heads/main\n");
    fx.put(".git/objects/.keep", "");
    fx.put(".git/refs/heads/.keep", "");
    return fx;
}

void setState(Value& f, const char* state, const char* blocker = nullptr, bool clearChecks = true, bool clearRev = false) {
    f.set("state", Value::string(state));
    if (blocker) f.set("blocker", Value::string(blocker));
    if (clearChecks) f.set("checks", Value::array());
    if (clearRev) f.set("source_revision", Value());
}

Value realRv(const std::string& fid, const std::string& kind, const std::string& path, const std::string& sha) {
    Value e = Value::object();
    e.set("kind", Value::string(kind));
    e.set("path", Value::string(path));
    e.set("sha256", Value::string(sha));
    Value ev = Value::array();
    ev.push(e);
    Value rv = Value::object();
    rv.set("state", Value::string("pass"));
    rv.set("scope", Value::string(realGates().at(fid)));
    rv.set("note", Value::string("x"));
    rv.set("evidence", ev);
    return rv;
}

void extendRound4(Fixture& fx, bool amendment) {
    const Value model = fx.f("MG-005");
    const int last = amendment ? 611 : 610;
    for (int i = 582; i <= last; ++i) {
        const std::string fid = ids(i, i)[0];
        Value f = featureFor(i, model["checks"].at(0)["log_sha256"].str(), realGates().count(fid) ? "pending" : "not_applicable");
        if (realGates().count(fid)) f["real_validation"].set("note", Value::string("owner action"));
        fx.ledger["features"].push(f);
    }
    fx.ledger.set("round4", parse(R"({"baseline_count": 581, "new_count": 29, "plan": "autocreator.md"})"));
}

struct Run {
    Outcome out;
    std::optional<Value> report;
};

Run runMode(const fs::path& root, const std::string& mode) {
    Context c;
    c.root = root;
    c.args = {mode};
    Run r;
    std::ostringstream sink;  // input-error messages of planted cases stay off the test output
    std::streambuf* old = std::cerr.rdbuf(sink.rdbuf());
    r.out = runCaptured(&run, c);
    std::cerr.rdbuf(old);
    if (mode == "write" && r.out.exit == 0)
        if (auto t = py::readText(root / pathFromUtf8(OUT_JSON))) r.report = py::loads(*t);
    return r;
}

const Value* area(const Value& rep, const std::string& key) {
    for (const auto& a : rep["areas"].items())
        if (a["key"].str() == key) return &a;
    return nullptr;
}

std::string areaLine(const Outcome& o, const std::string& key) {
    for (const auto& l : o.lines)
        if (l.rfind("area " + key + ":", 0) == 0) return l;
    return "";
}

bool has(const std::string& s, std::string_view n) { return s.find(n) != std::string::npos; }

bool rejected(const Outcome& o, const std::string& rule, const std::string& ident, std::vector<std::string> needles) {
    if (o.exit != 1 || o.contains("release readiness integrity: OK")) return false;
    for (const auto& l : o.lines)
        if (has(l, "[" + rule + "]") && has(l, ident)) {
            for (const auto& n : needles)
                if (!has(l, n)) return false;
            return true;
        }
    return false;
}

void selfTest(Cases& c, const Context& ctx) {
    std::optional<fs::path> keep;
    for (std::size_t i = 0; i + 1 < ctx.args.size(); ++i)
        if (ctx.args[i] == "--keep") keep = pathFromUtf8(ctx.args[i + 1]);
    const Fixture base = makeTemplate();
    const std::string digest = mg::sha256Hex(std::string(kLogBytes));
    // Each case: mutate a copy, materialize it in a temporary tree (and under --keep), run, judge.
    auto plant = [&](const std::string& name, const std::function<void(Fixture&)>& mutate,
                     const std::function<bool(const fs::path&, std::string&)>& judge) {
        Fixture fx = base;
        mutate(fx);
        TempTree t("readiness");
        fx.materialize(t.root());
        if (keep) {
            std::error_code ec;
            fs::remove_all(*keep / name, ec);
            fx.materialize(*keep / pathFromUtf8(name));
        }
        std::string why;
        c.expect(name, judge(t.root(), why), why);
    };
    const auto none = [](Fixture&) {};
    auto verifyRejected = [](std::string rule, std::string ident, std::vector<std::string> needles) {
        return [=](const fs::path& root, std::string& why) {
            const auto r = runMode(root, "verify");
            why = "expected [" + rule + "] " + ident;
            return rejected(r.out, rule, ident, needles);
        };
    };

    // US1 status per area
    plant("all-pass-go-release-hold", none, [](const fs::path& root, std::string& why) {
        const auto r = runMode(root, "verify");
        bool ok = r.out.exit == 0;
        for (const char* k : {"workspace", "provider", "performance", "accessibility", "faults", "journeys", "docs", "ci"})
            ok = ok && has(areaLine(r.out, k), ": go");
        ok = ok && has(areaLine(r.out, "licensing"), ": hold") && r.out.contains("release readiness: go; release: HOLD (OD-4)") &&
             !r.out.contains("release: authorized");
        why = "all-pass tree not go with release HOLD";
        return ok;
    });
    plant("nine-areas-reported", none, [](const fs::path& root, std::string& why) {
        const auto r = runMode(root, "write");
        std::vector<std::string> keys;
        if (r.report)
            for (const auto& a : (*r.report)["areas"].items()) keys.push_back(a["key"].str());
        why = "area keys differ";
        return keys == std::vector<std::string>{"workspace", "provider", "performance", "accessibility", "faults", "journeys",
                                                "docs", "ci", "licensing"};
    });
    plant("pending-feature-pending-area", [](Fixture& fx) { setState(fx.f("MG-560"), "pending", nullptr, true, true); },
          [](const fs::path& root, std::string& why) {
              const auto r = runMode(root, "verify");
              const auto line = areaLine(r.out, "faults");
              why = "faults not pending";
              return r.out.exit == 0 && has(line, ": pending") && has(line, "MG-560") &&
                     r.out.contains("release readiness: pending; release: HOLD (OD-4)");
          });
    plant("failed-feature-no-go",
          [](Fixture& fx) {
              setState(fx.f("MG-330"), "failed", "durability test failed");
              setState(fx.f("MG-331"), "pending");
          },
          [](const fs::path& root, std::string& why) {
              const auto r = runMode(root, "verify");
              const auto line = areaLine(r.out, "workspace");
              why = "workspace not no-go";
              return has(line, ": no-go") && has(line, "MG-330") && r.out.contains("release readiness: no-go; release: HOLD (OD-4)");
          });
    plant("blocked-non-owner-no-go",
          [](Fixture& fx) {
              setState(fx.f("MG-470"), "blocked", "external tool missing");
              setState(fx.f("MG-481"), "blocked", "external tool missing");
          },
          [](const fs::path& root, std::string& why) {
              why = "journeys not no-go";
              return has(areaLine(runMode(root, "verify").out, "journeys"), ": no-go");
          });
    plant("performance-blocker-no-go",
          [](Fixture& fx) {
              fx.put(PERF_MANIFEST, R"({"schema": "mg.performance.gate.manifest.v1", "metrics": [], "blockers": ["No designated reference host: the 16.7 ms target cannot be claimed."]})");
          },
          [](const fs::path& root, std::string& why) {
              const auto r = runMode(root, "verify");
              why = "performance blocker not no-go";
              return has(areaLine(r.out, "performance"), ": no-go") && r.out.contains("No designated reference host");
          });
    plant("ci-refused-no-go",
          [](Fixture& fx) {
              fx.put("docs/lab/engineering/release/ci-verdicts/verify-MG-501-20261201T120000Z.json",
                     R"({"schema": "midigenesis.gate-evidence", "run_id": "20261201T120000Z", "feature": "MG-501", "verdict": "refused", "ci": {"run_id": 2, "conclusion": "failure"}, "findings": ["CI run concluded failure"]})");
          },
          [](const fs::path& root, std::string& why) {
              const auto r = runMode(root, "verify");
              why = "refused CI verdict not no-go";
              return has(areaLine(r.out, "ci"), ": no-go") && r.out.contains("refused");
          });
    plant("older-ci-verdict-not-used",
          [](Fixture& fx) {
              fx.put("docs/lab/engineering/release/ci-verdicts/verify-MG-400-20261130T100000Z.json",
                     R"({"schema": "midigenesis.gate-evidence", "run_id": "20261130T100000Z", "verdict": "refused", "findings": []})");
          },
          [](const fs::path& root, std::string& why) {
              why = "older verdict used";
              return has(areaLine(runMode(root, "verify").out, "ci"), ": go");
          });
    plant("no-ci-verdict-pending", [](Fixture& fx) { fx.drop("docs/lab/engineering/release/ci-verdicts/verify-MG-500-20261201T100000Z.json"); },
          [](const fs::path& root, std::string& why) {
              const auto r = runMode(root, "verify");
              why = "missing CI verdict not pending";
              return has(areaLine(r.out, "ci"), ": pending") && r.out.contains("no recorded CI verdict");
          });
    plant("ci-qt-version-context", none, [](const fs::path& root, std::string& why) {
        const auto r = runMode(root, "write");
        why = "Qt 6.8.3 not in ci context";
        if (!r.report) return false;
        const Value* ci = area(*r.report, "ci");
        if (!ci) return false;
        for (const auto& x : (*ci)["context"].items())
            if (has(x.str(), "6.8.3")) return true;
        return false;
    });
    plant("unknown-area-id-rr1",
          [](Fixture& fx) {
              auto& items = fx.ledger["features"].items();
              items.erase(std::remove_if(items.begin(), items.end(), [](const Value& x) { return x["id"].str() == "MG-551"; }),
                          items.end());
          },
          verifyRejected("RR1", "MG-551", {"not in the ledger"}));
    plant("pass-without-checks-rr2", [](Fixture& fx) { fx.f("MG-541").set("checks", Value::array()); },
          verifyRejected("RR2", "MG-541", {"no checks"}));
    plant("pass-without-native-check-rr2", [](Fixture& fx) { fx.f("MG-541")["checks"].at(0).set("kind", Value::string("mock")); },
          verifyRejected("RR2", "MG-541", {"native"}));
    plant("nonzero-exit-rr2", [](Fixture& fx) { fx.f("MG-541")["checks"].at(0).set("exit_code", Value::integer(1)); },
          verifyRejected("RR2", "MG-541", {"exit code"}));
    plant("changed-log-rr2",
          [](Fixture& fx) { fx.f("MG-541")["checks"].at(0).set("log_sha256", Value::string(std::string(64, '0'))); },
          verifyRejected("RR2", "MG-541", {"digest"}));
    plant("missing-log-rr2",
          [](Fixture& fx) { fx.f("MG-541")["checks"].at(0).set("log", Value::string("")); },
          verifyRejected("RR2", "MG-541", {"missing"}));
    // Owner 2026-12-05: gate evidence is local only; a recorded log absent from this checkout is not a refusal.
    plant("absent-local-log-accepted",
          [](Fixture& fx) { fx.f("MG-541")["checks"].at(0).set("log", Value::string(".autonomy/evidence/none/absent.log")); },
          [](const fs::path& root, std::string& why) {
              why = "absent local evidence log refused";
              return runMode(root, "verify").out.exit == 0;
          });
    plant("pass-without-revision-rr2", [](Fixture& fx) { fx.f("MG-541").set("source_revision", Value()); },
          verifyRejected("RR2", "MG-541", {"source revision"}));
    plant("missing-ledger-input-error", [](Fixture& fx) { fx.drop(LEDGER); }, [](const fs::path& root, std::string& why) {
        why = "missing ledger did not exit 2";
        return runMode(root, "verify").out.exit == 2;
    });
    plant("unreadable-manifest-input-error", [](Fixture& fx) { fx.put(PERF_MANIFEST, "{"); },
          [](const fs::path& root, std::string& why) {
              why = "unreadable manifest did not exit 2";
              return runMode(root, "verify").out.exit == 2;
          });
    // US2 owner-pending
    plant("owner-pending-listed-not-passed",
          [](Fixture& fx) {
              Value rv = Value::object();
              rv.set("state", Value::string("pending"));
              rv.set("scope", Value::string(realGates().at("MG-540")));
              rv.set("evidence", Value::array());
              rv.set("note", Value::string("owner action: Narrator walkthrough"));
              fx.f("MG-540").set("real_validation", rv);
          },
          [](const fs::path& root, std::string& why) {
              const auto r = runMode(root, "verify");
              why = "owner-pending MG-540 not listed as pending";
              bool ok = r.out.exit == 0 && has(areaLine(r.out, "accessibility"), ": go");
              bool line = false;
              for (const auto& l : r.out.lines)
                  if (l.rfind("owner-pending", 0) == 0 && has(l, "MG-540")) line = has(l, "pending") && has(l, "Narrator walkthrough");
              const auto w = runMode(root, "write");
              if (!w.report) return false;
              const Value* acc = area(*w.report, "accessibility");
              const bool listed = acc && (*acc)["owner_pending"].items().size() == 1 &&
                                  (*acc)["owner_pending"].items()[0]["id"].str() == "MG-540";
              return ok && line && listed && (*w.report)["owner_pending"].integer() >= 1 &&
                     !has(py::dumps((*w.report).get("owner_passed", Value::array())), "MG-540");
          });
    plant("real-pass-mock-kind-rr3",
          [](Fixture& fx) {
              const std::string ev = R"({"tool": "scanner"})";
              fx.put(".autonomy/evidence/MG-541/scan.json", ev);
              fx.f("MG-541").set("real_validation", realRv("MG-541", "mock-run", ".autonomy/evidence/MG-541/scan.json",
                                                            mg::sha256Hex(std::string(ev))));
          },
          verifyRejected("RR3", "MG-541", {}));
    plant("real-pass-mock-marker-rr3",
          [](Fixture& fx) {
              const std::string ev = R"({"provider": "mock", "model": "x"})";
              fx.put(".autonomy/evidence/MG-375/real.json", ev);
              fx.f("MG-375").set("real_validation", realRv("MG-375", "real-model", ".autonomy/evidence/MG-375/real.json",
                                                            mg::sha256Hex(std::string(ev))));
          },
          verifyRejected("RR3", "MG-375", {"mock"}));
    plant("real-pass-missing-evidence-rr3",
          [](Fixture& fx) {
              fx.f("MG-375").set("real_validation",
                                 realRv("MG-375", "real-model", "docs/none.json", std::string(64, '0')));
          },
          verifyRejected("RR3", "MG-375", {"missing"}));
    plant("real-pass-changed-evidence-rr3",
          [](Fixture& fx) {
              fx.put(".autonomy/evidence/MG-375/real.json", R"({"provider": "local", "model": "x"})");
              fx.f("MG-375").set("real_validation",
                                 realRv("MG-375", "real-model", ".autonomy/evidence/MG-375/real.json", std::string(64, '1')));
          },
          verifyRejected("RR3", "MG-375", {"digest"}));
    plant("real-pass-real-evidence-accepted",
          [](Fixture& fx) {
              const std::string ev = R"({"provider": "local", "model": "fixture-model"})";
              fx.put(".autonomy/evidence/MG-496/real.json", ev);
              fx.f("MG-496").set("real_validation", realRv("MG-496", "real-model", ".autonomy/evidence/MG-496/real.json",
                                                            mg::sha256Hex(std::string(ev))));
          },
          [](const fs::path& root, std::string& why) {
              why = "real evidence rejected";
              return runMode(root, "verify").out.exit == 0;
          });
    // US3 release hold
    plant("tag-rr4", [](Fixture& fx) { fx.put(".git/refs/tags/v0.1.0", std::string(kRev) + "\n"); },
          verifyRejected("RR4", "v0.1.0", {"tag"}));
    plant("release-candidate-pass-rr4",
          [](Fixture& fx) {
              Value& f = fx.f("MG-135");
              const Value checks = fx.f("MG-005")["checks"];
              f.set("state", Value::string("pass"));
              f.set("blocker", Value());
              f.set("checks", checks);
          },
          verifyRejected("RR4", "MG-135", {"release"}));
    plant("owner-decisions-parsed", none, [](const fs::path& root, std::string& why) {
        const auto w = runMode(root, "write");
        why = "owner decisions differ";
        if (!w.report) return false;
        const Value& r = *w.report;
        std::vector<std::string> open, decided;
        for (const auto& x : r["owner_decisions"]["open"].items()) open.push_back(x["id"].str());
        for (const auto& x : r["owner_decisions"]["decided"].items()) decided.push_back(x["id"].str());
        const Value* lic = area(r, "licensing");
        return open == std::vector<std::string>{"OD-3"} && decided == std::vector<std::string>{"OD-1", "OD-2", "OD-4", "OD-5"} &&
               r["release"]["decision"].str() == "HOLD" && has(r["release"]["reason"].str(), "OD-4") && lic &&
               (*lic)["status"].str() == "hold" && has(py::dumps(*lic), "OD-3");
    });
    plant("wrapped-owner-decision-bullet",
          [](Fixture& fx) {
              fx.put(PACKAGING, py::replaceAll(kPackaging, "completeness: stays open.",
                                               "completeness: confirm the page\n  covers the deployed modules; stays open.\n"
                                               "  Options: ship pages or accept on counsel advice."));
          },
          [](const fs::path& root, std::string& why) {
              const auto w = runMode(root, "write");
              why = "wrapped bullet not joined";
              if (!w.report) return false;
              const auto& open = (*w.report)["owner_decisions"]["open"].items();
              return open.size() == 1 && open[0]["id"].str() == "OD-3" && has(open[0]["text"].str(), "covers the deployed modules");
          });
    plant("missing-packaging-review-input-error", [](Fixture& fx) { fx.drop(PACKAGING); },
          [](const fs::path& root, std::string& why) {
              why = "missing packaging review did not exit 2";
              return runMode(root, "verify").out.exit == 2;
          });
    // US4 committed report
    plant("write-check-and-stale", none, [&base](const fs::path& root, std::string& why) {
        why = "write/check/stale sequence failed";
        if (runMode(root, "write").out.exit != 0) return false;
        const auto ok = runMode(root, "check");
        const auto md = py::readText(root / pathFromUtf8(OUT_MD)).value_or("");
        if (ok.out.exit != 0 || !ok.out.contains("release readiness report: OK") || !has(md, "HOLD")) return false;
        Fixture fx = base;
        setState(fx.f("MG-560"), "pending");
        fx.ledger.set("updated_utc", Value::string("2026-12-02T00:00:00+00:00"));
        writeText(root / pathFromUtf8(LEDGER), py::dumps(fx.ledger, 1));
        const auto st = runMode(root, "check");
        return st.out.exit == 1 && st.out.contains("STALE");
    });
    plant("check-without-report", none, [](const fs::path& root, std::string& why) {
        const auto r = runMode(root, "check");
        why = "check without a report not STALE";
        return r.out.exit == 1 && r.out.contains("STALE");
    });
    // MG-610 Round 4 area
    plant("round4-absent-without-declaration", none, [](const fs::path& root, std::string& why) {
        const auto w = runMode(root, "write");
        why = "round4 area present without declaration";
        return w.report && !area(*w.report, "round4") && (*w.report)["errors"].items().empty();
    });
    plant("round4-present-with-owner-subgates", [](Fixture& fx) { extendRound4(fx, true); },
          [](const fs::path& root, std::string& why) {
              const auto w = runMode(root, "write");
              why = "round4 area wrong";
              if (!w.report) return false;
              const Value* a = area(*w.report, "round4");
              if (!a) return false;
              std::set<std::string> owner;
              for (const auto& x : (*a)["owner_pending"].items()) owner.insert(x["id"].str());
              return (*a)["features"].integer() == 30 && (*a)["status"].str() == "go" &&
                     owner == std::set<std::string>{"MG-607", "MG-608", "MG-609"} && has((*a)["title"].str(), "MG-582..MG-611") &&
                     (*w.report)["release"]["decision"].str() == "HOLD";
          });
    plant("round4-pending-member-pending",
          [](Fixture& fx) {
              extendRound4(fx, true);
              for (const char* id : {"MG-607", "MG-609", "MG-610"}) setState(fx.f(id), "pending", nullptr, true, true);
          },
          [](const fs::path& root, std::string& why) {
              const auto r = runMode(root, "verify");
              const auto line = areaLine(r.out, "round4");
              why = "round4 not pending";
              return r.out.exit == 0 && has(line, ": pending") && has(line, "MG-607, MG-609, MG-610") &&
                     r.out.contains("release readiness: pending; release: HOLD (OD-4)");
          });
    plant("round4-without-amendment-ends-at-610", [](Fixture& fx) { extendRound4(fx, false); },
          [](const fs::path& root, std::string& why) {
              const auto w = runMode(root, "write");
              why = "round4 area without amendment wrong";
              const Value* a = w.report ? area(*w.report, "round4") : nullptr;
              return a && (*a)["features"].integer() == 29 && has((*a)["title"].str(), "MG-582..MG-610");
          });
    // cross-cutting
    plant("report-makes-no-quality-claim", none, [](const fs::path& root, std::string& why) {
        const auto w = runMode(root, "write");
        why = "quality statement missing";
        return w.report && has(asciiLower((*w.report)["quality_claim"].str()), "no claim");
    });
    // The former source scan (no network module, no push/tag/release command) holds by construction: this file has no
    // socket, process or ref-writing API (it reads refs from files only); the portable-tooling scan guards it.
    (void)digest;
}

}  // namespace

MG_REPO_CHECK(release_readiness, "release-readiness",
              "MG-571 release readiness gate: one status per area, release HOLD (was scripts/release_readiness.py)", run,
              selfTest);

}  // namespace mg::repo_check
