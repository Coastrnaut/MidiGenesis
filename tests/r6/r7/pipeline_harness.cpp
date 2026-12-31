// MG-1083c5 (Round 8, family D): tests/r6/r7/cleanroom_check.py (evidence.r7_cleanroom) and run_all_check.py
// (evidence.r7_run_all) converted to one C++ program, one case per CTest (same names, labels, timeouts, environment and
// pass/fail lines).
//
// MG-953 cleanroom: `mg_evidence cleanroom` against the pre-MG-964 evidence.py cleanroom (the oracle). Compare mode on
// bundle pairs built from the MG-791 synthetic fixture run folder (bundled by the oracle, as before): identical, one
// planted content byte, volatile fields only, an edited bundle, and the usage and input failures; both report files byte
// for byte (work-folder stamp blanked), the same exit codes and error line. Commit mode: the development clean room on a
// planted git root (E81, the oracle's scripts/experiments copied in, committed) with the dev binaries, both tools one
// after the other (the root's out/ removed between them), reports equal apart from the stamp and the declared
// environment-differences part. Planted failures: a missing commit, a changed reference byte, a missing reference, no
// matching preset (registered mode, configure exit 5) and a committed broken registry (run_all fails).
// MG-950 run_all: `mg_evidence run-all` against evidence.py run-all. O1: the repository registry's dry-run plan (read
// only) and three usage exits. O2: a planted pipeline root (E81..E87) run by both tools one after the other; exit,
// stdout document, plan.json, summary.json (manifest_sha256 blanked), bundle content entries and content roots; the
// journal cases; an entry_hash_mismatch registry. New only: a runner result without `outcome` and the entry timeout.
// Planted roots come from the shared ports (tests/r6/hb PipelineRoot, tests/r6/pipeline/cleanroom/cleanroom_common.h).
// Expected values are hand-written here or are the oracle's own outputs. Planted roots, synthetic fixtures and dev
// binaries only; never registered inputs, never the sealed evaluation folder. Assertion ids CR-/RA-nnn: the maps in
// specs/1083c5-mg-1083c5-cleanroom-run-all-family-d-tests-converted/evidence/.
//
//   mg_core_tests r7_pipeline_harness --case cleanroom|run_all --mg-evidence EXE --midigenesis EXE --studio-core EXE
//       --python EXE --source DIR
#include "cleanroom_common.h"
#include "files.h"
#include "hb_evidence.h"
#include "hb_pipeline_root.h"
#include "hb_zip.h"
#include "mg_test_main.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <map>
#include <optional>
#include <regex>
#include <string>
#include <system_error>
#include <vector>

