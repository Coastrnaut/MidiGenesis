// MG-1083c3 (Round 8, family D): tests/r6/r7/reproduce_check.py (with and without --tracks) and release_check.py, and
// the helpers they imported (tests/r6/pipeline/reproduce/test_reproduce.py, tests/r6/release/test_release.py),
// converted to one C++ program, one case per CTest (evidence.r7_reproduce, evidence.r7_reproduce_tracks,
// evidence.r7_release; same names, labels, timeouts, environment and pass/fail lines).
//
// MG-954/955 (the platform plan): `mg_evidence reproduce` (plain and with --track A|B|C [--causes FILE]) and `mg_evidence release
// assemble|check` against the pre-MG-964 evidence.py (the oracle; its launcher path is printed by
// tests/r6/runner/oracle_evidence.py, which honours MG_R7_ORACLE_RUNNER) on planted pipeline roots from tests/r6/hb:
// E81 and E82 (E86 too for release), the slot binaries recorded as a planted evidence build, one clean run committed as
// results of record, a planted inventory and table spec, the claim table and tables rendered from those results. The
// setup steps (run-all, claims holm/table, tables) run through the oracle, as the old harness did. Both tools run the
// compared commands on the same planted root and arguments. Expected values are hand-written here or are the oracle's
// own outputs. Planted roots only: never the repository checkout, never the sealed evaluation folder. Assertion ids
// RP-/RT-/RL-nnn: the assertion maps in specs/1083c3-mg-1083c3-reproduce-release-family-d-tests-converted/evidence/.
//
//   mg_core_tests r7_repro_harness --case reproduce|tracks|release --mg-evidence EXE --midigenesis EXE
//       --studio-core EXE --python EXE --source DIR
#include "files.h"
#include "hb_evidence.h"
#include "hb_pipeline_root.h"
#include "mg_test_main.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <functional>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string>
#include <system_error>
#include <vector>

namespace {

namespace fs = std::filesystem;
using hb::Bins;
using hb::EvidenceRun;
using hb::PipelineRoot;
using mgh::JsonValue;

const char* const kResults = "docs/lab/engineering/rounds/round6/results";
const char* const kRelease = "docs/lab/engineering/rounds/round6/evidence-release";
const char* const kRecord = "docs/lab/engineering/rounds/round6/evidence-build.json";
const char* const kInventory =
    "# Inventory\n\n### C01 - Planted claim\n\n| Reason | (a) | (b) | (c) | (d) | (e) Type | (f) |\n"
    "|---|---|---|---|---|---|---|\n| R1 | says | does | gap | open | both | - |\n";
// json.dumps(SPEC, indent=2) of test_reproduce.SPEC (insertion order, no trailing newline)
const char* const kSpec = R"({
  "schema": "midigenesis.r6.table_spec.v1",
  "id": "results-summary",
  "title": "Planted summary",
  "entries": "all",
  "columns": [
    {
      "heading": "Entry",
      "field": "id"
    },
    {
      "heading": "Outcome",
      "field": "outcome"
    },
    {
      "heading": "n",
      "field": "n"
    },
    {
      "heading": "Estimate",
      "field": "estimate",
      "places": 3
    }
  ],
  "numbers": [
    "estimate"
  ]
})";

// ------------------------------------------------------------------------------------------------ checks and output
class Ck {
public:
    explicit Ck(std::string name) : name_(std::move(name)) {}
    bool expect(bool cond, const std::string& id, const std::string& what) {
        ++count_;
        if (!cond) {
            ++fails_;
            std::printf("FAIL %s: %s\n", id.c_str(), what.c_str());
            std::fflush(stdout);
        }
        return cond;
    }
    // a precondition the old harness had no check for (it crashed instead): reported, counted once
    bool fail(const std::string& id, const std::string& what) { return expect(false, id, what); }
    int report() const {
        if (fails_ || count_ == 0) {
            std::printf("%s: FAILED (%d of %d checks)\n", name_.c_str(), fails_, count_);
            std::fflush(stdout);
            return 1;
        }
        std::printf("%s: OK (%d checks)\n", name_.c_str(), count_);
        std::fflush(stdout);
        return 0;
    }

private:
    std::string name_;
    int count_ = 0;
    int fails_ = 0;
};

// ------------------------------------------------------------------------------------------------ small helpers
bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}
bool pathExists(const fs::path& p) {
    std::error_code ec;
    return fs::exists(p, ec);
}
std::string lf(std::string s) {
    std::string o;
    o.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i)
        if (!(s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')) o += s[i];
    return o;
}
std::string tailOf(const std::string& s, std::size_t n) { return s.size() > n ? s.substr(s.size() - n) : s; }
std::string readOr(const fs::path& p, const std::string& absent) { return isFile(p) ? hb::readText(p) : absent; }

std::optional<JsonValue> parse(const std::string& text) {
    try {
        return mgh::parseJson(text);
    } catch (const std::exception&) {
        return std::nullopt;
    }
}
JsonValue parseOr(const std::string& text) {  // json.loads(x or b"{}") on a well-formed file; {} otherwise
    auto v = parse(text.empty() ? std::string("{}") : text);
    if (v) return *v;
    JsonValue o;
    o.kind = JsonValue::Kind::Object;
    return o;
}
const JsonValue* path2(const JsonValue& v, const std::string& a, const std::string& b) {
    const auto* x = v.find(a);
    return x ? x->find(b) : nullptr;
}
std::string txt(const JsonValue* v) { return hb::text(v); }

// Python repr() of a double (shortest round-trip digits, fixed between 1e-4 and 1e16, else scientific).
std::string pyRepr(double d) {
    if (std::isnan(d)) return "NaN";
    if (std::isinf(d)) return d < 0 ? "-Infinity" : "Infinity";
    if (d == 0) return std::signbit(d) ? "-0.0" : "0.0";
    char buf[64];
    int p = 1;
    for (; p <= 17; ++p) {
        std::snprintf(buf, sizeof buf, "%.*e", p - 1, d);
        if (std::strtod(buf, nullptr) == d) break;
    }
    std::string s = buf;
    const bool neg = s[0] == '-';
    if (neg) s.erase(0, 1);
    const auto e = s.find('e');
    const int exp = std::stoi(s.substr(e + 1));
    std::string digits;
    for (char c : s.substr(0, e))
        if (c != '.') digits += c;
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    std::string out;
    if (exp >= -4 && exp < 16) {
        if (exp >= 0) {
            std::string ip = digits.substr(0, std::min<std::size_t>(digits.size(), exp + 1));
            while (static_cast<int>(ip.size()) < exp + 1) ip += '0';
            std::string fp = static_cast<int>(digits.size()) > exp + 1 ? digits.substr(exp + 1) : "0";
            out = ip + "." + fp;
        } else {
            out = "0." + std::string(-exp - 1, '0') + digits;
        }
    } else {
        out = digits.substr(0, 1);
        if (digits.size() > 1) out += "." + digits.substr(1);
        char eb[16];
        std::snprintf(eb, sizeof eb, "e%c%02d", exp < 0 ? '-' : '+', std::abs(exp));
        out += eb;
    }
    return (neg ? "-" : "") + out;
}
bool isFloatSpelling(const std::string& t) { return t.find_first_of(".eE") != std::string::npos; }
// Python json.loads then json.dumps spells every float by repr(); integers keep their digits.
void pyNumbers(JsonValue& v) {
    if (v.kind == JsonValue::Kind::Number && isFloatSpelling(v.text)) {
        try {
            v.text = pyRepr(std::stod(v.text));
        } catch (const std::exception&) {
        }
    }
    for (auto& x : v.items) pyNumbers(x);
    for (auto& [k, x] : v.members) pyNumbers(x);
}
// json.dumps(json.loads(x), sort_keys=True) equality form: canonical text with Python float spellings.
std::string pyCanon(JsonValue v) {
    pyNumbers(v);
    return mgh::canonical(v);
}

void editJson(const fs::path& p, const std::function<void(JsonValue&)>& change, bool releaseForm) {
    JsonValue doc = parseOr(hb::readText(p));
    change(doc);
    // test_reproduce.edit_json wrote json.dumps(doc, indent=2); test_release.edit_json added sort_keys and "\n". Both
    // tools read the same edited file, so the byte form of a planted edit is never compared (research R4).
    mgh::writeBytes(p, hb::pyDumps(doc) + (releaseForm ? "\n" : ""));
}

std::string lastLine(const std::string& err) {
    std::string s = lf(err);
    const auto a = s.find_first_not_of(" \t\r\n");
    if (a == std::string::npos) return "";
    const auto b = s.find_last_not_of(" \t\r\n");
    s = s.substr(a, b - a + 1);
    const auto nl = s.rfind('\n');
    return nl == std::string::npos ? s : s.substr(nl + 1);
}

std::map<std::string, std::string> treeHashes(const fs::path& root) {
    std::map<std::string, std::string> m;
    std::error_code ec;
    for (auto it = fs::recursive_directory_iterator(root, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        if (!it->is_regular_file(ec)) continue;
        const auto rel = fs::relative(it->path(), root, ec);
        bool skip = false;
        for (const auto& part : rel) skip = skip || part == ".git" || part == "out" || part == "__pycache__";
        if (!skip) m[rel.generic_string()] = mgh::sha256File(it->path());
    }
    return m;
}

// ------------------------------------------------------------------------------------------------ the two tools
class Tools {
public:
    Tools(const Bins& bins, PipelineRoot& p) : bins_(bins), p_(p) {}

    // tests/r6/runner/oracle_evidence.py prints the launcher of the pre-MG-964 evidence.py (as the CMake drivers use it)
    bool findLauncher(std::string& error) {
        mgh::RunSpec s;
        s.program = bins_.python.string();
        s.args = {"-I", (bins_.source / "tests" / "r6" / "runner" / "oracle_evidence.py").string()};
        s.timeoutSeconds = 600;
        const auto r = mgh::run(s);
        std::string out = lastLine(r.out);
        if (r.exitCode != 0 || out.empty() || !isFile(out)) {
            error = "oracle evidence.py launcher not found: exit " + std::to_string(r.exitCode) + " " +
                    tailOf(r.out + r.err, 300);
            return false;
        }
        launcher_ = out;
        return true;
    }

    // the old `p.run(...)`: python -I <launcher> <args> --root <root> in the planted tmp folder
    EvidenceRun oracle(std::vector<std::string> args) const {
        mgh::RunSpec s;
        s.program = bins_.python.string();
        s.args = {"-I", launcher_.string()};
        s.args.insert(s.args.end(), args.begin(), args.end());
        s.args.push_back("--root");
        s.args.push_back(p_.root().string());
        s.workingDir = p_.tmp().string();
        s.timeoutSeconds = 900;
        return hb::runJson(s);
    }

    // the old `[EXE, verb, *args, --root, root, --python, sys.executable, --runner, RUNNER]` in tmp, after the
    // oracle's bytecode residue under scripts/ is removed (test_reproduce.drop_bytecode)
    EvidenceRun evidence(const std::string& verb, std::vector<std::string> args) const {
        dropBytecode();
        mgh::RunSpec s;
        s.program = bins_.mgEvidence.string();
        s.args = {verb};
        s.args.insert(s.args.end(), args.begin(), args.end());
        for (const auto& x : {std::string("--root"), p_.root().string(), std::string("--python"), bins_.python.string(),
                              std::string("--runner"),
                              (bins_.source / "scripts" / "experiments" / "run_experiment.py").string()})
            s.args.push_back(x);
        s.workingDir = p_.tmp().string();
        s.timeoutSeconds = 900;
        return hb::runJson(s);
    }

    EvidenceRun tool(bool newSide, const std::string& verb, const std::vector<std::string>& args) const {
        if (!newSide) {
            std::vector<std::string> a = {verb};
            a.insert(a.end(), args.begin(), args.end());
            return oracle(a);
        }
        return evidence(verb, args);
    }

    void dropBytecode() const {
        std::vector<fs::path> dirs;
        std::error_code ec;
        const fs::path scripts = p_.root() / "scripts";
        for (auto it = fs::recursive_directory_iterator(scripts, ec); !ec && it != fs::recursive_directory_iterator();
             it.increment(ec))
            if (it->is_directory(ec) && it->path().filename() == "__pycache__") dirs.push_back(it->path());
        std::sort(dirs.rbegin(), dirs.rend());
        for (const auto& d : dirs) fs::remove_all(d, ec);
    }

    // test_reproduce.committed_root: run once (oracle), commit the results and the renders as of record
    fs::path committedRoot(Ck& ck, const std::string& pre, bool withClaims = true) {
        const fs::path run = p_.tmp() / "clean" / "run";
        const auto r = oracle({"run-all", "--bin-root", p_.binRoot().string(), "--out", run.string()});
        ck.expect(r.code() == 0 && r.str("outcome") == "complete", pre + "-S01",
                  "clean run: " + tailOf(r.r.out, 300) + tailOf(r.r.err, 300));
        std::error_code ec;
        std::vector<fs::path> runs;
        for (auto it = fs::directory_iterator(run, ec); !ec && it != fs::directory_iterator(); it.increment(ec))
            if (it->is_directory(ec) && it->path().filename().string().rfind("E-", 0) == 0) runs.push_back(it->path());
        std::sort(runs.begin(), runs.end());
        for (const auto& d : runs)
            for (const char* f : {"result.json", "manifest.json", "result.md"})
                mgh::writeBytes(p_.root() / kResults / d.filename() / f, hb::readText(d / f));
        mgh::writeBytes(p_.root() / kRelease / "table-specs" / "results-summary.json", kSpec);
        if (withClaims) mgh::writeBytes(p_.root() / "docs/lab/round6/inventory.md", kInventory);
        std::vector<std::vector<std::string>> steps = {{"claims", "holm"}};
        if (withClaims) steps.push_back({"claims", "table"});
        steps.push_back({"tables"});
        int n = 2;
        for (const auto& args : steps) {
            const auto x = oracle(args);
            char id[16];
            std::snprintf(id, sizeof id, "-S%02d", n++);
            std::string name;
            for (const auto& a : args) name += (name.empty() ? "" : " ") + a;
            ck.expect(x.code() == 0, pre + id, name + ": " + tailOf(x.r.err, 300));
        }
        p_.commit();
        return run;
    }

    const fs::path& launcher() const { return launcher_; }

private:
    const Bins& bins_;
    PipelineRoot& p_;
    fs::path launcher_;
};

// ================================================================================================ reproduce
const std::regex kRun("\"run\": \"[^\"]*\"");
const std::regex kOut("\"out\": \"[^\"]*\"");

// reproduce_check.norm: `run` blanked, CRLF folded, the timing list dropped, sorted-key form
std::string norm(const std::string& data) {
    const std::string s = std::regex_replace(lf(data), kRun, "\"run\": \"RUN\"");
    auto doc = parse(s);
    if (!doc) return s;
    if (doc->kind == JsonValue::Kind::Object) doc->members.erase("timing");
    return pyCanon(*doc);
}
// reproduce_check.declared: classes.excluded_keys and run_environment left out (MG-769 amendment 001)
std::string declared(const std::string& data) {
    auto doc = parse(data);
    if (!doc || doc->kind != JsonValue::Kind::Object) return data;
    auto c = doc->members.find("classes");
    if (c != doc->members.end() && c->second.kind == JsonValue::Kind::Object) c->second.members.erase("excluded_keys");
    doc->members.erase("run_environment");
    return hb::pyDumps(*doc);
}
std::string normDiff(const std::string& a, const std::string& b) {
    const auto x = parse(a), y = parse(b);
    if (x && y) {
        const auto d = mgh::firstDifference(*x, *y);
        return d ? *d : "same";
    }
    return "old " + tailOf(a, 200) + " new " + tailOf(b, 200);
}

struct Pair {
    EvidenceRun r;
    std::string rep;
};
using Both = std::map<std::string, Pair>;  // "python" (old) and "evidence" (new)

void addEstimate(const fs::path& res, double delta) {
    editJson(
        res,
        [delta](JsonValue& d) {
            auto it = d.members.find("primary");
            if (it == d.members.end()) return;
            auto e = it->second.members.find("estimate");
            if (e == it->second.members.end()) return;
            e->second.text = pyRepr(std::stod(e->second.text) + delta);
        },
        false);
}

class Reproduce {
public:
    Reproduce(Ck& ck, Tools& t, PipelineRoot& p) : ck_(ck), t_(t), p_(p) {}

    // reproduce_check.both: ids base+0 exit equal, +1 want, +2 report, +3 stdout, +4 error line
    Both both(const std::string& name, int id, std::vector<std::string> args, bool out = true,
              std::optional<int> want = std::nullopt) {
        Both res;
        for (const char* tool : {"python", "evidence"}) {
            std::vector<std::string> a = args;
            const fs::path o = p_.tmp() / (name + "-" + tool);
            if (out) {
                a.push_back("--out");
                a.push_back(o.string());
            }
            Pair pr;
            pr.r = t_.tool(std::string(tool) == "evidence", "reproduce", a);
            pr.rep = readOr(o / "reproduce-report.json", "");
            res[tool] = pr;
        }
        const auto& ro = res["python"].r;
        const auto& rn = res["evidence"].r;
        const std::string dO = res["python"].rep, dN = declared(res["evidence"].rep);
        ck_.expect(ro.code() == rn.code(), rid(id), name + ": exit old " + std::to_string(ro.code()) + " new " +
                                                         std::to_string(rn.code()) + ": " + tailOf(rn.r.err, 300));
        if (want)
            ck_.expect(rn.code() == *want, rid(id + 1),
                       name + ": exit " + std::to_string(rn.code()) + ", want " + std::to_string(*want) + ": " +
                           tailOf(rn.r.err, 300));
        ck_.expect(norm(dO) == norm(dN), rid(id + 2), name + ": reports differ: " + normDiff(norm(dO), norm(dN)));
        const auto tl = [](const std::string& d) {
            std::vector<std::string> v;
            if (const auto* ts = parseOr(d).find("timing"))
                for (const auto& x : ts->items) v.push_back(txt(x.find("where")) + " " + txt(x.find("path")));
            std::sort(v.begin(), v.end());
            return v;
        };
        if (tl(dO) != tl(dN))  // informational: the wall-clock part norm() leaves out
            std::printf("%s: timing lists differ (load-dependent, not compared)\n", name.c_str());
        ck_.expect(norm(ro.r.out) == norm(declared(rn.r.out)), rid(id + 3), name + ": stdout differs");
        if (ro.code() != 0 && ro.code() != 2 && ro.code() != 5)
            ck_.expect(lastLine(ro.r.err) == lastLine(rn.r.err), rid(id + 4),
                       name + ": error line old " + tailOf(ro.r.err, 200) + " new " + tailOf(rn.r.err, 200));
        return res;
    }

    void timingListed(const Both& res, int id, const std::string& where, const std::string& path,
                      const std::string& committed) {
        for (const auto& [tool, pr] : res) {
            const JsonValue doc = parseOr(pr.rep);
            std::vector<const JsonValue*> hit;
            if (const auto* ts = doc.find("timing"))
                for (const auto& x : ts->items)
                    if (txt(x.find("where")) == where && txt(x.find("path")) == path) hit.push_back(&x);
            ck_.expect(hit.size() == 1 && txt(hit[0]->find("committed")) == committed && hit[0]->find("rebuilt") &&
                           txt(hit[0]->find("class")) == "timing",
                       rid(id), "timing (" + tool + "): " + where + " " + path + " not listed as planted");
        }
    }

    void main() {
        const auto t0 = std::chrono::steady_clock::now();
        const fs::path clean = t_.committedRoot(ck_, "RP");
        const auto before = treeHashes(p_.root());
        const std::string bin = p_.binRoot().string();
        auto res = both("reproduced", 10, {"--build-dir", bin}, true, 0);
        const JsonValue doc = parseOr(res["evidence"].rep);
        ck_.expect(txt(doc.find("outcome")) == "reproduced" && txt(path2(doc, "compared", "entries")) == "2", "RP-015",
                   "reproduced: " + txt(doc.find("outcome")));
        // the run-of-record guard: three refused output folders, nothing written
        const std::vector<std::pair<std::string, fs::path>> guards = {
            {"results of record", p_.root() / kResults / "E-81" / "x"},
            {"evidence release", p_.root() / kRelease / "tables"},
            {"run folder", clean / "E-81"}};
        int gid = 16;
        for (const auto& [label, out] : guards) {
            const auto r = t_.evidence("reproduce", {"--build-dir", bin, "--out", out.string()});
            ck_.expect(r.code() == 2 && contains(r.r.err, "run of record"), rid(gid),
                       "guard " + label + ": exit " + std::to_string(r.code()) + " " + tailOf(r.r.err, 200));
            ck_.expect(!pathExists(out / "reproduce-report.json") && !pathExists(out / "pipeline"), rid(gid + 1),
                       "guard " + label + ": something was written");
            gid += 2;
        }
        ck_.expect(treeHashes(p_.root()) == before, "RP-022", "a committed file changed");
        // timing and volatile edits only: reproduced, the planted timing values listed by both tools
        const fs::path results = p_.root() / kResults;
        editJson(results / "E-81" / "manifest.json", [](JsonValue& d) {
            d.members["started_utc"] = hb::jstring("2020-01-01T00:00:00Z");
            d.members["wall_ms"] = hb::jnumber("12345");
        }, false);
        editJson(results / "E-82" / "manifest.json",
                 [](JsonValue& d) { d.members["host"] = hb::jstring("planted-host"); }, false);
        p_.commit();
        res = both("timing", 23, {"--build-dir", bin}, true, 0);
        timingListed(res, 28, "E-81/manifest.json", "started_utc", "2020-01-01T00:00:00Z");
        timingListed(res, 29, "E-81/manifest.json", "wall_ms", "12345");
        // run_environment is excluded and reported (MG-769 amendment 001)
        const fs::path man81 = results / "E-81" / "manifest.json";
        const std::string saved81 = hb::readText(man81);
        editJson(man81, [](JsonValue& d) {
            JsonValue env = hb::jobject();
            env.members["compiler"] = hb::jstring("MSVC 19.40 (planted)");
            env.members["python_version"] = hb::jstring("3.11.0");
            d.members["run_environment"] = env;
        }, false);
        p_.commit();
        {
            const fs::path o = p_.tmp() / "environment-evidence";
            const auto r = t_.evidence("reproduce", {"--build-dir", bin, "--out", o.string()});
            const JsonValue rep = parseOr(readOr(o / "reproduce-report.json", "{}"));
            const JsonValue* env = rep.find("run_environment");
            const JsonValue* e81 = nullptr;
            if (env)
                if (const auto* es = env->find("entries"))
                    for (const auto& e : es->items)
                        if (txt(e.find("where")) == "E-81/manifest.json") e81 = &e;
            std::map<std::string, std::pair<std::string, std::string>> got;
            std::string rerunPy;
            bool rerunPyNull = true;
            std::string origCompiler;
            if (e81) {
                if (const auto* ds = e81->find("differs"))
                    for (const auto& d : ds->items) got[txt(d.find("field"))] = {txt(d.find("original")), txt(d.find("rerun"))};
                const auto* rp = path2(*e81, "rerun", "python_version");
                rerunPyNull = !rp || rp->kind == JsonValue::Kind::Null;
                rerunPy = txt(rp);
                origCompiler = txt(path2(*e81, "original", "compiler"));
            }
            const auto gc = got.find("compiler");
            const auto gp = got.find("python_version");
            ck_.expect(r.code() == 0 && env && txt(env->find("class")) == "excluded" && gc != got.end() &&
                           gc->second == std::make_pair(std::string("MSVC 19.40 (planted)"), std::string("<absent>")) &&
                           gp != got.end() && gp->second == std::make_pair(std::string("3.11.0"), rerunPy) &&
                           !rerunPyNull && rerunPy != "3.11.0" && origCompiler == "MSVC 19.40 (planted)",
                       "RP-030", "environment: exit " + std::to_string(r.code()) + " " + tailOf(r.r.err, 200));
        }
        mgh::writeBytes(man81, saved81);
        p_.commit();
        // a planted committed value and a planted table line
        const fs::path resFile = results / "E-81" / "result.json";
        addEstimate(resFile, 2.0);
        p_.commit();
        res = both("value", 31, {"--build-dir", bin}, true, 5);
        addEstimate(resFile, -2.0);
        const fs::path table = p_.root() / kRelease / "tables" / "results-summary.md";
        std::string tt = lf(hb::readText(table));
        if (const auto at1 = tt.find("| 1.000 |"); at1 != std::string::npos) tt.replace(at1, 9, "| 1.001 |");
        mgh::writeBytes(table, tt);
        p_.commit();
        both("table line", 36, {"--build-dir", bin}, true, 5);
        // failures
        both("missing build", 41, {"--build-dir", (p_.tmp() / "no-such-build").string()}, true, 3);
        both("no build-dir", 46, {}, false, 2);
        const fs::path rec = p_.root() / kRecord;
        const std::string saved = hb::readText(rec);
        editJson(rec, [](JsonValue& d) { d.members["source_commit"] = hb::jstring(std::string(40, '0')); }, false);
        p_.commit();
        both("wrong build", 51, {"--build-dir", bin}, true, 5);
        std::error_code ec;
        fs::remove(rec, ec);
        p_.commit();
        both("no record", 56, {"--build-dir", bin}, true, 3);
        mgh::writeBytes(rec, saved);
        p_.commit();
        // planted failing verdict: one changed report byte must be reported
        const std::string data = norm(res["evidence"].rep);
        std::string mutated = data;
        if (const auto at1 = mutated.find("\"differs\""); at1 != std::string::npos) mutated.replace(at1, 9, "\"differS\"");
        ck_.expect(data != mutated, "RP-061", "planted report byte not reported");
        const double secs =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("r7_reproduce: comparison time %.1f s (informational)\n", secs);
    }

private:
    static std::string rid(int n) {
        char b[16];
        std::snprintf(b, sizeof b, "RP-%03d", n);
        return b;
    }
    Ck& ck_;
    Tools& t_;
    PipelineRoot& p_;
};

// ================================================================================================ tracks
// MG-1115: the pinned reproduction rules (tools/evidence/reproduce_track.h), written here again on purpose: a changed pin
// must change this oracle too. The sha256 is that of the committed bytes (a CRLF working copy hashes differently).
const std::string kRulesPath = "docs/lab/paper/v2/reproduction-rules.md";
const std::string kRulesCommit = "01c45bfe0c1d2ee1a04839363761638f4f4ab3c5";
const std::string kRulesSha = "5291a33caf105082dac02b1cc24dc08fd134a3f3464ad32731d7a0bddb6e9a6a";

struct TrackRun {
    EvidenceRun r;
    std::string rep;
    std::optional<JsonValue> doc;
};

const JsonValue* entry(const std::optional<JsonValue>& doc, const std::string& id) {
    if (!doc) return nullptr;
    if (const auto* es = doc->find("entries"))
        for (const auto& e : es->items)
            if (txt(e.find("id")) == id) return &e;
    return nullptr;
}
bool labelOk(const std::optional<JsonValue>& doc, const std::string& label, const std::string& cause) {
    const auto* e = entry(doc, "E81");
    if (!e || txt(e->find("label")) != label) return false;
    const auto cs = hb::strings(e->find("causes"));
    return std::find(cs.begin(), cs.end(), cause) != cs.end();
}
// reproduce_check.small_float: the first float in (0, 1 - 1e-6) by sorted keys (dicts only), else nullopt
std::optional<std::vector<std::string>> smallFloat(const JsonValue& v, std::vector<std::string> path = {}) {
    if (v.kind == JsonValue::Kind::Object) {
        for (const auto& [k, x] : v.members) {  // std::map: sorted keys
            auto p = path;
            p.push_back(k);
            if (auto got = smallFloat(x, p)) return got;
        }
    } else if (v.kind == JsonValue::Kind::Number && isFloatSpelling(v.text)) {
        const double d = std::stod(v.text);
        if (d > 0.0 && d < 1.0 - 1e-6 && !path.empty()) return path;
    }
    return std::nullopt;
}
JsonValue* at(JsonValue& doc, const std::vector<std::string>& path) {  // the parent of path's last key
    JsonValue* v = &doc;
    for (std::size_t i = 0; i + 1 < path.size(); ++i) {
        auto it = v->members.find(path[i]);
        if (it == v->members.end()) return nullptr;
        v = &it->second;
    }
    return v;
}

class Tracks {
public:
    Tracks(Ck& ck, Tools& t, PipelineRoot& p, fs::path source) : ck_(ck), t_(t), p_(p), source_(std::move(source)) {}

    TrackRun trackRun(const std::string& name, const std::string& track = "", const fs::path& causes = {}) {
        const fs::path out = p_.tmp() / name;
        std::vector<std::string> a = {"--build-dir", p_.binRoot().string(), "--out", out.string()};
        if (!track.empty()) a.insert(a.end(), {"--track", track});
        if (!track.empty() && !rules_.empty()) a.insert(a.end(), {"--rules-file", rules_.string()});
        if (!causes.empty()) a.insert(a.end(), {"--causes", causes.string()});
        TrackRun tr;
        tr.r = t_.evidence("reproduce", a);
        tr.rep = readOr(out / "reproduce-report.json", "");
        if (isFile(out / "reproduce-track.json")) tr.doc = parse(lf(hb::readText(out / "reproduce-track.json")));
        return tr;
    }

    // reproduce_check.track_case: ids base, base+1, base+2 per track (label, exit, E82)
    std::optional<JsonValue> trackCase(const std::string& name, int id, const std::function<void()>& edit,
                                       const std::function<void()>& undo, const std::string& label,
                                       const std::string& cause, const std::vector<std::string>& tracks,
                                       const fs::path& causes = {}, int wantExit = 5) {
        edit();
        p_.commit();
        std::optional<JsonValue> doc;
        for (const auto& tr : tracks) {
            const auto run = trackRun(name + "-" + tr, tr, causes);
            doc = run.doc;
            const auto* e = entry(doc, "E81");
            ck_.expect(labelOk(doc, label, cause), rid(id),
                       name + " (Track " + tr + "): label " + (e ? txt(e->find("label")) : "None") + ", want " + label +
                           " " + cause + ": " + tailOf(run.r.r.err, 300));
            ck_.expect(run.r.code() == wantExit, rid(id + 1),
                       name + " (Track " + tr + "): exit " + std::to_string(run.r.code()) + ", want " +
                           std::to_string(wantExit));
            if (label != "reproduced") {
                const auto* e82 = entry(doc, "E82");
                ck_.expect(e82 && txt(e82->find("label")) == "reproduced", rid(id + 2),
                           name + " (Track " + tr + "): E82 not reproduced");
            }
        }
        undo();
        p_.commit();
        return doc;
    }

    static bool rulesOk(const std::optional<JsonValue>& doc) {
        return doc && txt(path2(*doc, "rules", "path")) == kRulesPath &&
               txt(path2(*doc, "rules", "commit")) == kRulesCommit && txt(path2(*doc, "rules", "sha256")) == kRulesSha;
    }

    // MG-1115: refusals of the rules pin, then the git object route with a different working-tree rules file.
    void rulesPin() {
        const fs::path good = rules_, bad = p_.tmp() / "rules-changed.bin";
        mgh::writeBytes(bad, mgh::readBytes(good) + "one more line\n");
        const auto refused = [&](const TrackRun& t) {
            return t.r.code() == 5 && contains(t.r.r.err, "reproduction rules pin " + kRulesCommit + ":" + kRulesPath) && !t.doc;
        };
        rules_ = bad;
        const auto changed = trackRun("rules-changed", "B");
        ck_.expect(refused(changed) && contains(changed.r.r.err, mgh::sha256Hex(mgh::readBytes(bad))), "RT-071",
                   "changed rules bytes: exit " + std::to_string(changed.r.code()) + " " + tailOf(changed.r.r.err, 300));
        rules_.clear();  // the planted root's own repository has no such commit; its working-tree file is never read
        mgh::writeBytes(p_.root() / kRulesPath, mgh::readBytes(good));
        const auto absent = trackRun("rules-absent", "B");
        ck_.expect(refused(absent) && contains(absent.r.r.err, "--rules-file"), "RT-072",
                   "absent commit: exit " + std::to_string(absent.r.code()) + " " + tailOf(absent.r.r.err, 300));
        // the repository's object store added as an alternate: the object is found, the changed working-tree file is not read
        std::string common = p_.git({"-C", source_.string(), "rev-parse", "--path-format=absolute", "--git-common-dir"}).out;
        while (!common.empty() && (common.back() == '\n' || common.back() == '\r')) common.pop_back();
        mgh::writeBytes(p_.root() / ".git" / "objects" / "info" / "alternates", common + "/objects\n");
        // the different rules file is committed: run-all re-runs the entries only in a clean tree (an untracked file
        // reads as uncommitted changes, so E81 and E82 would come back not_run and the report would differ)
        mgh::writeBytes(p_.root() / kRulesPath, "other rules\n");
        p_.commit("planted: a different rules file in the tree");
        const auto object = trackRun("rules-object", "B");
        ck_.expect(object.r.code() == 0 && rulesOk(object.doc), "RT-073",
                   "git object: exit " + std::to_string(object.r.code()) + " " + tailOf(object.r.r.err, 300));
        std::error_code ec;
        fs::remove(p_.root() / ".git" / "objects" / "info" / "alternates", ec);
        fs::remove(p_.root() / kRulesPath, ec);
        p_.commit("planted: the rules file removed again");
        rules_ = good;
        const auto alone = t_.evidence("reproduce", {"--build-dir", p_.binRoot().string(), "--out",
                                                     (p_.tmp() / "rules-alone").string(), "--rules-file", good.string()});
        ck_.expect(alone.code() == 2, "RT-074", "--rules-file without --track: exit " + std::to_string(alone.code()));
    }

    void main() {
        t_.committedRoot(ck_, "RT");
        const auto pinned = p_.git({"-C", source_.string(), "show", kRulesCommit + ":" + kRulesPath});
        if (!ck_.expect(pinned.exitCode == 0 && mgh::sha256Hex(pinned.out) == kRulesSha, "RT-070",
                        "the pinned rules are not in the source repository: " + tailOf(pinned.err, 200)))
            return;
        rules_ = p_.tmp() / "rules-pinned.bin";
        mgh::writeBytes(rules_, pinned.out);
        const fs::path resFile = p_.root() / kResults / "E-81" / "result.json";
        const fs::path manFile = p_.root() / kResults / "E-81" / "manifest.json";
        const std::string savedRes = hb::readText(resFile), savedMan = hb::readText(manFile);
        const auto restore = [&] {
            mgh::writeBytes(resFile, savedRes);
            mgh::writeBytes(manFile, savedMan);
        };
        // no difference: every entry reproduced under A, B and C; the report byte-equal with and without --track
        const auto r0 = trackRun("plain");
        int id = 10;
        for (const std::string tr : {"A", "B", "C"}) {
            const auto t = trackRun("clean-" + tr, tr);
            ck_.expect(t.r.code() == 0 && t.doc && txt(path2(*t.doc, "counts", "reproduced")) == "2" &&
                           txt(t.doc->find("schema")) == "midigenesis.r7.reproduce_track.v2" && rulesOk(t.doc) &&
                           txt(t.doc->find("track")) == tr,
                       rid(id), "clean Track " + tr + ": exit " + std::to_string(t.r.code()) + " " + tailOf(t.r.r.err, 300));
            ck_.expect(norm(t.rep) == norm(r0.rep) && norm(t.r.r.out) == norm(r0.r.r.out), rid(id + 1),
                       "clean Track " + tr + ": reproduce-report.json or stdout differs with --track");
            ck_.expect(t.doc && txt(t.doc->find("report_sha256")) == mgh::sha256Hex(t.rep), rid(id + 2),
                       "Track " + tr + ": report_sha256");
            id += 3;
        }
        rulesPin();
        const JsonValue res = parseOr(savedRes);
        const std::vector<std::string> fpath = smallFloat(res).value_or(std::vector<std::string>{"primary", "estimate"});
        double base = 0.0;
        {
            JsonValue copy = res;
            if (JsonValue* parent = at(copy, fpath)) {
                auto it = parent->members.find(fpath.back());
                if (it != parent->members.end()) base = std::stod(it->second.text);
            }
        }
        const auto setFloat = [&](double delta) {
            return [&, delta] {
                editJson(resFile, [&](JsonValue& d) {
                    if (JsonValue* parent = at(d, fpath)) {
                        JsonValue n;
                        n.kind = JsonValue::Kind::Number;
                        n.text = pyRepr(base + delta);
                        parent->members[fpath.back()] = n;
                    }
                }, false);
            };
        };
        // 1. within the class tolerance under B; 3. the same change under A and C fails
        trackCase("within tolerance", 20, setFloat(5e-10), restore, "reproduced_within_tolerance", "float_order", {"B"},
                  {}, 0);
        trackCase("within tolerance, identical required", 23, setFloat(5e-10), restore, "failed", "unexplained",
                  {"A", "C"});
        // 2. outside the tolerance under B
        trackCase("outside tolerance", 26, setFloat(0.25), restore, "failed", "unexplained", {"B"});
        // 4. a changed category
        trackCase("changed category", 29,
                  [&] {
                      editJson(resFile, [](JsonValue& d) {
                          const auto* o = d.find("outcome");
                          d.members["outcome"] = hb::jstring((o && o->kind != JsonValue::Kind::Null ? txt(o) : "None") +
                                                             "-planted");
                      }, false);
                  },
                  restore, "failed", "unexplained", {"A", "B", "C"});
        // 5. a changed manifest input hash
        const JsonValue man = parseOr(savedMan);
        std::string hkey = "planted_input_sha256";
        for (const auto& [k, v] : man.members)
            if (k.size() > 7 && k.compare(k.size() - 7, 7, "_sha256") == 0 && k != "manifest_sha256" &&
                k != "envelope_sha256" && k != "binary_sha256_informational" && v.kind == JsonValue::Kind::String) {
                hkey = k;
                break;
            }
        trackCase("changed input hash", 32,
                  [&] { editJson(manFile, [&](JsonValue& d) { d.members[hkey] = hb::jstring(std::string(64, '0')); }, false); },
                  restore, "failed", "input_drift", {"B"});
        {
            const auto t = trackRun("input-note", "B");
            const auto* e = entry(t.doc, "E81");
            ck_.expect(e && txt(e->find("label")) == "reproduced", "RT-035", "after the input hash case");
        }
        // 6. library_unspecified named in a cause file: not reproduced, never a pass
        const std::string where = "E-81/result.json";
        std::string dotted;
        for (const auto& k : fpath) dotted += (dotted.empty() ? "" : ".") + k;
        const fs::path causes = p_.tmp() / "causes.json";
        const auto writeCauses = [&](const std::string& cause, const std::string& note) {
            // json.dumps({...}) default separators, insertion order (byte form not compared)
            mgh::writeBytes(causes, "{\"schema\": \"mg.evidence.equiv.causes/1\", \"causes\": [{\"file\": \"" + where +
                                        "\", \"path\": \"" + dotted + "\", \"cause\": \"" + cause + "\", \"note\": \"" +
                                        note + "\"}]}");
        };
        writeCauses("library_unspecified", "std::sort of equal keys in the planted analysis");
        const auto libDoc = trackCase("library_unspecified", 36, setFloat(0.25), restore, "not_reproduced",
                                      "library_unspecified", {"A", "B"}, causes);
        // refusals: --track outside A/B/C and --causes without --track (2), cause-file rules (5)
        const std::vector<std::tuple<std::string, std::vector<std::string>, int>> refusals = {
            {"track D", {"--track", "D"}, 2}, {"causes alone", {"--causes", causes.string()}, 2}};
        id = 39;
        for (const auto& [label, args, want] : refusals) {
            std::string dir = label;
            std::replace(dir.begin(), dir.end(), ' ', '-');
            std::vector<std::string> a = {"--build-dir", p_.binRoot().string(), "--out", (p_.tmp() / dir).string()};
            a.insert(a.end(), args.begin(), args.end());
            const auto r = t_.evidence("reproduce", a);
            ck_.expect(r.code() == want, rid(id++), label + ": exit " + std::to_string(r.code()) + ", want " +
                                                         std::to_string(want) + ": " + tailOf(r.r.err, 200));
        }
        const std::vector<std::tuple<std::string, std::string, std::string, std::string>> rules = {
            {"toolchain_version under B", "toolchain_version", "x", "B"},
            {"library_unspecified without the call", "library_unspecified", "", "B"},
            {"float_order in a cause file", "float_order", "x", "B"}};
        for (const auto& [label, cause, note, tr] : rules) {
            writeCauses(cause, note);
            const auto t = trackRun("bad-" + cause + tr, tr, causes);
            ck_.expect(t.r.code() == 5 && (contains(t.r.r.err, dotted) || cause == "float_order"), rid(id++),
                       label + ": exit " + std::to_string(t.r.code()) + " " + tailOf(t.r.r.err, 200));
        }
        // planted failing verdict: the real library_unspecified document relabelled as a pass must fail the check
        std::optional<JsonValue> bad = libDoc;
        if (bad)
            if (auto es = bad->members.find("entries"); es != bad->members.end())
                for (auto& e : es->second.items)
                    if (txt(e.find("id")) == "E81") e.members["label"] = hb::jstring("reproduced");
        ck_.expect(libDoc && labelOk(libDoc, "not_reproduced", "library_unspecified") &&
                       !labelOk(bad, "not_reproduced", "library_unspecified"),
                   rid(id), "planted failing verdict not caught");
    }

private:
    static std::string rid(int n) {
        char b[16];
        std::snprintf(b, sizeof b, "RT-%03d", n);
        return b;
    }
    Ck& ck_;
    Tools& t_;
    PipelineRoot& p_;
    fs::path source_;
    fs::path rules_;  // the pinned bytes given to every --track run
};

// ================================================================================================ release
// release_check.cnorm: the citation step's exit and error and the citations block's reason and exit blanked
void blankCitations(JsonValue& v) {
    if (v.kind == JsonValue::Kind::Object) {
        if (txt(v.find("name")) == "citations") {
            v.members["exit"] = hb::jstring("X");
            v.members["error"] = hb::jstring("X");
        }
        auto c = v.members.find("citations");
        if (c != v.members.end() && c->second.kind == JsonValue::Kind::Object)
            for (const char* k : {"reason", "exit"})
                if (c->second.members.count(k)) c->second.members[k] = hb::jstring("X");
        for (auto& [k, x] : v.members) blankCitations(x);
    } else if (v.kind == JsonValue::Kind::Array) {
        for (auto& x : v.items) blankCitations(x);
    }
}
// MG-1247 declared C++-only differences: the manifest's and the check report's `licences` map, the licence defects
// and the README "## Licence classes" section (evidence.py, the pinned old side, writes none of them).
std::string cnorm(const std::string& data) {
    auto doc = parse(data);
    if (!doc) return data;
    blankCitations(*doc);
    if (doc->kind == JsonValue::Kind::Object) {
        doc->members.erase("licences");
        auto d = doc->members.find("defects");
        if (d != doc->members.end() && d->second.kind == JsonValue::Kind::Array) {
            auto& it = d->second.items;
            it.erase(std::remove_if(it.begin(), it.end(),
                                    [](const JsonValue& x) { return txt(x.find("code")).rfind("licence_", 0) == 0; }),
                     it.end());
            if (it.empty() && txt(doc->find("outcome")) == "defects") doc->members["outcome"] = hb::jstring("verified");
        }
    }
    return pyCanon(*doc);
}
std::string withoutLicenceSection(const std::string& readme) {
    const std::string head = "## Licence classes\n", next = "## Findings for the research lead";
    const std::size_t a = readme.find(head);
    if (a == std::string::npos) return readme;
    const std::size_t b = readme.find(next, a);
    return readme.substr(0, a) + (b == std::string::npos ? std::string() : readme.substr(b));
}
std::string outNorm(const std::string& out) {
    return cnorm(std::regex_replace(lf(out), kOut, "\"out\": \"OUT\""));
}
// (outcome, entries, [(name, exit or X)], run.mode) of a release manifest
std::string view(const JsonValue& m) {
    JsonValue v;
    v.kind = JsonValue::Kind::Array;
    const auto* o = m.find("outcome");
    v.items.push_back(o ? *o : JsonValue());
    const auto* e = m.find("entries");
    v.items.push_back(e ? *e : JsonValue());
    JsonValue steps;
    steps.kind = JsonValue::Kind::Array;
    if (const auto* ss = m.find("steps"))
        for (const auto& s : ss->items) {
            JsonValue pair;
            pair.kind = JsonValue::Kind::Array;
            const auto* n = s.find("name");
            pair.items.push_back(n ? *n : JsonValue());
            if (txt(n) == "citations") pair.items.push_back(hb::jstring("X"));
            else pair.items.push_back(s.find("exit") ? *s.find("exit") : JsonValue());
            steps.items.push_back(pair);
        }
    v.items.push_back(steps);
    const auto* mode = path2(m, "run", "mode");
    v.items.push_back(mode ? *mode : JsonValue());
    return pyCanon(v);
}
JsonValue readManifest(const fs::path& p) { return isFile(p) ? parseOr(lf(hb::readText(p))) : parseOr("{}"); }

class Release {
public:
    Release(Ck& ck, Tools& t, PipelineRoot& p) : ck_(ck), t_(t), p_(p) {}

    // release_check.same_proc: ids base exit equal, +1 want, +2 stdout, +3 error line. `defects`: the release check lists
    // defects; the frozen evidence.py ends with 0 there, mg_evidence with 5 since MG-5170 (a declared difference).
    void sameProc(const std::string& name, int id, const EvidenceRun& ro, const EvidenceRun& rn,
                  std::optional<int> want = std::nullopt, bool defects = false) {
        ck_.expect(defects ? ro.code() == 0 && rn.code() == 5 : ro.code() == rn.code(), rid(id), name + ": exit old " + std::to_string(ro.code()) + " new " +
                                                        std::to_string(rn.code()) + ": " + tailOf(rn.r.err, 300));
        if (want)
            ck_.expect(rn.code() == *want, rid(id + 1),
                       name + ": exit " + std::to_string(rn.code()) + ", want " + std::to_string(*want) + ": " +
                           tailOf(rn.r.err, 300));
        const std::string so = outNorm(ro.r.out), sn = outNorm(rn.r.out);
        ck_.expect(so == sn, rid(id + 2), name + ": stdout differs: " + normDiff(so, sn));
        if (ro.code() != 0 && ro.code() != 2)
            ck_.expect(lastLine(ro.r.err) == lastLine(rn.r.err), rid(id + 3),
                       name + ": error line old " + tailOf(ro.r.err, 200) + " new " + tailOf(rn.r.err, 200));
    }
    std::pair<EvidenceRun, EvidenceRun> both(const std::string& name, int id, const std::vector<std::string>& args,
                                             std::optional<int> want = std::nullopt, bool defects = false) {
        auto ro = t_.tool(false, "release", args);
        auto rn = t_.tool(true, "release", args);
        sameProc(name, id, ro, rn, want, defects);
        return {ro, rn};
    }
    std::string refs() { return p_.git({"show-ref"}).out; }

    void main() {
        const fs::path run = t_.committedRoot(ck_, "RL");
        // test_release.planted: the planted manuscript with one marked table region
        const std::string frag = hb::readText(p_.root() / kRelease / "tables" / "results-summary.md");
        mgh::writeBytes(p_.root() / "docs/lab/paper/manuscript.md", "# Planted manuscript\n\n## Results\n\n" + lf(frag));
        p_.commit();
        const std::string before = refs();
        const std::map<std::string, fs::path> outs = {{"python", p_.tmp() / "rel-python"},
                                                      {"evidence", p_.tmp() / "rel-evidence"}};
        const auto ro = t_.tool(false, "release", {"assemble", "--run", run.string(), "--out", outs.at("python").string()});
        const auto rn = t_.tool(true, "release", {"assemble", "--run", run.string(), "--out", outs.at("evidence").string()});
        sameProc("assemble --run", 10, ro, rn, 0);
        const JsonValue mo = readManifest(outs.at("python") / "release-manifest.json");
        const JsonValue mn = readManifest(outs.at("evidence") / "release-manifest.json");
        std::vector<std::string> names = {"release-manifest.json", "README.md"};
        std::vector<std::string> lo, ln;
        if (const auto* o = mo.find("outputs"))
            for (const auto& [k, v] : o->members) lo.push_back(k);
        if (const auto* o = mn.find("outputs"))
            for (const auto& [k, v] : o->members) ln.push_back(k);
        names.insert(names.end(), lo.begin(), lo.end());
        for (const auto& n : names) {
            std::string bo = readOr(outs.at("python") / n, "<absent>"), bn = readOr(outs.at("evidence") / n, "<absent>");
            if (n == "release-manifest.json") {
                bo = cnorm(bo);
                bn = cnorm(bn);
            }
            if (n == "README.md") bn = withoutLicenceSection(lf(bn)), bo = lf(bo);
            ck_.expect(bo == bn, "RL-014", "assemble --run: " + n + " differs");
        }
        ck_.expect(lo == ln, "RL-015", "assemble --run: output lists differ");
        // --dev-bin: one pipeline per tool; the stamp, the bundle bytes and the outputs hashing them are volatile
        const std::string dev = p_.devBin().string();
        const auto dvo = t_.tool(false, "release", {"assemble", "--dev-bin", dev, "--out", (p_.tmp() / "dev-python").string()});
        const auto dvn = t_.tool(true, "release", {"assemble", "--dev-bin", dev, "--out", (p_.tmp() / "dev-evidence").string()});
        ck_.expect(dvo.code() == 0 && dvn.code() == 0, "RL-016",
                   "assemble --dev-bin: exit " + std::to_string(dvo.code()) + " " + std::to_string(dvn.code()) + " " +
                       tailOf(dvn.r.err, 300));
        const JsonValue mdo = readManifest(p_.tmp() / "dev-python" / "release-manifest.json");
        const JsonValue mdn = readManifest(p_.tmp() / "dev-evidence" / "release-manifest.json");
        const std::string vo = view(mdo), vn = view(mdn);
        ck_.expect(vo == vn, "RL-017", "assemble --dev-bin: manifests differ: " + vo + " vs " + vn);
        {
            const auto* ss = mdn.find("steps");
            const bool first = ss && !ss->items.empty() && txt(ss->items[0].find("name")) == "run-all" &&
                               txt(ss->items[0].find("exit")) == "0";
            ck_.expect(first, "RL-018", "assemble --dev-bin: run-all step");
        }
        // MAC-TEST-037b/c: the work folder out/r6-release/<UTC second> planted non-empty for the next 10 minutes
        const fs::path work = p_.root() / "out" / "r6-release";
        std::error_code ec;
        fs::remove_all(work, ec);
        const std::time_t now = std::time(nullptr);
        std::vector<fs::path> planted;
        for (int i = 0; i < 600; ++i) {
            const std::time_t t = now + i;
            std::tm tm{};
#ifdef _WIN32
            gmtime_s(&tm, &t);
#else
            gmtime_r(&t, &tm);
#endif
            char stamp[32];
            std::strftime(stamp, sizeof stamp, "%Y%m%dT%H%M%SZ", &tm);
            const fs::path d = work / stamp / "pipeline";
            mgh::writeBytes(d / "planted.txt", "planted\n");
            planted.push_back(d);
        }
        const auto tk = t_.tool(true, "release", {"assemble", "--dev-bin", dev, "--out", (p_.tmp() / "taken-evidence").string()});
        const std::string vt = view(readManifest(p_.tmp() / "taken-evidence" / "release-manifest.json"));
        ck_.expect(tk.code() == 0, "RL-019", "taken stamp: exit " + std::to_string(tk.code()) + " " + tailOf(tk.r.err, 300));
        ck_.expect(vt == vo, "RL-020", "taken stamp: manifest differs from the oracle's: " + vt + " != " + vo);
        std::vector<std::string> touched;
        for (const auto& d : planted) {
            std::vector<std::string> names2;
            for (auto it = fs::directory_iterator(d, ec); !ec && it != fs::directory_iterator(); it.increment(ec))
                names2.push_back(it->path().filename().string());
            if (names2 != std::vector<std::string>{"planted.txt"}) touched.push_back(d.string());
        }
        ck_.expect(touched.empty(), "RL-021", "taken stamp: wrote into a planted pipeline folder: " +
                                                  (touched.empty() ? std::string() : touched[0]));
        fs::remove_all(work, ec);
        // planted assemble failures
        fs::create_directories(p_.tmp() / "no-summary", ec);
        both("no summary", 22, {"assemble", "--run", (p_.tmp() / "no-summary").string(), "--out", (p_.tmp() / "x1").string()}, 0);
        mgh::writeBytes(p_.tmp() / "no-bundle" / "summary.json",
                        R"({"outcome": "run_failed", "mode": "dev", "entries": []})");
        both("no bundle", 26, {"assemble", "--run", (p_.tmp() / "no-bundle").string(), "--out", (p_.tmp() / "x2").string()}, 0);
        both("two sources", 30, {"assemble", "--run", run.string(), "--dev-bin", dev}, 2);
        both("out under the paper", 34,
             {"assemble", "--run", run.string(), "--out", (p_.root() / "docs/lab/paper/x").string()}, 2);
        both("missing run folder", 38, {"assemble", "--run", (p_.tmp() / "absent").string()}, 3);
        // planted check cases on copies of the assembled release (MG-1247: the mg_evidence one, which carries the
        // licence map; evidence.py's check ignores the map, so the intact copy verifies on both)
        const fs::path base = outs.at("evidence");
        const auto editM = [](const fs::path& f, const std::function<void(JsonValue&)>& c) { editJson(f, c, true); };
        const std::vector<std::pair<std::string, std::function<void(const fs::path&)>>> cases = {
            {"intact", [](const fs::path&) {}},
            {"missing output",
             [](const fs::path& d) {
                 std::error_code e;
                 fs::remove(d / "tables" / "results-summary.md", e);
             }},
            {"altered output byte",
             [](const fs::path& d) { mgh::writeBytes(d / "claim-table.md", hb::readText(d / "claim-table.md") + "x"); }},
            {"missing entry",
             [&](const fs::path& d) {
                 editM(d / "release-manifest.json", [](JsonValue& m) {
                     auto& es = m.members["entries"].items;
                     if (!es.empty()) es.erase(es.begin());
                 });
             }},
            {"unregistered entry",
             [&](const fs::path& d) {
                 editM(d / "release-manifest.json", [](JsonValue& m) {
                     auto& es = m.members["entries"].items;
                     if (es.empty()) return;
                     JsonValue x = es.front();
                     x.members["id"] = hb::jstring("E99");
                     es.push_back(x);
                 });
             }},
            {"bundle hash",
             [&](const fs::path& d) {
                 editM(d / "release-manifest.json",
                       [](JsonValue& m) { m.members["bundle"].members["sha256"] = hb::jstring(std::string(64, '0')); });
             }},
            {"claim status",
             [&](const fs::path& d) {
                 editM(d / "claim-table.json", [](JsonValue& c) {
                     for (auto& x : c.members["reasons"].items) x.members["after"] = hb::jstring("newly backed");
                 });
             }},
        };
        int id = 42;
        for (const auto& [name, plant] : cases) {
            std::string dir = "check-" + name;
            std::replace(dir.begin(), dir.end(), ' ', '-');
            const fs::path d = p_.tmp() / dir;
            fs::copy(base, d, fs::copy_options::recursive, ec);
            plant(d);
            const auto pr = both("check " + name, id,
                                 {"check", "--release", d.string(), "--bundle", (run / "bundle.zip").string()},
                                 name == "intact" ? 0 : 5, name != "intact");
            ck_.expect((pr.second.str("outcome") == "verified") == (name == "intact"), rid(id + 4),
                       "check " + name + ": outcome " + pr.second.str("outcome"));
            id += 5;
        }
        both("check without manifest", 77, {"check", "--release", (p_.tmp() / "nothing").string()}, 3);
        ck_.expect(refs() == before, "RL-081", "the planted root's refs changed");
        // planted failing verdict: one changed manifest byte must be reported
        const std::string data = hb::readText(outs.at("evidence") / "release-manifest.json");
        std::string mutated = data;
        if (const auto at1 = mutated.find("\"schema\""); at1 != std::string::npos) mutated.replace(at1, 8, "\"schemA\"");
        ck_.expect(data != mutated, "RL-082", "planted manifest byte not reported");
        licences(run, base);
    }

    // MG-1247: licence classes, on mg_evidence only (C++-only behaviour). RL-083.. .
    void licences(const fs::path& run, const fs::path& base) {
        std::error_code ec;
        // three kinds: a render and a model output planted in the out folder before assembly
        const fs::path three = p_.tmp() / "three-evidence";
        mgh::writeBytes(three / "renders" / "take.wav", "RIFF planted render\n");
        mgh::writeBytes(three / "model-outputs" / "reply.json", "{\"planted\": true}\n");
        const auto as = t_.tool(true, "release", {"assemble", "--run", run.string(), "--out", three.string()});
        ck_.expect(as.code() == 0, "RL-083", "three kinds: assemble exit " + std::to_string(as.code()) + " " + tailOf(as.r.err, 300));
        const JsonValue m3 = readManifest(three / "release-manifest.json");
        const auto cls = [&](const std::string& f) { return txt(path2(m3, "licences", f)); };
        ck_.expect(cls("renders/take.wav") == "soundfont_render" && cls("model-outputs/reply.json") == "model_output" &&
                       cls("claim-table.md") == "code_mit",
                   "RL-084", "three kinds: classes " + cls("renders/take.wav") + " " + cls("model-outputs/reply.json") +
                                 " " + cls("claim-table.md"));
        const auto c3 = t_.tool(true, "release", {"check", "--release", three.string(), "--bundle", (run / "bundle.zip").string()});
        std::set<std::string> listed;
        if (c3.hasDoc)
            if (const auto* l = c3.doc.find("licences"))
                for (const auto& [k, v] : l->members) listed.insert(txt(&v));
        ck_.expect(c3.str("outcome") == "verified" && listed.size() == 3, "RL-085",
                   "three kinds: check " + c3.str("outcome") + ", " + std::to_string(listed.size()) + " classes listed");
        const std::string readme = lf(readOr(three / "README.md", ""));
        ck_.expect(readme.find("## Licence classes\n") != std::string::npos &&
                       readme.find("- `soundfont_render`: ") != std::string::npos,
                   "RL-086", "README has no licence classes section");
        // planted licence defects: each gives exactly its code and outcome defects (exit 5, MG-5170)
        const auto editM = [](const fs::path& f, const std::function<void(JsonValue&)>& c) { editJson(f, c, true); };
        const auto first = [](JsonValue& m) -> std::string {
            const auto* o = m.find("outputs");
            return o && !o->members.empty() ? o->members.begin()->first : std::string();
        };
        struct Case {
            std::string name, code;
            std::function<void(const fs::path&)> plant;
        };
        const std::vector<Case> cases = {
            {"missing class", "licence_missing",
             [&](const fs::path& d) { editM(d / "release-manifest.json", [&](JsonValue& m) { m.members["licences"].members.erase(first(m)); }); }},
            {"unknown class", "licence_unknown",
             [&](const fs::path& d) {
                 editM(d / "release-manifest.json", [&](JsonValue& m) { m.members["licences"].members[first(m)] = hb::jstring("cc_by"); });
             }},
            {"extra entry", "licence_extra",
             [&](const fs::path& d) {
                 editM(d / "release-manifest.json", [](JsonValue& m) { m.members["licences"].members["gone.md"] = hb::jstring("code_mit"); });
             }},
            {"readme class", "licence_readme",
             [](const fs::path& d) {
                 std::string r = lf(hb::readText(d / "README.md"));
                 const std::size_t a = r.find("- `model_output`: ");
                 if (a != std::string::npos) r.erase(a, r.find('\n', a) - a + 1);
                 mgh::writeBytes(d / "README.md", r);
             }},
            {"no map", "licence_missing",
             [&](const fs::path& d) { editM(d / "release-manifest.json", [](JsonValue& m) { m.members.erase("licences"); }); }},
        };
        int id = 87;
        for (const auto& c : cases) {
            std::string dir = "lic-" + c.name;
            std::replace(dir.begin(), dir.end(), ' ', '-');
            const fs::path d = p_.tmp() / dir;
            fs::copy(base, d, fs::copy_options::recursive, ec);
            c.plant(d);
            const auto r = t_.tool(true, "release", {"check", "--release", d.string(), "--bundle", (run / "bundle.zip").string()});
            std::set<std::string> codes;
            if (r.hasDoc)
                if (const auto* ds = r.doc.find("defects"))
                    for (const auto& x : ds->items) codes.insert(txt(x.find("code")));
            ck_.expect(r.code() == 5 && r.str("outcome") == "defects" && codes == std::set<std::string>{c.code}, rid(id),
                       "check " + c.name + ": exit " + std::to_string(r.code()) + " outcome " + r.str("outcome") +
                           ", codes " + std::to_string(codes.size()) + (codes.empty() ? "" : " first " + *codes.begin()));
            ++id;
        }
    }

private:
    static std::string rid(int n) {
        char b[16];
        std::snprintf(b, sizeof b, "RL-%03d", n);
        return b;
    }
    Ck& ck_;
    Tools& t_;
    PipelineRoot& p_;
};

}  // namespace

MG_TEST_MAIN_ARGS(r7_repro_harness, int argc, char** argv) {
    const std::string mode = hb::option(argc, argv, "--case").value_or("");
    const std::string name = mode == "reproduce" ? "r7_reproduce"
                             : mode == "tracks"  ? "r7_reproduce_tracks"
                             : mode == "release" ? "r7_release"
                                                 : "r7_repro_harness";
    Ck ck(name);
    const Bins bins = hb::parseBins(argc, argv);
    if (name == "r7_repro_harness") {
        ck.fail("RX-001", "usage: --case reproduce|tracks|release");
        return ck.report();
    }
    if (!bins.error.empty() || bins.mgEvidence.empty() || bins.midigenesis.empty() || bins.studioCore.empty() ||
        bins.python.empty() || bins.source.empty()) {
        ck.fail("RX-002", "--mg-evidence --midigenesis --studio-core --python --source are required (" + bins.error + ")");
        return ck.report();
    }
    try {
        hb::PlantOptions opt;
        opt.evidenceBuild = true;
        std::vector<std::string> ids = {"E81", "E82"};
        if (mode == "release") ids.push_back("E86");
        PipelineRoot p(bins, ids, {}, opt);
        const std::string pre = mode == "reproduce" ? "RP" : mode == "tracks" ? "RT" : "RL";
        if (!p.ok()) {
            ck.fail(pre + "-002", "planted root: " + p.error());
            return ck.report();
        }
        std::error_code ec;
        if (!ck.expect(!fs::equivalent(p.root(), bins.source, ec), pre + "-001",
                       "the planted root is the repository checkout"))
            return ck.report();
        Tools t(bins, p);
        std::string err;
        if (!t.findLauncher(err)) {
            ck.fail(pre + "-003", err);
            return ck.report();
        }
        if (mode == "reproduce") Reproduce(ck, t, p).main();
        else if (mode == "tracks") Tracks(ck, t, p, bins.source).main();
        else Release(ck, t, p).main();
    } catch (const std::exception& e) {  // a crash is a failure, never an OK
        ck.expect(false, "RX-003", std::string("crash: ") + e.what());
    }
    return ck.report();
}