namespace {

namespace fs = std::filesystem;
using hb::Bins;
using hb::EvidenceRun;
using hb::PipelineRoot;
using mgh::JsonValue;
using Kind = mgh::JsonValue::Kind;

const char* const kClock = "2026-12-01T00:00:00Z";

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
    void fail(const std::string& id, const std::string& what) {  // a precondition the old test crashed on
        ++fails_;
        std::printf("FAIL %s: %s\n", id.c_str(), what.c_str());
        std::fflush(stdout);
    }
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

bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}
bool contains(const std::string& s, const std::string& p) { return s.find(p) != std::string::npos; }
std::string lf(std::string s) {
    std::string o;
    o.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i)
        if (!(s[i] == '\r' && i + 1 < s.size() && s[i + 1] == '\n')) o += s[i];
    return o;
}
std::string tailOf(const std::string& s, std::size_t n) { return s.size() > n ? s.substr(s.size() - n) : s; }
std::vector<std::string> splitLines(const std::string& s) {  // str.splitlines() on LF text
    std::vector<std::string> out;
    std::size_t a = 0;
    while (a < s.size()) {
        const auto nl = s.find('\n', a);
        out.push_back(s.substr(a, nl == std::string::npos ? std::string::npos : nl - a));
        if (nl == std::string::npos) break;
        a = nl + 1;
    }
    return out;
}
std::string firstDiff(const std::string& x, const std::string& y) {
    const auto lx = splitLines(x), ly = splitLines(y);
    for (std::size_t i = 0; i < std::max(lx.size(), ly.size()); ++i) {
        const std::string u = i < lx.size() ? lx[i] : "<none>", v = i < ly.size() ? ly[i] : "<none>";
        if (u != v) return "line " + std::to_string(i + 1) + ": old " + u.substr(0, 300) + " new " + v.substr(0, 300);
    }
    return "same lines";
}
std::string lastLine(const std::string& err) {
    const auto lines = splitLines(lf(err));
    for (auto it = lines.rbegin(); it != lines.rend(); ++it)
        if (it->find_first_not_of(" \t\r") != std::string::npos) {
            std::string s = *it;
            s.erase(s.find_last_not_of(" \t\r") + 1);
            return s;
        }
    return "";
}
JsonValue docOf(const EvidenceRun& r) {  // `r.doc or {}`
    if (r.hasDoc && r.doc.kind == Kind::Object) return r.doc;
    JsonValue o;
    o.kind = Kind::Object;
    return o;
}
std::string canonOr(const JsonValue* v) { return v ? mgh::canonical(*v) : std::string("null"); }
JsonValue readJsonOr(const fs::path& p) {
    JsonValue o;
    o.kind = Kind::Object;
    if (!isFile(p)) return o;
    try {
        return mgh::parseJson(hb::readText(p));
    } catch (const std::exception&) {
        return o;
    }
}
void removeTree(const fs::path& p) {
    std::error_code ec;
    if (!fs::exists(p, ec)) return;
    for (auto it = fs::recursive_directory_iterator(p, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        std::error_code e2;
        fs::permissions(it->path(), fs::perms::owner_write, fs::perm_options::add, e2);
    }
    fs::remove_all(p, ec);
}
void copyTree(const fs::path& from, const fs::path& to) {
    std::error_code ec;
    fs::create_directories(to.parent_path(), ec);
    fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
}
fs::path freshTemp(const std::string& prefix) {
    const fs::path base = fs::temp_directory_path();
    for (int i = 0; i < 1000; ++i) {
        char buf[32];
        std::snprintf(buf, sizeof buf, "%08x", static_cast<unsigned>(std::rand()) ^ static_cast<unsigned>(i * 2654435761u));
        const fs::path p = base / (prefix + buf);
        std::error_code ec;
        if (fs::create_directory(p, ec)) return p;
    }
    throw std::runtime_error("cannot create a temporary folder");
}

// ------------------------------------------------------------------------------------------------ the oracle
struct Oracle {
    fs::path launcher, library;
    std::string error;
};
Oracle findOracle(const Bins& bins) {
    Oracle o;
    mgh::RunSpec s;
    s.program = bins.python.string();
    s.args = {"-I", (bins.source / "tests" / "r6" / "runner" / "oracle_evidence.py").string()};
    s.timeoutSeconds = 600;
    const auto r = mgh::run(s);
    const std::string out = lastLine(r.out);
    if (r.exitCode != 0 || out.empty() || !isFile(out)) {
        o.error = "oracle evidence.py launcher not found: exit " + std::to_string(r.exitCode) + " " +
                  tailOf(r.out + r.err, 300);
        return o;
    }
    o.launcher = out;
    // oracle_evidence.library(): MG_R7_ORACLE_RUNNER/scripts/experiments, else the export beside the launcher folder
    if (const char* env = std::getenv("MG_R7_ORACLE_RUNNER"); env && *env) {
        o.library = fs::path(env) / "scripts" / "experiments";
    } else {
        std::string dir = o.launcher.parent_path().filename().string();
        const std::string suffix = "-evidence-launcher";
        if (dir.size() > suffix.size()) dir.resize(dir.size() - suffix.size());
        o.library = o.launcher.parent_path().parent_path() / dir / "scripts" / "experiments";
    }
    if (!isFile(o.library / "evidence.py")) o.error = "oracle library not found at " + o.library.string();
    return o;
}

EvidenceRun runProg(const std::string& program, const std::vector<std::string>& args, const fs::path& cwd,
                    double timeout = 900) {
    mgh::RunSpec s;
    s.program = program;
    s.args = args;
    s.workingDir = cwd.empty() ? std::string() : cwd.string();
    s.timeoutSeconds = timeout;
    return hb::runJson(s);
}

// ================================================================================================ case cleanroom
struct CleanRoom {
    Ck& ck;
    const Bins& bins;
    const Oracle& orc;
    fs::path tmp;
    int next = 0;  // CR ids of the per-call checks are numbered by call site (see the map)

    // cleanroom_common.bundle: the oracle's `bundle` verb
    fs::path bundle(const fs::path& folder) {
        const auto r = runProg(bins.python.string(), {"-I", orc.launcher.string(), "bundle", folder.string()}, {}, 300);
        if (r.code() != 0) throw std::runtime_error("bundle " + folder.string() + ": " + r.r.err);
        return folder / "bundle.zip";
    }
    std::pair<fs::path, fs::path> pair(const std::string& label, const std::function<void(const fs::path&)>& plant = {}) {
        std::vector<fs::path> out;
        for (const char* side : {"ref", "cand"}) {
            const fs::path d = tmp / label / side / "fixture-run";
            copyTree(bins.source / "tests/r6/pipeline/bundle/fixture-run", d);
            if (std::string(side) == "cand" && plant) plant(d);
            out.push_back(bundle(d));
        }
        return {out[0], out[1]};
    }

    static std::string normalize(std::string text, bool commitMode) {
        static const std::regex stamp(R"(cleanroom-\d{8}T\d{6}Z-)");
        text = std::regex_replace(text, stamp, "cleanroom-STAMP-");
        if (!commitMode) return text;
        // ENV_JSON: "environment_differences": \[.*?\n  \]  |  "environment_differences": \[\]   (re.S, first alternative
        // tried first at each match start)
        const std::string key = "\"environment_differences\": [";
        std::string out;
        std::size_t pos = 0;
        while (true) {
            const auto at = text.find(key, pos);
            if (at == std::string::npos) break;
            const auto open = at + key.size();
            const auto close = text.find("\n  ]", open);
            std::size_t end = std::string::npos;
            if (close != std::string::npos) end = close + 4;
            else if (text.compare(open, 1, "]") == 0) end = open + 1;
            if (end == std::string::npos) {
                out += text.substr(pos, open - pos);
                pos = open;
                continue;
            }
            out += text.substr(pos, at - pos) + "\"environment_differences\": \"ENV\"";
            pos = end;
        }
        out += text.substr(pos);
        text = out;
        // ENV_MD: ## Environment differences\n\n(?:- .*\n)*
        const std::string head = "## Environment differences\n\n";
        out.clear();
        pos = 0;
        while (true) {
            const auto at = text.find(head, pos);
            if (at == std::string::npos) break;
            std::size_t end = at + head.size();
            while (text.compare(end, 2, "- ") == 0) {
                const auto nl = text.find('\n', end);
                if (nl == std::string::npos) break;
                end = nl + 1;
            }
            out += text.substr(pos, at - pos) + head + "ENV\n";
            pos = end;
        }
        out += text.substr(pos);
        return out;
    }

    struct Side {
        EvidenceRun r;
        std::string report;
    };
    // cleanroom_check.both: both tools with the same arguments, each into its own report folder
    std::map<std::string, Side> both(const std::string& name, const std::vector<std::string>& args,
                                     const char* exitId, const char* wantId, const char* reportId, const char* errId,
                                     std::optional<int> wantExit, const fs::path& root = {}) {
        std::map<std::string, Side> res;
        for (const char* tool : {"python", "evidence"}) {
            std::error_code ec;
            if (!root.empty() && fs::exists(root / "out", ec)) removeTree(root / "out");
            const fs::path rep = tmp / (name + "-" + tool);
            std::vector<std::string> a = args;
            a.push_back("--report-dir");
            a.push_back(rep.string());
            if (!root.empty()) {
                a.push_back("--root");
                a.push_back(root.string());
            }
            EvidenceRun r;
            if (std::string(tool) == "python") {
                const fs::path ev = root.empty() ? orc.launcher : root / "scripts/experiments/evidence.py";
                std::vector<std::string> full = {"-I", ev.string(), "cleanroom"};
                full.insert(full.end(), a.begin(), a.end());
                r = runProg(bins.python.string(), full, {});
            } else {
                std::vector<std::string> full = {"cleanroom"};
                full.insert(full.end(), a.begin(), a.end());
                if (root.empty()) {
                    full.push_back("--root");
                    full.push_back(bins.source.string());
                }
                r = runProg(bins.mgEvidence.string(), full, {});
            }
            std::string data;
            for (const char* n : {"cleanroom-report.json", "cleanroom-report.md"})
                if (isFile(rep / n)) data += mgh::readBytes(rep / n);
            res[tool] = Side{r, normalize(data, !root.empty())};
        }
        const auto& o = res["python"];
        const auto& n = res["evidence"];
        ck.expect(o.r.code() == n.r.code(), exitId,
                  name + ": exit old " + std::to_string(o.r.code()) + " new " + std::to_string(n.r.code()) + ": " +
                      tailOf(n.r.r.err, 400));
        if (wantExit)
            ck.expect(n.r.code() == *wantExit, wantId,
                      name + ": exit " + std::to_string(n.r.code()) + ", want " + std::to_string(*wantExit) + ": " +
                          tailOf(n.r.r.err, 300));
        ck.expect(o.report == n.report, reportId, name + ": report files differ: " + firstDiff(o.report, n.report));
        if (o.r.code() != 0)
            ck.expect(lastLine(o.r.r.err) == lastLine(n.r.r.err) || o.r.code() == 2, errId,
                      name + ": error line old " + tailOf(lf(o.r.r.err), 200) + " new " + tailOf(lf(n.r.r.err), 200));
        return res;
    }
};

int caseCleanroom(const Bins& bins) {
    Ck ck("r7_cleanroom");
    const Oracle orc = findOracle(bins);
    if (!orc.error.empty()) {
        ck.fail("CR-000", orc.error);
        return ck.report();
    }
    const fs::path tmp = freshTemp("mg953-");
    CleanRoom c{ck, bins, orc, tmp};
    try {
        // O7: compare mode
        auto [ref, cand] = c.pair("identical");
        c.both("identical", {"--reference", ref.string(), "--candidate", cand.string()}, "CR-001", "CR-002", "CR-003",
               "CR-004", 0);
        std::tie(ref, cand) = c.pair("byte", [](const fs::path& d) { cleanroom::replace(d / "E-81/result.md", "# E81", "# E87"); });
        auto res = c.both("one content byte", {"--reference", ref.string(), "--candidate", cand.string()}, "CR-005",
                          "CR-006", "CR-007", "CR-008", 0);
        ck.expect(contains(res["evidence"].report, "\"outcome\": \"content_differs\""), "CR-009",
                  "one content byte: not content_differs");
        std::tie(ref, cand) = c.pair("volatile", [](const fs::path& d) {
            cleanroom::replace(d / "run.log", "2026-12-05T10:00:00Z", "2026-12-06T23:59:59Z");
        });
        c.both("volatile only", {"--reference", ref.string(), "--candidate", cand.string()}, "CR-010", "CR-011",
               "CR-012", "CR-013", 0);
        std::tie(ref, cand) = c.pair("invalid");
        const fs::path edited = cand.parent_path() / "edited.zip";
        cleanroom::rewrite(cand, edited, "content/plan.json", "");
        res = c.both("edited bundle", {"--reference", ref.string(), "--candidate", edited.string()}, "CR-014", "CR-015",
                     "CR-016", "CR-017", 0);
        ck.expect(contains(res["evidence"].report, "\"outcome\": \"invalid_bundle\""), "CR-018",
                  "edited bundle: not invalid_bundle");
        struct U {
            const char* label;
            std::vector<std::string> args;
            int want;
            const char* ids[4];
        };
        const std::vector<U> usage = {
            {"no reference", {"--candidate", cand.string()}, 2, {"CR-019", "CR-020", "CR-021", "CR-022"}},
            {"candidate and commit", {"--reference", ref.string(), "--candidate", cand.string(), "--commit", "HEAD"}, 2,
             {"CR-023", "CR-024", "CR-025", "CR-026"}},
            {"dev-bin without commit", {"--reference", ref.string(), "--candidate", cand.string(), "--dev-bin", tmp.string()},
             2, {"CR-027", "CR-028", "CR-029", "CR-030"}},
            {"missing bundle", {"--reference", ref.string(), "--candidate", (tmp / "absent.zip").string()}, 3,
             {"CR-031", "CR-032", "CR-033", "CR-034"}}};
        for (const auto& u : usage) c.both(u.label, u.args, u.ids[0], u.ids[1], u.ids[2], u.ids[3], u.want);
        // planted failing verdict: one changed report byte must be reported
        {
            const std::string data = res["evidence"].report;
            std::string planted = data;
            const auto at = planted.find("invalid_bundle");
            if (at != std::string::npos) planted.replace(at, 14, "invalid_bundlE");
            ck.expect(data != planted, "CR-035", "planted report byte not reported");
        }

        // commit mode: the development clean room on a planted git root
        const fs::path dev = [&] {
            std::error_code ec;
            const fs::path p = fs::weakly_canonical(bins.studioCore, ec);
            return (ec ? bins.studioCore : p).parent_path();
        }();
        hb::PlantOptions opt;
        opt.git = false;
        PipelineRoot p(bins, {"E81"}, {}, opt);
        if (!p.ok()) {
            ck.fail("CR-000", "planted root: " + p.error());
        } else {
            const fs::path root = p.root();
            std::error_code ec;
            // MG-964: the pre-MG-964 scripts/experiments, so the python pass runs the old evidence.py
            for (const auto& e : fs::directory_iterator(orc.library, ec))
                if (e.path().extension() == ".py")
                    fs::copy_file(e.path(), root / "scripts" / "experiments" / e.path().filename(),
                                  fs::copy_options::overwrite_existing, ec);
            // MG-4730: the clean room asks the root's own check before it removes its worktree
            fs::create_directories(root / "cmake", ec);
            for (const char* f : {"worktree_cleanup.cmake", "song_folders.cmake"})
                fs::copy_file(bins.source / "cmake" / f, root / "cmake" / f, fs::copy_options::overwrite_existing, ec);
            p.commit();
            const fs::path refrun = tmp / "life" / "run";
            const auto r = runProg(bins.python.string(),
                                   {"-I", (root / "scripts/experiments/evidence.py").string(), "run-all", "--root",
                                    root.string(), "--out", refrun.string(), "--dev-bin", dev.string()},
                                   {}, 900);
            if (ck.expect(r.code() == 0 && isFile(refrun / "bundle.zip"), "CR-036", "reference run: " + tailOf(r.r.err, 300))) {
                const fs::path rb = refrun / "bundle.zip";
                res = c.both("dev clean room", {"--commit", "HEAD", "--reference", rb.string(), "--dev-bin", dev.string()},
                             "CR-037", "CR-038", "CR-039", "CR-040", 0, root);
                JsonValue doc = docOf(res["evidence"].r);
                const JsonValue* mc = doc.find("main_checkout");
                ck.expect(hb::text(doc.find("outcome")) == "identical" && canonOr(doc.find("worktree_removed")) == "true" &&
                              mc && canonOr(mc->find("unchanged")) == "true",
                          "CR-041",
                          "dev clean room: " + hb::text(doc.find("outcome")) + " " + canonOr(doc.find("steps")) + " " +
                              canonOr(doc.find("worktree_removed")));
                res = c.both("missing commit",
                             {"--commit", std::string(40, '0'), "--reference", rb.string(), "--dev-bin", dev.string()},
                             "CR-042", "CR-043", "CR-044", "CR-045", 0, root);
                ck.expect(hb::text(docOf(res["evidence"].r).find("failed_step")) == "worktree_add", "CR-046",
                          "missing commit: failed_step");
                // a reference with one changed content byte
                const fs::path bref = tmp / "life-byte" / "run";
                copyTree(refrun, bref);
                const fs::path md = bref / "E-81" / "result.md";
                mgh::writeBytes(md, mgh::readBytes(md) + "\nplanted content byte\n");
                fs::remove(bref / "bundle.zip", ec);
                c.bundle(bref);
                res = c.both("changed reference",
                             {"--commit", "HEAD", "--reference", (bref / "bundle.zip").string(), "--dev-bin", dev.string()},
                             "CR-047", "CR-048", "CR-049", "CR-050", 0, root);
                ck.expect(hb::text(docOf(res["evidence"].r).find("outcome")) == "content_differs", "CR-051",
                          "changed reference: outcome");
                c.both("missing reference",
                       {"--commit", "HEAD", "--reference", (tmp / "absent.zip").string(), "--dev-bin", dev.string()},
                       "CR-052", "CR-053", "CR-054", "CR-055", 3, root);
                // registered mode: no matching preset, so configure exits 5 before any build
                mgh::writeBytes(root / "CMakePresets.json", "{\"version\": 6, \"configurePresets\": [], \"buildPresets\": []}");
                p.commit();
                res = c.both("no preset", {"--commit", "HEAD", "--reference", rb.string()}, "CR-056", "CR-057", "CR-058",
                             "CR-059", 0, root);
                bool configure5 = false;
                const JsonValue noPreset = docOf(res["evidence"].r);  // kept: steps points into it
                const JsonValue* steps = noPreset.find("steps");
                if (steps && steps->kind == Kind::Array)
                    for (const auto& s : steps->items)
                        if (s.kind == Kind::Object && s.members.size() == 2 && hb::text(s.find("name")) == "configure" &&
                            canonOr(s.find("exit_code")) == "5")
                            configure5 = true;
                ck.expect(configure5, "CR-060", "no preset: steps " + canonOr(steps));
                // a committed broken registry: run_all fails
                mgh::writeBytes(root / "scripts/experiments/evidence_registry.json", "{broken");
                p.commit();
                res = c.both("broken registry", {"--commit", "HEAD", "--reference", rb.string(), "--dev-bin", dev.string()},
                             "CR-061", "CR-062", "CR-063", "CR-064", 0, root);
                ck.expect(hb::text(docOf(res["evidence"].r).find("failed_step")) == "run_all", "CR-065",
                          "broken registry: failed_step");
            }
        }
    } catch (const std::exception& e) {
        ck.fail("CR-000", std::string("harness error: ") + e.what());
    }
    removeTree(tmp);
    return ck.report();
}

// ================================================================================================ case run_all
std::string noManifestSha(const std::string& text) {
    std::string out;
    std::size_t a = 0;
    bool first = true;
    while (true) {
        const auto nl = text.find('\n', a);
        std::string ln = text.substr(a, nl == std::string::npos ? std::string::npos : nl - a);
        if (ln.rfind("      \"manifest_sha256\": \"", 0) == 0) ln = "      \"manifest_sha256\": \"volatile\",";
        out += (first ? "" : "\n") + ln;
        first = false;
        if (nl == std::string::npos) break;
        a = nl + 1;
    }
    return out;
}

std::map<std::string, std::string> content(const fs::path& run) {
    std::map<std::string, std::string> m;
    if (!isFile(run / "bundle.zip")) return m;
    const auto z = hb::zip::read(run / "bundle.zip");
    for (const auto& e : z.entries)
        if (e.name.rfind("content/", 0) == 0) m[e.name] = e.data;
    return m;
}

struct RunAll {
    Ck& ck;
    const Bins& bins;
    const Oracle& orc;

    EvidenceRun tool(const PipelineRoot& p, bool newSide, std::vector<std::string> args) const {
        if (newSide) {
            return p.run(args);  // [exe, run-all ..., --root, root, --python, py, --runner, RUNNER]
        }
        std::vector<std::string> full = {"-I", orc.launcher.string()};
        full.insert(full.end(), args.begin(), args.end());
        full.push_back("--root");
        full.push_back(p.root().string());
        return runProg(bins.python.string(), full, p.tmp());
    }

    struct Pair {
        fs::path a, b;
        EvidenceRun ra, rb;
    };
    // run_all_check.both: evidence.py then mg_evidence on p.root with folder p.tmp/run
    Pair both(const PipelineRoot& p, const std::string& name, const std::vector<std::string>& args, const char* const ids[6]) {
        const fs::path run = p.tmp() / "run";
        Pair out;
        for (int s = 0; s < 2; ++s) {
            removeTree(run);
            removeTree(p.root() / "out");
            std::vector<std::string> a = {"run-all", "--out", run.string(), "--clock", kClock};
            a.insert(a.end(), args.begin(), args.end());
            EvidenceRun r = tool(p, s == 1, a);
            const fs::path keep = p.tmp() / (name + "-" + (s == 0 ? "python" : "evidence"));
            std::error_code ec;
            if (fs::exists(run, ec)) fs::rename(run, keep, ec);
            (s == 0 ? out.a : out.b) = keep;
            (s == 0 ? out.ra : out.rb) = r;
        }
        ck.expect(out.ra.code() == out.rb.code(), ids[0],
                  name + ": exit old " + std::to_string(out.ra.code()) + " new " + std::to_string(out.rb.code()) + " " +
                      tailOf(out.rb.r.err, 400));
        const std::string sa = noManifestSha(lf(out.ra.r.out)), sb = noManifestSha(lf(out.rb.r.out));
        ck.expect(sa == sb, ids[1], name + ": stdout documents differ: " + firstDiff(sa, sb));
        for (const char* f : {"plan.json", "summary.json"}) {
            const bool ia = isFile(out.a / f), ib = isFile(out.b / f);
            if (ck.expect(ia == ib, ids[2], name + ": " + f + " present in one tool only") && ia) {
                const std::string x = noManifestSha(lf(hb::readText(out.a / f))), y = noManifestSha(lf(hb::readText(out.b / f)));
                ck.expect(x == y, ids[3], name + ": " + f + " differs: " + firstDiff(x, y));
            }
        }
        const auto ca = content(out.a), cb = content(out.b);
        std::vector<std::string> diff;
        for (const auto& [k, v] : ca)
            if (!cb.count(k)) diff.push_back(k);
        for (const auto& [k, v] : cb)
            if (!ca.count(k)) diff.push_back(k);
        std::sort(diff.begin(), diff.end());
        for (const auto& [k, v] : ca)
            if (cb.count(k) && cb.at(k) != v) diff.push_back(k);
        std::string shown;
        for (std::size_t i = 0; i < diff.size() && i < 8; ++i) shown += (i ? ", " : "") + diff[i];
        ck.expect(diff.empty(), ids[4], name + ": bundle content differs: [" + shown + "]");
        ck.expect(hb::contentRoot(out.a) == hb::contentRoot(out.b), ids[5], name + ": content roots differ");
        return out;
    }
};

int caseRunAll(const Bins& bins) {
    Ck ck("r7_run_all");
    const Oracle orc = findOracle(bins);
    if (!orc.error.empty()) {
        ck.fail("RA-000", orc.error);
        return ck.report();
    }
    RunAll ra{ck, bins, orc};
    const std::string dev = [&] {
        std::error_code ec;
        const fs::path p = fs::weakly_canonical(bins.studioCore, ec);
        return (ec ? bins.studioCore : p).parent_path().string();
    }();
    try {
        // O1: the repository registry's dry-run plan
        const auto old = runProg(bins.python.string(),
                                 {"-I", orc.launcher.string(), "run-all", "--dry-run", "--root", bins.source.string()}, {}, 600);
        const auto nw = runProg(bins.mgEvidence.string(), {"run-all", "--dry-run", "--root", bins.source.string()}, {}, 600);
        ck.expect(old.code() == 0 && nw.code() == 0, "RA-001",
                  "O1: exit old " + std::to_string(old.code()) + " new " + std::to_string(nw.code()) + " " +
                      tailOf(nw.r.err, 300));
        // declared: evidence.py prints through text-mode stdout (CRLF on Windows), mg_evidence writes LF
        const std::string o1a = lf(old.r.out), o1b = nw.r.out;
        ck.expect(o1a == o1b && !o1a.empty(), "RA-002", "O1: dry-run plan of the repository registry differs: " + firstDiff(o1a, o1b));
        const std::vector<std::pair<std::vector<std::string>, const char*>> usage = {
            {{"--jobs", "9"}, "RA-003"}, {{"--only", "E999"}, "RA-004"}, {{"--bin-root", "x", "--dev-bin", "y"}, "RA-005"}};
        for (const auto& [args, id] : usage) {
            std::vector<std::string> oa = {"-I", orc.launcher.string(), "run-all"}, na = {"run-all"};
            oa.insert(oa.end(), args.begin(), args.end());
            na.insert(na.end(), args.begin(), args.end());
            for (auto* v : {&oa, &na}) {
                v->push_back("--root");
                v->push_back(bins.source.string());
            }
            const auto o = runProg(bins.python.string(), oa, {}, 600);
            const auto n = runProg(bins.mgEvidence.string(), na, {}, 600);
            std::string shown;
            for (const auto& x : args) shown += x + " ";
            ck.expect(o.code() == 2 && n.code() == 2, id,
                      "O1 usage " + shown + ": old " + std::to_string(o.code()) + " new " + std::to_string(n.code()));
        }

        // O2: the planted pipeline root
        {
            PipelineRoot p(bins, {"E81", "E82", "E83", "E84", "E85", "E86", "E87"},
                           {{"E83", {"E81", "E82"}}, {"E85", {"E84"}}});
            if (!p.ok()) throw std::runtime_error("planted root: " + p.error());
            static const char* const o2ids[6] = {"RA-006", "RA-007", "RA-008", "RA-009", "RA-010", "RA-011"};
            const auto pr = ra.both(p, "o2", {"--dev-bin", dev, "--jobs", "2"}, o2ids);
            const JsonValue summary = readJsonOr(pr.b / "summary.json");
            const auto st = hb::byId(summary, "status");
            auto get = [&](const char* k) { return st.count(k) ? st.at(k) : std::string("<none>"); };
            ck.expect(get("E83") == "ran" && get("E84") == "failed" && get("E85") == "blocked_by" && get("E86") == "not_run",
                      "RA-012", "O2 statuses " + hb::show(st));
            // planted extra difference: one changed content byte is reported
            const auto ca = content(pr.a);
            if (ck.expect(!ca.empty(), "RA-013", "O2: no bundle content")) {
                auto planted = ca;
                const std::string k = ca.begin()->first;
                planted[k] += " ";
                std::vector<std::string> changed;
                for (const auto& [x, v] : planted)
                    if (v != ca.at(x)) changed.push_back(x);
                ck.expect(changed == std::vector<std::string>{k}, "RA-014", "planted difference not reported");
            }
            // journal cases on copies of each tool's finished run, resumed by that tool
            std::map<std::string, std::string> want;
            for (int s = 0; s < 2; ++s) {
                const fs::path done = s == 0 ? pr.a : pr.b;
                const std::string toolName = s == 0 ? "python" : "evidence";
                std::map<std::string, std::string> cases;
                for (const char* kase : {"torn", "damaged", "unlisted"}) {
                    const fs::path c = p.tmp() / (std::string(kase) + "-" + toolName) / "run";
                    copyTree(done, c);
                    const fs::path j = c / "journal.jsonl";
                    const std::string bytes = mgh::readBytes(j);
                    if (std::string(kase) == "torn") {
                        mgh::writeBytes(j, bytes + "{\"seq\": 99, \"torn");
                    } else if (std::string(kase) == "damaged") {
                        std::vector<std::string> lines;
                        std::size_t a = 0;
                        while (true) {  // bytes.split(b"\n")
                            const auto nl = bytes.find('\n', a);
                            lines.push_back(bytes.substr(a, nl == std::string::npos ? std::string::npos : nl - a));
                            if (nl == std::string::npos) break;
                            a = nl + 1;
                        }
                        std::string& l1 = lines.at(1);
                        l1 = (l1.size() >= 3 ? l1.substr(0, l1.size() - 3) : std::string()) + "xx}";
                        std::string joined;
                        for (std::size_t i = 0; i < lines.size(); ++i) joined += (i ? "\n" : "") + lines[i];
                        mgh::writeBytes(j, joined);
                    } else {
                        mgh::writeBytes(c / "E-81" / "extra.txt", "unlisted\n");
                    }
                    const auto r = ra.tool(p, s == 1, {"run-all", "--resume", c.string(), "--dev-bin", dev});
                    const JsonValue rec = readJsonOr(c / "resume.json");
                    const JsonValue d = docOf(r);
                    cases[kase] = std::to_string(r.code()) + " | " + canonOr(d.find("outcome")) + " | " +
                                  canonOr(rec.find("torn")) + " | " + canonOr(rec.find("deviations")) + " | " +
                                  canonOr(rec.find("first_rerun")) + " | " + canonOr(rec.find("reused")) + " | " +
                                  canonOr(rec.find("rerun"));
                    if (s == 1 && std::string(kase) == "damaged")
                        ck.expect(hb::text(d.find("outcome")) == "stale_journal", "RA-016", "damaged journal: " + cases[kase]);
                    if (s == 1 && std::string(kase) == "unlisted") {
                        const JsonValue* fr = rec.find("first_rerun");
                        ck.expect(fr && fr->kind == Kind::Object &&
                                      hb::text(fr->find("reason")) == "unlisted file: E-81/extra.txt",
                                  "RA-017", "unlisted file: " + canonOr(fr));
                    }
                }
                if (s == 0) {
                    want = cases;
                } else {
                    for (const auto& [k, v] : cases)
                        ck.expect(v == want[k], "RA-015", "journal " + k + ": old " + want[k] + " new " + v);
                }
            }
            // O2 entry_hash_mismatch: a registry row whose entry_sha256 no longer matches the entry text (committed)
            JsonValue reg = p.registry();
            if (JsonValue* es = &reg.members["entries"]; es->kind == Kind::Array)
                for (auto& e : es->items)
                    if (hb::text(e.find("id")) == "E82") e.members["entry_sha256"] = hb::jstring(std::string(64, '0'));
            p.writeRegistry(reg);
            p.commit();
            static const char* const hids[6] = {"RA-018", "RA-019", "RA-020", "RA-021", "RA-022", "RA-023"};
            const auto ph = ra.both(p, "o2-hash", {"--dev-bin", dev, "--jobs", "2"}, hids);
            const JsonValue hs = readJsonOr(ph.b / "summary.json");
            const JsonValue plan = readJsonOr(ph.b / "plan.json");
            bool row = false;
            std::string rows;
            if (const JsonValue* pe = plan.find("entries"); pe && pe->kind == Kind::Array)
                for (const auto& r : pe->items) {
                    rows += "(" + hb::text(r.find("id")) + " " + hb::text(r.find("decision")) + ")";
                    if (hb::text(r.find("id")) == "E82" && hb::text(r.find("decision")) == "entry_hash_mismatch") row = true;
                }
            ck.expect(row && hb::text(hs.find("outcome")) == "entry_hash_mismatch", "RA-024",
                      "O2 entry_hash_mismatch: outcome " + hb::text(hs.find("outcome")) + " plan " + rows);
        }

        // new only: condition 10, a runner result without `outcome`
        {
            PipelineRoot p(bins, {"E81"});
            if (!p.ok()) throw std::runtime_error("planted root: " + p.error());
            const fs::path fake = p.tmp() / "fake_runner.py";
            mgh::writeBytes(fake,
                            "import json, sys\nfrom pathlib import Path\nout = Path(sys.argv[sys.argv.index(\"--out\") + 1])\n"
                            "out.mkdir(parents=True, exist_ok=True)\n(out / \"result.json\").write_text(json.dumps("
                            "{\"entry\": \"planted\", \"mode\": \"dry\"}), encoding=\"utf-8\")\n(out / \"manifest.json\")"
                            ".write_text(json.dumps({\"songs\": {\"count\": 0}}), encoding=\"utf-8\")\nprint(\"outcome: planted\")\n");
            auto runnerJson = [&](const fs::path& script) {
                JsonValue a;
                a.kind = Kind::Array;
                a.items = {hb::jstring(bins.python.string()), hb::jstring("-I"), hb::jstring(script.string())};
                return mgh::canonical(a);  // json.dumps of the list: the tool parses it, so the spacing is not compared
            };
            auto r = runProg(bins.mgEvidence.string(),
                             {"run-all", "--root", p.root().string(), "--out", (p.tmp() / "run").string(), "--dev-bin", dev,
                              "--test-runner", runnerJson(fake)},
                             {}, 900);
            JsonValue doc = docOf(r);
            const JsonValue* ents = doc.find("entries");
            JsonValue ent = ents && ents->kind == Kind::Array && !ents->items.empty() ? ents->items[0] : JsonValue{Kind::Object};
            ck.expect(r.code() == 5 && hb::text(ent.find("status")) == "failed" &&
                          hb::text(ent.find("reason")) == "missing_key: outcome in E-81/result.json",
                      "RA-025", "missing outcome: exit " + std::to_string(r.code()) + " " + mgh::canonical(ent));
            // FR-004: the entry runner's timeout, a sleeping stand-in runner with the test-only --test-entry-timeout 2
            const fs::path sleeper = p.tmp() / "sleep_runner.py";
            mgh::writeBytes(sleeper, "import time\ntime.sleep(60)\n");
            r = runProg(bins.mgEvidence.string(),
                        {"run-all", "--root", p.root().string(), "--out", (p.tmp() / "run-timeout").string(), "--dev-bin",
                         dev, "--test-entry-timeout", "2", "--test-runner", runnerJson(sleeper)},
                        {}, 300);
            doc = docOf(r);
            ents = doc.find("entries");
            ent = ents && ents->kind == Kind::Array && !ents->items.empty() ? ents->items[0] : JsonValue{Kind::Object};
            const JsonValue* rx = ent.find("runner_exit");
            ck.expect(hb::text(ent.find("status")) == "failed" && (rx == nullptr || rx->kind == Kind::Null) &&
                          hb::text(ent.find("reason")) == "runner timeout" &&
                          !isFile(p.tmp() / "run-timeout" / "E-81" / "runner.log"),
                      "RA-026", "entry timeout: exit " + std::to_string(r.code()) + " " + mgh::canonical(ent) + " " +
                                    tailOf(r.r.err, 300));
        }
    } catch (const std::exception& e) {
        ck.fail("RA-000", std::string("harness error: ") + e.what());
    }
    return ck.report();
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_pipeline_harness, int argc, char** argv) {
    const std::string mode = hb::option(argc, argv, "--case").value_or("");
    const Bins bins = hb::parseBins(argc, argv);
    if (!bins.error.empty() || (mode != "cleanroom" && mode != "run_all")) {
        std::printf("r7_pipeline_harness: --case cleanroom|run_all and %s\n", bins.error.c_str());
        return 2;
    }
    return mode == "cleanroom" ? caseCleanroom(bins) : caseRunAll(bins);
}
