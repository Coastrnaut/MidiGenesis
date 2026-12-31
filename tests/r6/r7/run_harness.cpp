// MG-1083c2 (Round 8, family D): tests/r6/r7/run_entry_check.py, run_rendering_check.py and test_runner_context.py
// converted to one C++ program, one case per CTest (evidence.r7_run_entry, evidence.r7_run_rendering,
// research.r7_runner_context; same names, labels, timeouts, RUN_SERIAL, environment and pass/fail lines).
//
// MG-951/952 (the platform plan): `mg_evidence run --entry` (the subject, with the repository's run_experiment.py as its
// analysis-step host) against run_experiment.py of the evidence.r7_oracle_runner export (the oracle,
// MG_R7_ORACLE_RUNNER) on planted roots. Each pair runs both runners one after the other on the SAME planted root with a
// fixed --clock (the old run's out/ folder is moved aside first), so run ids, song folders and paths match. Compared:
// exit code, outcome line and every byte under out/ (declared normalizations: the setup and song.read hash fields of
// attempts.jsonl, the new-only run_environment block of manifest.json, and in the rendering evidence-dir cases the
// runner-run.json command), plus `mg_evidence equiv compare` on the run folders. The planted roots come from the shared
// C++ port of tests/r6/runner/plant.py (tests/harness/plant_root.h). The planted analyses stay Python: the runner's
// analysis step executes them (tests/r6/r7/run_routes_analysis.py and the stand-in texts below). Row O5 runs the old
// wording check of the repository's run_experiment.py in one Python subprocess against `mg_evidence result wording`.
// Expected values are hand-written here or are the oracle's own outputs. Dev fixtures, synthetic and planted data only;
// never the sealed evaluation folder, never registered inputs. Assertion ids RE-/RR-/RC-nnn: the assertion maps in
// specs/1083c2-mg-1083c2-run-entry-family-d-tests-converted/evidence/.
//
//   mg_core_tests r7_run_harness --case run_entry|kept_songs|index_failure|run_rendering|runner_context --mg-evidence EXE --dev-bin DIR
//       [--standin EXE] --repo DIR --python EXE --git EXE
#include "files.h"
#include "json_canon.h"
#include "plant_root.h"
#include "py_text.h"
#include "subprocess.h"

#include "mg_test_main.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <iostream>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
using mgh::JsonValue;
using mgh::plant::Planted;
using mgh::plant::PlantOpts;
using mgh::pytext::readText;
using mgh::pytext::writeText;

namespace {

using Tree = std::map<std::string, std::string>;
using EnvList = std::vector<std::pair<std::string, std::string>>;
using Declared = std::function<std::string(const std::string&, const std::string&)>;

const char* const kClock = "2026-12-01T00:00:00Z";

struct Args {
    std::string kase;
    fs::path mgEvidence, devBin, standin, repo, python, git, oracle;
};
Args A;
mgh::plant::Env plantEnv;

int gCount = 0;
int gFailed = 0;

bool expect(bool cond, const char* id, const std::string& what) {
    ++gCount;
    if (!cond) {
        ++gFailed;
        std::cout << "FAIL " << id << ": " << what << std::endl;
    }
    return cond;
}
void note(const std::string& s) { std::cout << s << std::endl; }

std::string ps(const fs::path& p) { return fs::path(p).make_preferred().string(); }
bool contains(const std::string& h, const std::string& n) { return h.find(n) != std::string::npos; }
bool startsWith(const std::string& s, const std::string& p) { return s.rfind(p, 0) == 0; }
bool endsWith(const std::string& s, const std::string& p) {
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}
std::string tail(const std::string& s, std::size_t n) { return s.size() > n ? s.substr(s.size() - n) : s; }
bool isFile(const fs::path& p) {
    std::error_code ec;
    return fs::is_regular_file(p, ec);
}
bool pathExists(const fs::path& p) {
    std::error_code ec;
    return fs::exists(p, ec);
}
std::string readOr(const fs::path& p) { return isFile(p) ? mgh::readBytes(p) : std::string(); }
void copyFile(const fs::path& from, const fs::path& to) {
    fs::create_directories(to.parent_path());
    fs::copy_file(from, to, fs::copy_options::overwrite_existing);
}
void copyTree(const fs::path& from, const fs::path& to) {
    fs::create_directories(to);
    fs::copy(from, to, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
}
void moveTree(const fs::path& from, const fs::path& to) {  // shutil.move
    std::error_code ec;
    fs::rename(from, to, ec);
    if (ec) {
        copyTree(from, to);
        mgh::plant::removeTree(from);
    }
}

// Every process gets QT_QPA_PLATFORM=offscreen unless the environment names one (the old os.environ.setdefault).
EnvList withQt(EnvList env) {
    const char* q = std::getenv("QT_QPA_PLATFORM");
    env.emplace_back("QT_QPA_PLATFORM", q && *q ? q : "offscreen");
    return env;
}
mgh::RunResult proc(const fs::path& program, std::vector<std::string> args, const fs::path& cwd, const EnvList& env,
                    double timeout, const std::string& stdinText = std::string()) {
    mgh::RunSpec s;
    s.program = ps(program);
    s.args = std::move(args);
    s.workingDir = cwd.empty() ? std::string() : ps(cwd);
    s.env = withQt(env);
    s.timeoutSeconds = timeout;
    s.stdinText = stdinText;
    return mgh::run(s);
}

std::optional<JsonValue> parse(const std::string& text) {
    try {
        return mgh::parseJson(text);
    } catch (...) {
        return std::nullopt;
    }
}
// json.loads(raw or b"{}"): an empty or absent text is an empty object; unparseable -> nullopt
std::optional<JsonValue> parseOrEmpty(const std::string& raw) {
    return raw.empty() ? std::optional<JsonValue>(JsonValue{JsonValue::Kind::Object}) : parse(raw);
}
const JsonValue* member(const JsonValue* v, const std::string& k) {
    return v && v->kind == JsonValue::Kind::Object ? v->find(k) : nullptr;
}
std::string str(const JsonValue* v) { return v && v->kind == JsonValue::Kind::String ? v->text : std::string(); }
std::string canon(const JsonValue* v) { return v ? mgh::canonical(*v) : std::string("(missing)"); }
bool truthy(const JsonValue* x) {
    if (!x) return false;
    switch (x->kind) {
        case JsonValue::Kind::Null: return false;
        case JsonValue::Kind::Bool: return x->boolean;
        case JsonValue::Kind::Number: return std::stod(x->text) != 0.0;
        case JsonValue::Kind::String: return !x->text.empty();
        case JsonValue::Kind::Array: return !x->items.empty();
        case JsonValue::Kind::Object: return !x->members.empty();
    }
    return false;
}

std::string lastLine(const std::string& out) {  // stdout CRLF->LF, strip, splitlines()[-1:]
    std::string s = mgh::pytext::crlfToLf(out);
    const auto b = s.find_first_not_of(" \t\r\n\f\v");
    if (b == std::string::npos) return "<none>";
    const auto e = s.find_last_not_of(" \t\r\n\f\v");
    s = s.substr(b, e - b + 1);
    const auto nl = s.find_last_of("\r\n");
    return nl == std::string::npos ? s : s.substr(nl + 1);
}

// ---------------------------------------------------------------------------------------------- run folders
// attempts.jsonl with the setup lines' envelope_sha256 and the MCP song.read lines' answer_sha256 blanked (fresh
// workspace and revision ids per call in both runners alike; declared volatile, not a runner difference)
std::string volatileSetup(const std::string& data) {
    std::string out;
    std::size_t start = 0;
    while (start < data.size()) {
        const std::size_t nl = data.find('\n', start);
        std::string ln = data.substr(start, nl == std::string::npos ? std::string::npos : nl + 1 - start);
        const bool setup = contains(ln, "\"kind\": \"setup\"");
        if (setup || (contains(ln, "\"kind\": \"mcp\"") && contains(ln, "\"tool\": \"song.read\""))) {
            if (auto rec = parse(ln)) {
                const bool isSetup = str(member(&*rec, "kind")) == "setup";
                JsonValue v;
                v.kind = JsonValue::Kind::String;
                v.text = "volatile";
                rec->members[isSetup ? "envelope_sha256" : "answer_sha256"] = v;
                ln.clear();
                mgh::pytext::pyDumps(ln, *rec, ", ", ": ");  // json.dumps(rec, sort_keys=True)
                ln += "\n";
            }
        }
        out += ln;
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    return out;
}
// manifest.json without the run_environment block only the new runner writes (MG-769 amendment 001)
std::string newOnlyManifest(const std::string& data) {
    std::vector<std::string> keep;
    bool inside = false;
    std::size_t start = 0;
    while (true) {
        const std::size_t nl = data.find('\n', start);
        const std::string ln = data.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        if (startsWith(ln, "  \"run_environment\": {")) inside = true;
        else if (inside && startsWith(ln, "  }")) inside = false;
        else if (!inside) keep.push_back(ln);
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    std::string out;
    for (std::size_t i = 0; i < keep.size(); ++i) out += (i ? "\n" : "") + keep[i];
    return out;
}
Tree tree(const fs::path& d) {
    Tree t;
    std::error_code ec;
    if (!fs::is_directory(d, ec)) return t;
    for (auto it = fs::recursive_directory_iterator(d, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec)) {
        if (!it->is_regular_file()) continue;
        const std::string k = it->path().lexically_relative(d).generic_string();
        std::string v = mgh::readBytes(it->path());
        if (endsWith(k, "manifest.json")) v = newOnlyManifest(v);
        if (endsWith(k, "attempts.jsonl")) v = volatileSetup(v);
        t[k] = v;
    }
    return t;
}
std::vector<std::string> treeDiff(const Tree& a, const Tree& b) {
    std::vector<std::string> out;
    std::set<std::string> keys;
    for (const auto& [k, v] : a) keys.insert(k);
    for (const auto& [k, v] : b) keys.insert(k);
    for (const auto& k : keys) {
        const bool ia = a.count(k) > 0, ib = b.count(k) > 0;
        if (ia != ib) out.push_back(std::string("only in ") + (ia ? "old" : "new") + ": " + k);
    }
    for (const auto& k : keys)
        if (a.count(k) && b.count(k) && a.at(k) != b.at(k)) out.push_back("bytes differ: " + k);
    return out;
}
std::string joinFirst(const std::vector<std::string>& v, std::size_t n) {
    std::string s = "[";
    for (std::size_t i = 0; i < v.size() && i < n; ++i) s += (i ? ", '" : "'") + v[i] + "'";
    return s + "]";
}
std::string equivVerdict(const fs::path& a, const fs::path& b, const EnvList& env) {
    const auto e = proc(A.mgEvidence, {"equiv", "compare", ps(a), ps(b), "--json"}, {}, env, 300.0);
    if (auto doc = parse(e.out)) {
        const JsonValue* v = member(member(&*doc, "result"), "verdict");
        if (v && v->kind == JsonValue::Kind::String) return v->text;
    }
    return "exit " + std::to_string(e.exitCode) + ": " + tail(e.out, 300) + " " + tail(e.err, 300);
}
// The planted root's git status (printed only when a pair's clean_tree details differ). Only a root that is its own
// repository is read, and only below it: a root inside another checkout never lists that checkout.
std::string gitState(const fs::path& root, const EnvList& env) {
    const auto top = proc(A.git, {"-C", ps(root), "rev-parse", "--show-toplevel"}, {}, env, 120.0);
    std::string shown = top.out;
    while (!shown.empty() && (shown.back() == '\n' || shown.back() == '\r' || shown.back() == ' ')) shown.pop_back();
    auto norm = [](const fs::path& p) {
        std::error_code ec;
        std::string s = ps(fs::weakly_canonical(p, ec));
#ifdef _WIN32
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
#endif
        return s;
    };
    if (top.exitCode != 0 || shown.empty() || norm(fs::path(shown)) != norm(root))
        return "not its own git tree (rev-parse rc " + std::to_string(top.exitCode) + ")";
    const auto s = proc(A.git, {"-C", ps(root), "status", "--porcelain", "--untracked-files=all", "--ignored", "--", "."},
                        {}, env, 120.0);
    return "rc " + std::to_string(s.exitCode) + ", out '" + s.out + "', err '" + tail(s.err, 300) + "'";
}
std::set<std::string> cleanDetails(const Tree& t) {
    static const std::regex re(R"(dry run \(clean: (?:True|False)\))");
    std::set<std::string> out;
    for (const auto& [k, v] : t)
        for (auto it = std::sregex_iterator(v.begin(), v.end(), re); it != std::sregex_iterator(); ++it) out.insert(it->str());
    return out;
}
std::string setText(const std::set<std::string>& s) {
    std::string o = "[";
    for (const auto& x : s) o += (o.size() > 1 ? ", " : "") + x;
    return o + "]";
}
std::string firstLineDiff(const std::string& a, const std::string& b) {
    auto split = [](const std::string& s) {
        std::vector<std::string> v;
        std::size_t start = 0;
        while (true) {
            const std::size_t nl = s.find('\n', start);
            v.push_back(s.substr(start, nl == std::string::npos ? std::string::npos : nl - start));
            if (nl == std::string::npos) break;
            start = nl + 1;
        }
        return v;
    };
    const auto la = split(a), lb = split(b);
    for (std::size_t i = 0; i < std::max(la.size(), lb.size()); ++i) {
        const std::string x = i < la.size() ? la[i] : "<none>", y = i < lb.size() ? lb[i] : "<none>";
        if (x != y)
            return "line " + std::to_string(i + 1) + ":\n  old " + x.substr(0, 700) + "\n  new " + y.substr(0, 700);
    }
    return "same lines";
}

// ---------------------------------------------------------------------------------------------- the two runners
mgh::RunResult runOld(const fs::path& root, const std::vector<std::string>& args, const fs::path& cwd,
                      const EnvList& env = {}) {
    std::vector<std::string> a = {"-I", ps(A.oracle / "scripts" / "experiments" / "run_experiment.py")};
    a.insert(a.end(), args.begin(), args.end());
    a.push_back("--root");
    a.push_back(ps(root));
    return proc(A.python, a, cwd, env, 1200.0);
}
mgh::RunResult runNew(const fs::path& root, std::vector<std::string> args, const fs::path& cwd, const EnvList& env = {}) {
    if (!args.empty() && !startsWith(args[0], "-")) args.insert(args.begin(), "--entry");
    fs::path tool = A.mgEvidence;
    const auto br = std::find(args.begin(), args.end(), "--bin-root");
    if (br != args.end() && br + 1 != args.end()) {  // MG-769 amendment 001 (FZ-01 F3): the frozen folder's copy
        const fs::path frozen = fs::path(*(br + 1)) / "release" / mgh::plant::exeName("mg_evidence");
        if (isFile(frozen)) tool = frozen;
    }
    std::vector<std::string> a = {"run"};
    a.insert(a.end(), args.begin(), args.end());
    for (const std::string& v : {std::string("--root"), ps(root), std::string("--python"), ps(A.python),
                                 std::string("--runner"), ps(A.repo / "scripts" / "experiments" / "run_experiment.py")})
        a.push_back(v);
    return proc(tool, a, cwd, env, 1200.0);
}

struct Pair {
    Tree tOld, tNew;
    mgh::RunResult rOld, rNew;
};
// Both runners on pl.root (run_entry_check.Case.pair).
Pair pair(const std::string& name, const Planted& pl, const std::vector<std::string>& args,
          std::optional<int> wantExit = std::nullopt, const std::string& compareDir = "out",
          const Declared& declared = nullptr, const EnvList& env = {}) {
    const fs::path root = pl.root, park = pl.tmp / ("old-" + name), cmp = root / fs::path(compareDir).make_preferred();
    const std::string gitOld = gitState(root, env);
    Pair p;
    p.rOld = runOld(root, args, pl.tmp, env);
    if (pathExists(cmp)) moveTree(cmp, park);
    const std::string gitNew = gitState(root, env);
    p.rNew = runNew(root, args, pl.tmp, env);
    p.tOld = tree(park);
    p.tNew = tree(cmp);
    const auto cdo = cleanDetails(p.tOld), cdn = cleanDetails(p.tNew);
    if (cdo != cdn) {
        note("  " + name + ": clean_tree details differ: old " + setText(cdo) + " new " + setText(cdn));
        note("  " + name + ": git status before the old run: " + gitOld);
        note("  " + name + ": git status before the new run: " + gitNew);
    }
    Tree to = p.tOld, tn = p.tNew;
    if (declared) {
        for (auto& [k, v] : to) v = declared(k, v);
        for (auto& [k, v] : tn) v = declared(k, v);
    }
    const auto diffs = treeDiff(to, tn);
    expect(p.rOld.exitCode == p.rNew.exitCode, "RE-001",
           name + ": exit old " + std::to_string(p.rOld.exitCode) + " new " + std::to_string(p.rNew.exitCode) + ": " +
               tail(p.rNew.err, 600));
    if (wantExit)
        expect(p.rNew.exitCode == *wantExit, "RE-002",
               name + ": exit " + std::to_string(p.rNew.exitCode) + ", expected " + std::to_string(*wantExit));
    expect(diffs.empty(), "RE-003", name + ": " + joinFirst(diffs, 8));
    for (std::size_t i = 0; i < diffs.size() && i < 3; ++i) {
        if (!startsWith(diffs[i], "bytes differ: ")) continue;
        const std::string k = diffs[i].substr(14);
        note("  " + name + " " + k + ": " + firstLineDiff(to[k], tn[k]));
    }
    const std::string lo = lastLine(p.rOld.out), ln = lastLine(p.rNew.out);
    expect(lo == ln, "RE-004", name + ": outcome line old " + lo + " new " + ln);
    std::vector<fs::path> dirs;
    std::error_code ec;
    if (fs::is_directory(cmp / "r6-dry", ec)) {
        std::vector<fs::path> e;
        for (const auto& d : fs::directory_iterator(cmp / "r6-dry", ec))
            if (startsWith(d.path().filename().string(), "E-")) e.push_back(d.path());
        std::sort(e.begin(), e.end());
        dirs.insert(dirs.end(), e.begin(), e.end());
    }
    if (pathExists(cmp / "reg")) dirs.push_back(cmp / "reg");
    for (const auto& d : dirs) {
        const fs::path rel = d.lexically_relative(cmp);
        const std::string v = equivVerdict(park / rel, d, env);
        expect(v == "identical", "RE-005", name + ": equiv compare " + rel.generic_string() + ": " + v);
    }
    if (pathExists(cmp)) moveTree(cmp, pl.tmp / ("new-" + name));
    return p;
}

JsonValue resultOf(const Tree& t, const std::string& eid) {
    const auto it = t.find("r6-dry/E-" + eid.substr(1) + "/result.json");
    if (it == t.end() || it->second.empty()) return JsonValue{JsonValue::Kind::Object};
    auto v = parse(it->second);
    return v ? *v : JsonValue{JsonValue::Kind::Object};
}
std::string get(const Tree& t, const std::string& k) {
    const auto it = t.find(k);
    return it == t.end() ? std::string() : it->second;
}
std::vector<std::string> dev() { return {"--dev-bin", ps(A.devBin), "--dry-run", "--clock", kClock}; }
std::vector<std::string> cat(std::vector<std::string> a, const std::vector<std::string>& b) {
    a.insert(a.end(), b.begin(), b.end());
    return a;
}
PlantOpts withBins(PlantOpts o = {}) {
    o.bins = true;
    return o;
}
std::string fakeBin(const Planted& pl, const std::string& exeBase) {
    const fs::path fake = pl.tmp / "fakebin";
    fs::create_directories(fake);
    copyFile(A.standin, fake / mgh::plant::exeName(exeBase));
    return ps(fake);
}

// The row of a songs index that lists `file`, by column name. Only for rows without quoted cells.
std::map<std::string, std::string> songRow(const std::string& index, const std::string& file) {
    const auto cells = [](const std::string& line) {
        std::vector<std::string> out(1);
        for (const char c : line) {
            if (c == ',') out.emplace_back();
            else if (c != '\r') out.back() += c;
        }
        return out;
    };
    std::istringstream in(index);
    std::string line;
    std::getline(in, line);
    const auto names = cells(line);
    while (std::getline(in, line)) {
        const auto values = cells(line);
        if (values[0] != file || values.size() != names.size()) continue;
        std::map<std::string, std::string> row;
        for (std::size_t i = 0; i < names.size(); ++i) row[names[i]] = values[i];
        return row;
    }
    return {};
}

// MG-3154: two different songs under one arm, unit and seed, and the first one again, are all kept and listed, and a second run at the same
// time leaves every file of the first as it was. RE-024..RE-028 are new here (the converted script had no such check).
// `side` names the runner: "old" is the older Python version, "new" the subject.
void checkKeptSongs(const Planted& pl, const std::string& side, const Tree& first) {
    const std::string label = "routes, " + side + " runner: ";
    const std::string run = "experiments/E-93/20261201T000000Z";
    const std::string one = get(first, run + "/songs/A/u1_s7.mid"), two = get(first, run + "/songs/A/u1_s7_2.mid");
    expect(startsWith(one, "MThd") && two == one + std::string(1, '\0'), "RE-024",
           label + "the second song of one name changed the first, or is not kept as it was");
    const std::string three = get(first, run + "/songs/A/u1_s7_3.mid");
    expect(!three.empty() && three == one, "RE-028", label + "the same song under one name a third time is not kept beside the others");
    const std::string index = get(first, run + "/songs/index.csv");
    struct Want { const char* file; const std::string& bytes; const char* model; };
    for (const Want& w : {Want{"A/u1_s7.mid", one, "m"}, Want{"A/u1_s7_2.mid", two, ""}, Want{"A/u1_s7_3.mid", three, ""}}) {
        auto row = songRow(index, w.file);
        expect(row["kind"] == "midi" && row["experiment"] == "E93" && row["arm"] == "A" && row["unit"] == "u1" &&
                   row["seed"] == "7" && row["model"] == w.model && row["sha256"] == mgh::sha256Hex(w.bytes),
               "RE-025", label + "songs index row of " + w.file + ": " + index);
    }
    // the first run's output back in place, then the same command at the same time
    mgh::plant::removeTree(pl.root / "out");
    copyTree(pl.tmp / (side + "-routes"), pl.root / "out");
    const Tree before = tree(pl.root / "out" / "experiments");
    const auto args = cat({"E93"}, dev());
    const auto again = side == "old" ? runOld(pl.root, args, pl.tmp) : runNew(pl.root, args, pl.tmp);
    expect(again.exitCode == 0, "RE-026", label + "the second run: exit " + std::to_string(again.exitCode) + ": " + tail(again.err, 600));
    const Tree after = tree(pl.root / "out" / "experiments");
    const std::string firstRun = "E-93/20261201T000000Z/", secondRun = "E-93/20261201T000000Z-2/";
    std::size_t firstFiles = 0, secondFiles = 0;
    bool same = true;
    for (const auto& [k, v] : after) {
        if (startsWith(k, secondRun)) ++secondFiles;
        if (!startsWith(k, firstRun)) continue;
        ++firstFiles;
        const auto old = before.find(k);
        same = same && old != before.end() && old->second == v;
    }
    expect(same && firstFiles > 0 && firstFiles == before.size() && secondFiles == firstFiles, "RE-027",
           label + "the second run changed the first run's songs: " + std::to_string(before.size()) + " files before, " +
               std::to_string(firstFiles) + " after, " + std::to_string(secondFiles) + " of the second run");
}

// E93's analysis step replaced by the one that calls every Context route and keeps three songs of one name.
void plantRoutes(const Planted& pl) {
    copyFile(A.repo / "tests/r6/r7/run_routes_analysis.py", pl.root / "scripts/experiments/e93/analysis.py");
    copyFile(A.repo / "tests/fixtures/r6/main/songs/main-01.mgl", pl.root / "song.mgl");
}

// MG-3154 T011: the kept-songs checks of run_entry's first part alone, short enough for the gate.
void caseKeptSongs() {
    Planted pl(plantEnv, PlantOpts{});
    plantRoutes(pl);
    const Pair p = pair("routes", pl, cat({"E93"}, dev()), 0);
    checkKeptSongs(pl, "old", p.tOld);
    checkKeptSongs(pl, "new", p.tNew);
    note(std::string("r7_kept_songs: ") + (gFailed ? "FAILED" : "OK") + " (" + std::to_string(gCount) + " checks, " + std::to_string(gFailed) + " failed)");
}

// MG-5372: a song that can't be entered in songs/index.csv, or can't be copied, ends the run and is named. New runner only: the
// old one ends such a run with a system error.
void caseIndexFailure() {
    struct Fault { const char* name; std::string start; const char *keep, *song, *code, *source, *text; int listed; };
    const char* const byAnalysis = "ctx.keep_song(src, 'A', 'u1', 7)";
    const char* const byStudio =
        "ctx.studio('release', 'midigenesis_studio_core', ['snapshot', '--input', str(ctx.root / 'song.json'), '--out', "
        "str(ctx.root / 'plan.mid'), '--clock', '2026-01-01T00:00:00Z', '--seed', '7'])";
    const char* const folder = "(songs / 'index.csv').mkdir()";
    // A plan that is there but can't be read, for an administrator too: locked by the analysis on Windows, a pipe elsewhere.
    const char* const besideHeld =
        "import os\n    beside = ctx.root / 'beside.mgl'\n    if os.name == 'nt':\n        import msvcrt\n"
        "        held = open(beside, 'wb+')\n        held.write(b'x' * 64)\n        held.flush()\n        held.seek(0)\n"
        "        msvcrt.locking(held.fileno(), msvcrt.LK_NBLCK, 64)\n    else:\n        os.mkfifo(beside)";
    for (const Fault& f : std::vector<Fault>{
             {"kept by the analysis", folder, byAnalysis, "A/u1_s7.mid", "io.open", "songs_index",
              "songs/index.csv could not be written (io.open); the song A/u1_s7.mid is kept but not listed", 0},
             {"kept from a studio call", folder, byStudio, "release/plan_s7.mid", "io.open", "songs_index",
              "songs/index.csv could not be written (io.open); the song release/plan_s7.mid is kept but not listed", 0},
             {"the second song", "ctx.keep_song(src, 'A', 'u0', 7)\n    (songs / 'index.csv').chmod(0o444)", byAnalysis, "A/u1_s7.mid",
              "io.open", "songs_index", "songs/index.csv could not be written (io.open); the song A/u1_s7.mid is kept but not listed", 1},
             {"not copied", "(songs / 'B').write_bytes(b'in the way')", "ctx.keep_song(src, 'B', 'u1', 7)", "B/u1_s7.mid", "copy_failed",
              "song_copy", "the song B/u1_s7.mid could not be copied into the songs folder", 0},
             {"a file beside the song not copied", besideHeld, "ctx.keep_song(src, 'A', 'u1', 7, sources=(beside,))", "A/u1_s7.mgl", "copy_failed",
              "song_copy", "the file A/u1_s7.mgl could not be copied into the songs folder", 1}}) {
        Planted pl(plantEnv, PlantOpts{});
        const std::string label = std::string("index failure, ") + f.name + ": ";
        // the analysis goes on after an ordinary error, as a careless one would
        writeText(pl.root / "scripts/experiments/e93/analysis.py",
                  std::string("import _common\n\n\ndef analyze(ctx):\n    src = ctx.root / 'one.mid'\n    src.write_bytes(b'MThd planted')\n"
                              "    songs = ctx.song_path('A', 'none', 1).parent.parent\n    ") +
                      f.start + "\n    try:\n        " + f.keep +
                      "\n    except Exception as e:\n        (ctx.root / 'swallowed.txt').write_text(repr(e), encoding='utf-8')\n"
                      "    return _common.contrast([0.4, 0.6, 0.3, 0.8, 0.5, 0.7, 0.2, 0.9, 0.45, 0.55, 0.35, 0.65], mde=0.83)\n");
        const auto r = runNew(pl.root, cat({"E93"}, dev()), pl.tmp);
        const auto res = parseOrEmpty(readOr(pl.dryDir("E93") / "result.json"));
        const std::string outcome = res ? str(member(&*res, "outcome")) : std::string(), reason = res ? str(member(&*res, "reason")) : std::string();
        expect(r.exitCode == 5 && outcome == "not_run", "IF-001",
               label + "exit " + std::to_string(r.exitCode) + ", outcome " + outcome + ": " + tail(r.err, 600));
        expect(reason == std::string("technical_failure: ") + f.text, "IF-002", label + "reason: " + reason);
        expect(contains(r.out + r.err, f.song), "IF-003", label + "the song isn't named on the screen: " + tail(r.out + r.err, 600));
        const std::string att = readOr(pl.dryDir("E93") / "attempts.jsonl");
        const auto holds = [&](const char* key, const char* value) { return contains(att, std::string("\"") + key + "\": \"" + value + "\""); };
        expect(holds("source", f.source) && holds("song", f.song) && holds("reason", f.code), "IF-004",
               label + "attempts.jsonl has no technical_failure line with the song: " + tail(att, 900) + "; the analysis got " + readOr(pl.root / "swallowed.txt"));
        expect(!contains(reason, pl.root.generic_string()) && !contains(reason, ps(pl.root)), "IF-005", label + "the reason holds a full path: " + reason);
        if (std::string(f.source) == "songs_index")
            expect(startsWith(readOr(pl.root / "out/experiments/E-93/20261201T000000Z/songs" / f.song), "MThd"), "IF-006", label + "the song file isn't there");
        std::error_code ec;  // the second song left the index write-protected, which would keep the planted folder from being removed
        fs::permissions(pl.root / "out/experiments/E-93/20261201T000000Z/songs/index.csv", fs::perms::owner_write, fs::perm_options::add, ec);
        const auto man = parseOrEmpty(readOr(pl.dryDir("E93") / "manifest.json"));
        const JsonValue* block = man ? member(&*man, "songs") : nullptr;
        expect(canon(member(block, "count")) == std::to_string(f.listed), "IF-007", label + "the manifest counts a song that isn't listed: " + canon(block));
    }
    note(std::string("r7_index_failure: ") + (gFailed ? "FAILED" : "OK") + " (" + std::to_string(gCount) + " checks, " + std::to_string(gFailed) + " failed)");
}

// ---------------------------------------------------------------------------------------------- run_entry
void caseRunEntry() {
    // 1. every Context route through a stand-in analysis (E93's slot), plus the call-log step
    {
        Planted pl(plantEnv, PlantOpts{});
        plantRoutes(pl);
        Pair p = pair("routes", pl, cat({"E93"}, dev()), 0);
        const std::string att = get(p.tNew, "r6-dry/E-93/attempts.jsonl");
        for (const char* kind : {"\"kind\": \"call\"", "\"kind\": \"setup\"", "\"kind\": \"mcp\"", "\"kind\": \"legacy\"",
                                 "\"kind\": \"exclusion\"", "recorded.no_manifest", "recorded.unlisted",
                                 "recorded.other_run", "recorded.missing", "recorded.hash_mismatch", "\"perturbation\""})
            expect(contains(att, kind), "RE-006", std::string("routes: attempts.jsonl lacks ") + kind);
        std::string idx;
        for (const auto& [k, v] : p.tNew)
            if (endsWith(k, "songs/index.csv") || endsWith(k, "/index.csv")) { idx = v; break; }
        expect(contains(idx, "u1_s7_2.mid") && contains(idx, "\r\n"), "RE-007",
               "routes: songs index lacks the taken-name copy u1_s7_2.mid");
        const fs::path cl = pl.tmp / "calllog.json";
        std::optional<JsonValue> got;
        if (isFile(cl)) got = parse(readText(cl));
        const JsonValue* cases = got ? member(&*got, "cases") : nullptr;
        bool allEq = cases && truthy(cases) && cases->kind == JsonValue::Kind::Array;
        int seen = 0;
        if (cases && cases->kind == JsonValue::Kind::Array) {
            for (const auto& x : cases->items) {
                if (canon(member(&x, "old")) != canon(member(&x, "new"))) allEq = false;
                const JsonValue* o = member(&x, "old");
                if (o && o->kind != JsonValue::Kind::Null) ++seen;
            }
        }
        expect(got && allEq, "RE-008", "call-log step differs from call_log_difference: " + canon(got ? &*got : nullptr));
        expect(got && seen >= 2, "RE-009", "call-log: planted differences not seen");
        // planted extra difference: one changed byte must be reported by both comparisons
        const std::string key = "r6-dry/E-93/result.json";
        Tree planted = p.tNew;
        std::string& r = planted[key];
        const auto at = r.find("\"outcome\": \"");
        if (at != std::string::npos) r.replace(at, 12, "\"outcome\": \"x");
        const auto d = treeDiff(p.tOld, planted);
        expect(d.size() == 1 && d[0] == "bytes differ: " + key, "RE-010", "planted difference not reported");
        const fs::path bad = pl.tmp / "planted-new";
        copyTree(pl.tmp / "new-routes", bad);
        mgh::writeBytes(bad / key, planted[key]);
        const std::string v = equivVerdict(pl.tmp / "old-routes/r6-dry/E-93", bad / "r6-dry/E-93", {});
        expect(v != "identical", "RE-011", "planted difference: equiv compare reported identical");
        checkKeptSongs(pl, "old", p.tOld);
        checkKeptSongs(pl, "new", p.tNew);
    }
    // 2. planted fixture entries, preflight and result faults, an analysis exception
    {
        Planted pl(plantEnv, PlantOpts{});
        struct E { const char* eid; std::vector<std::string> extra; int want; };
        for (const E& e : std::vector<E>{{"E90", {}, 0}, {"E91", {}, 0}, {"E92", {}, 7}, {"E92", {"--use-fallback"}, 0},
                                         {"E94", {}, 0}, {"E95", {}, 5}, {"E97", {}, 5}, {"E96", {}, 7}}) {
            std::string name = e.eid;
            for (const auto& x : e.extra) name += x;
            pair(name, pl, cat(cat({e.eid}, dev()), e.extra), e.want);
        }
        // result fault: a cluster bootstrap below the minimum (stats.CLUSTER_BOOTSTRAPS)
        writeText(pl.root / "scripts/experiments/e94/analysis.py",
                  "import _common\nimport stats\n\n\ndef analyze(ctx):\n    stats.CLUSTER_BOOTSTRAPS.append(2)\n"
                  "    return _common.contrast([0.4, 0.6, 0.3, 0.8, 0.5, 0.7, 0.2, 0.9, 0.45, 0.55, 0.35, 0.65], mde=0.83)\n");
        Pair p = pair("cluster", pl, cat({"E94"}, dev()));
        expect(str(member(&static_cast<const JsonValue&>(resultOf(p.tOld, "E94")), "outcome")) == "not_run", "RE-012",
               "cluster fault not refused by the oracle");
        // result fault: an unknown registry key in the result
        writeText(pl.root / "scripts/experiments/e90/analysis.py",
                  "import _common\n\n\ndef analyze(ctx):\n    r = _common.contrast([0.1, -0.2, 0.05, -0.05, 0.15, -0.1, 0.02, "
                  "-0.12, 0.08, -0.03, 0.04, -0.09], mde=0.83)\n    r['primary']['p_adjusted'] = 0.5\n    return r\n");
        pair("unknown-key", pl, cat({"E90"}, dev()));
        // analysis exception
        writeText(pl.root / "scripts/experiments/e91/analysis.py",
                  "def analyze(ctx):\n    ctx.log('before the crash')\n    raise ValueError('planted crash')\n");
        p = pair("exception", pl, cat({"E91"}, dev()), 7);
        {
            const JsonValue res = resultOf(p.tOld, "E91");
            expect(contains(str(member(&res, "reason")), "analysis_error"), "RE-013", "exception: oracle reason");
        }
        // new only: the analysis step dies without a report
        writeText(pl.root / "scripts/experiments/e91/analysis.py", "import os\n\n\ndef analyze(ctx):\n    os._exit(3)\n");
        {
            const auto r = runNew(pl.root, cat({"E91"}, dev()), pl.tmp);
            const auto res = parseOrEmpty(readOr(pl.dryDir("E91") / "result.json"));
            const std::string reason = res ? str(member(&*res, "reason")) : std::string();
            expect(r.exitCode == 7 && contains(reason, "analysis_step_failed"), "RE-014",
                   "step death: exit " + std::to_string(r.exitCode) + " " + reason);
            mgh::plant::removeTree(pl.root / "out");
        }
        // preflight: changed entry (after the freeze) and a broken frozen file
        const fs::path exp = pl.root / "docs/lab/round6/experiments-r6.md";
        const std::string text = readText(exp);
        writeText(exp, mgh::plant::replaceAll(text, "planted primary of E90", "planted primary of E90 (changed)"));
        pair("changed-entry", pl, cat({"E90"}, dev()), 7);
        writeText(exp, text);
        const fs::path frozen = pl.root / "scripts/experiments/frozen.json";
        const bool had = isFile(frozen);
        const std::string keep = readOr(frozen);
        if (expect(had, "RE-015", "planted root has no frozen.json")) {
            // declared (condition 5): the oracle stops with a traceback (exit 1), the new runner exits 5 naming the file
            mgh::writeBytes(frozen, "{ not json");
            const auto ro = runOld(pl.root, cat({"E90"}, dev()), pl.tmp);
            const auto rn = runNew(pl.root, cat({"E90"}, dev()), pl.tmp);
            expect(ro.exitCode == 1 && contains(ro.err, "Traceback"), "RE-016",
                   "broken frozen: oracle exit " + std::to_string(ro.exitCode));
            expect(rn.exitCode == 5 && contains(rn.err, "frozen.json"), "RE-017",
                   "broken frozen: new exit " + std::to_string(rn.exitCode));
            if (pathExists(pl.root / "out")) mgh::plant::removeTree(pl.root / "out");
            mgh::writeBytes(frozen, keep);
        }
    }
    {
        PlantOpts o;
        o.rules = false;
        Planted pl(plantEnv, o);
        pair("no-rules", pl, cat({"E90"}, dev()));
    }
    {
        PlantOpts o;
        o.validated = false;
        Planted pl(plantEnv, o);
        pair("no-validated-methods", pl, cat({"E90"}, dev()));
    }
    auto reg = [](const Planted& pl) {
        return std::vector<std::string>{"--bin-root", ps(pl.binRoot), "--clock", kClock, "--out", ps(pl.root / "out" / "reg")};
    };
    {
        Planted pl(plantEnv, withBins());
        pair("registered-no-build-record", pl, cat({"E90"}, reg(pl)));
    }
    {
        PlantOpts o = withBins();
        o.evidence = true;
        o.git = true;
        Planted pl(plantEnv, o);
        writeText(pl.root / "stray.txt", "dirty\n");
        pair("dirty-tree", pl, cat({"E90"}, reg(pl)));
    }
    {
        PlantOpts o = withBins();
        o.evidence = true;
        o.overrides = {{"fixture_set_sha256", "\"" + std::string(64, '0') + "\""}};
        Planted pl(plantEnv, o);
        pair("fixture-mismatch", pl, cat({"E90"}, reg(pl)));
    }
    // 3. new only: condition 10, a studio envelope without `ok` stops the run (declared: exit 5, technical_failure)
    {
        Planted pl(plantEnv, PlantOpts{});
        const std::string fake = fakeBin(pl, "midigenesis_studio_core");
        writeText(fs::path(fake) / "studio.json", "{\"schema\": \"planted\", \"result\": {}}\n");
        const auto r = runNew(pl.root, {"E93", "--dev-bin", fake, "--dry-run", "--clock", kClock}, pl.tmp);
        const auto res = parseOrEmpty(readOr(pl.dryDir("E93") / "result.json"));
        const std::string reason = res ? str(member(&*res, "reason")) : std::string();
        expect(r.exitCode == 5 && contains(reason, "technical_failure: missing_key ok"), "RE-018",
               "missing ok: exit " + std::to_string(r.exitCode) + " " + reason);
        const std::string att = readOr(pl.dryDir("E93") / "attempts.jsonl");
        expect(contains(att, "\"source\": \"studio_key\""), "RE-019", "missing ok: no studio_key technical_failure line");
    }
    // 3b. Context.evidence `entry analyze` lists inputs_read and stats_calls in both runners; a stand-in mg_evidence
    // prints a planted envelope. Exit 0 lists the read files in manifest.json; exit 7 entry.refused.outside_run is the
    // analysis's refusal and lists nothing.
    const std::string inputsRead =
        "[{\"path\": \"recorded/call-0001.json\", \"sha256\": \"" + [] { std::string s; for (int i = 0; i < 32; ++i) s += "ab"; return s; }() +
        "\"}, {\"path\": \"songs/A/labels.json\", \"sha256\": \"" + [] { std::string s; for (int i = 0; i < 32; ++i) s += "cd"; return s; }() + "\"}]";
    const std::string okEnv = "{\"ok\": true, \"result\": {\"exclusions\": [], \"technical_failures\": [], "
                              "\"cluster_bootstraps\": [], \"stats_calls\": [{\"function\": \"contrast\", \"method\": "
                              "\"sign_test\"}], \"inputs_read\": " + inputsRead + ", \"result\": {}}}";
    const std::string refusedEnv = "{\"ok\": false, \"error\": {\"code\": \"entry.refused.outside_run\", \"message\": "
                                   "\"run input ../labels.json is outside the run folder\"}}";
    const std::string analysis =
        "def analyze(ctx):\n"
        "    code, env = ctx.evidence(['entry', 'analyze', '--entry', 'E93'])\n"
        "    if code != 0:\n        raise RuntimeError(f'entry analyze exit {code}')\n"
        "    return {'outcome': 'support', 'primary': {'metric': 'planted census', 'estimate': 1.0, "
        "'interval': None, 'p_raw': None, 'mde': 'not_applicable (census of a frozen set)', 'n': 2}}\n";
    struct C3 { const char* name; std::string env; int code; };
    for (const C3& c : std::vector<C3>{{"inputs-read", okEnv, 0}, {"outside-run", refusedEnv, 7}}) {
        Planted pl(plantEnv, PlantOpts{});
        const std::string fake = fakeBin(pl, "mg_evidence");
        writeText(fs::path(fake) / "entry.json", c.env + "\n");
        writeText(fs::path(fake) / "entry.exit", std::to_string(c.code));
        writeText(pl.root / "scripts/experiments/e93/analysis.py", analysis);
        Pair p = pair(c.name, pl, {"E93", "--dev-bin", fake, "--dry-run", "--clock", kClock}, c.code);
        const auto man = parseOrEmpty(get(p.tNew, "r6-dry/E-93/manifest.json"));
        const std::string att = get(p.tNew, "r6-dry/E-93/attempts.jsonl");
        const std::string name = c.name;
        if (c.code == 0) {
            const JsonValue want = mgh::parseJson(inputsRead);
            const JsonValue* ir = man ? member(&*man, "inputs_read") : nullptr;
            expect(canon(ir) == mgh::canonical(want), "RE-020", name + ": manifest inputs_read " + canon(ir));
            expect(contains(att, "\"kind\": \"stats\"") && contains(att, "\"method\": \"sign_test\""), "RE-021",
                   name + ": no stats line");
        } else {
            expect(man && !member(&*man, "inputs_read"), "RE-022", name + ": a refused read is listed");
            const JsonValue res = resultOf(p.tNew, "E93");
            expect(startsWith(str(member(&res, "reason")), "analysis_error"), "RE-023", name + ": reason");
        }
    }
    // 4. the research experiment form (prereg)
    {
        Planted pl(plantEnv, PlantOpts{});
        const fs::path folder = pl.root / "docs/lab/experiments/planted-demo";
        fs::create_directories(folder);
        writeText(folder / "prereg.md", "# Planted prereg\n");
        writeText(folder / "run.py", "import sys\nprint('planted run', sys.argv[1:])\n");
        auto sha = [](const fs::path& p) { return mgh::sha256Hex(mgh::readBytes(p)); };
        writeText(folder / "fixtures.json",
                  "{\"fixtures\": [{\"path\": \"song.json\", \"sha256\": \"" + sha(pl.root / "song.json") + "\"}]}");
        const std::vector<std::string> entry = {"--entry", "docs/lab/experiments/planted-demo/prereg.md"};
        const std::string results = "docs/lab/experiments/planted-demo/results";
        pair("prereg-not-frozen", pl, entry, 7, results);
        writeText(folder / "prereg.lock.json", "{\"prereg_sha256\": \"" + sha(folder / "prereg.md") +
                                                   "\", \"run_sha256\": \"" + sha(folder / "run.py") +
                                                   "\", \"fixtures_sha256\": \"" + sha(folder / "fixtures.json") + "\"}");
        pair("prereg-intact", pl, entry, 0, results);
        const fs::path song = pl.root / "song.json";
        const std::string keep = mgh::readBytes(song);
        mgh::writeBytes(song, keep + " ");
        pair("prereg-fixture", pl, entry, 7, results);
        mgh::writeBytes(song, keep);
        writeText(folder / "run.py", "print('changed')\n");
        pair("prereg-run-changed", pl, entry, 7, results);
    }
    if (gFailed) {
        note("r7_run_entry: FAILED (" + std::to_string(gFailed) + " of " + std::to_string(gCount) + " checks)");
    } else {
        note("r7_run_entry: OK (" + std::to_string(gCount) + " checks)");
    }
}

// ---------------------------------------------------------------------------------------------- run_rendering
const char* const kStandin = R"(import json


def analyze(ctx):
    for note in json.loads((ctx.root / "planted_notes.json").read_text(encoding="utf-8")):
        ctx.log(note)
    if (ctx.root / "planted_raw.json").is_file():  # FR-004: the raw table this run writes (manifest raw_tables)
        (ctx.out_dir / "raw.json").write_bytes((ctx.root / "planted_raw.json").read_bytes())
    return json.loads((ctx.root / "planted_result.json").read_text(encoding="utf-8"))
)";
// FR-004: an analysis declaring its raw table not representable (manifest raw_tables {"not_representable": reason})
const char* const kNotRepresentable = "RAW_TABLE_NOT_REPRESENTABLE = \"planted: per-song rows are not a table\"\n";

// The planted result documents as json.dumps writes them (every render_md branch and the wording guard).
const std::vector<std::pair<std::string, std::string>>& renderCases() {
    static const std::vector<std::pair<std::string, std::string>> c = {
        {"support", R"({"outcome": "support", "primary": {"metric": "planted metric", "estimate": 0.123456789, "interval": [-0.1, 0.35], "interval_method": "bca", "p_raw": 0.01, "test": "wilcoxon_signed_rank_exact", "sided": "two-sided", "mde": 0.5, "mde_unit": "points", "n": 12}, "margin": 0.2, "equivalence": {"outcome": "not_equivalent", "interval90": [-0.05, 0.3], "method": "tost"}})"},
        {"null-quoted", R"({"outcome": "null", "primary": {"metric": "planted metric", "estimate": 0.123456789, "interval": [-0.1, 0.35], "interval_method": null, "p_raw": 0.4, "test": "wilcoxon_signed_rank_exact", "sided": "two-sided", "mde": 0.5, "mde_unit": "points", "n": 12}, "paper_consequence": "no effect at the stated MDE; same as the baseline"})"},
        {"contrary-edges", R"({"outcome": "contrary", "primary": {"metric": "planted metric", "estimate": -1e-05, "interval": [-0.0, 123456789.0], "interval_method": "bca", "p_raw": 1e-05, "test": "wilcoxon_signed_rank_exact", "sided": "two-sided", "mde": 0.1, "mde_unit": "points", "n": 12}})"},
        {"not-estimable-table", R"({"outcome": "not_estimable", "reason": "data gate not met", "coverage": [{"arm": "A", "recorded": 5, "required": 1}, {"arm": "B", "recorded": 0.5, "note": null}]})"},
        {"not-estimable-list", R"({"outcome": "not_estimable", "reason": "line one\r\nline two", "coverage": ["arm A: 5", 3, 0.1, null, true]})"},
        {"census", R"({"outcome": "support"})"},
        {"missing-outcome", R"({"primary": {"metric": "planted metric", "estimate": 0.123456789, "interval": [-0.1, 0.35], "interval_method": "bca", "p_raw": 0.01, "test": "wilcoxon_signed_rank_exact", "sided": "two-sided", "mde": 0.5, "mde_unit": "points", "n": 12}})"},
        {"wording", R"({"outcome": "not_estimable", "reason": "planted wording", "coverage": ["there was no effect here", "no difference between the arms", "the tempo did not change", "it sounds the same as before", "a significant shift", "a non-significant shift", "significantly louder"]})"},
        {"null-no-margin", R"({"outcome": "null", "primary": {"metric": "planted metric", "estimate": 0.123456789, "interval": [-0.2, 0.2], "interval_method": "bca", "p_raw": 0.6, "test": "wilcoxon_signed_rank_exact", "sided": "two-sided", "mde": null, "mde_unit": "points", "n": 12}})"},
    };
    return c;
}

std::string pyQuote(const std::string& s) {  // json.dumps of an ASCII string
    std::string o = "\"";
    for (char c : s) {
        if (c == '"' || c == '\\') o += '\\';
        o += c;
    }
    return o + "\"";
}
void plantRender(const Planted& pl, const std::string& result, const std::vector<std::string>& notes = {}) {
    writeText(pl.root / "scripts/experiments/e90/analysis.py", kStandin);
    writeText(pl.root / "planted_result.json", result);
    std::string n = "[";
    for (std::size_t i = 0; i < notes.size(); ++i) n += (i ? ", " : "") + pyQuote(notes[i]);
    writeText(pl.root / "planted_notes.json", n + "]");
}

// The declared 5.3 field: runner-run.json `command` names the runner that ran; the new runner's manifest.json hash
// there is declared too (it holds the run_environment block the oracle's has not).
std::string declaredCommand(const std::string& key, const std::string& data) {
    if (!endsWith(key, "runner-run.json")) return data;
    auto doc = parse(data);
    if (!doc) return data + "\n(unparseable runner-run.json)";
    JsonValue d;
    d.kind = JsonValue::Kind::String;
    d.text = "declared";
    doc->members["command"] = d;
    auto it = doc->members.find("files_sha256");
    if (it != doc->members.end() && it->second.kind == JsonValue::Kind::Object && it->second.find("manifest.json"))
        it->second.members["manifest.json"] = d;
    std::string out;
    mgh::pytext::pyDumps(out, *doc, ", ", ": ");  // json.dumps(doc, sort_keys=True)
    return out;
}

std::string homeFolder() {
#ifdef _WIN32
    const char* h = std::getenv("USERPROFILE");
#else
    const char* h = std::getenv("HOME");
#endif
    return h ? h : "";
}
std::vector<std::string> filesUnder(const fs::path& folder) {
    std::vector<std::string> out;
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return out;
    for (auto it = fs::recursive_directory_iterator(folder, ec); !ec && it != fs::recursive_directory_iterator();
         it.increment(ec))
        if (it->is_regular_file()) out.push_back(it->path().string());
    std::sort(out.begin(), out.end());
    return out;
}
// Files under folder holding the home folder or any of paths (native, '/' and JSON-escaped forms).
std::vector<std::string> homePaths(const fs::path& folder, const std::string& home, const std::vector<std::string>& paths = {}) {
    std::set<std::string> needles;
    std::vector<std::string> all = {home};
    all.insert(all.end(), paths.begin(), paths.end());
    for (const auto& p : all) {
        if (p.empty()) continue;
        needles.insert(p);
        needles.insert(mgh::plant::replaceAll(p, "\\", "/"));
        needles.insert(mgh::plant::replaceAll(p, "\\", "\\\\"));
    }
    std::vector<std::string> out;
    for (const auto& f : filesUnder(folder)) {
        const std::string data = mgh::readBytes(f);
        for (const auto& n : needles)
            if (contains(data, n)) { out.push_back(fs::path(f).filename().string()); break; }
    }
    return out;
}
std::vector<std::string> absolutePaths(const fs::path& folder) {
    std::vector<std::string> out;
    for (const auto& f : filesUnder(folder))
        for (const auto& h : mgh::pytext::absoluteHits(mgh::readBytes(f))) out.push_back(fs::path(f).filename().string() + ": " + h);
    return out;
}

void caseRunRendering() {
    const auto& cases = renderCases();
    const std::vector<std::string> d = dev();
    {
        Planted pl(plantEnv, PlantOpts{});
        for (const auto& [name, result] : cases) {
            plantRender(pl, result, {"planted note of " + name});
            const auto t0 = std::chrono::steady_clock::now();
            Pair p = pair(name, pl, cat({"E90"}, d));
            const auto res = parseOrEmpty(get(p.tNew, "r6-dry/E-90/result.json"));
            char secs[32];
            std::snprintf(secs, sizeof secs, "%.2f",
                          std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
            note(name + ": both runs " + secs + " s; outcome " + (res ? str(member(&*res, "outcome")) : "") + " " +
                 (res ? str(member(&*res, "reason")) : ""));
            if (name == "wording") {
                const std::string md = get(p.tNew, "r6-dry/E-90/deviations.md");
                std::size_t n = 0, at = 0;
                while ((at = md.find("wording guard: result.md line", at)) != std::string::npos) { ++n; at += 10; }
                expect(n >= 5, "RR-001", "wording: guard lines " + md);
            }
        }
        // FR-004 raw_tables: a raw.json the run wrote, then a declared not-representable reason
        plantRender(pl, cases[0].second);
        writeText(pl.root / "planted_raw.json", R"({"rows": [[1, 2.5, "a"], [2, null, "b"]]})");
        Pair p = pair("raw-json", pl, cat({"E90"}, d));
        auto man = parseOrEmpty(get(p.tNew, "r6-dry/E-90/manifest.json"));
        {
            const JsonValue* rt = man ? member(&*man, "raw_tables") : nullptr;
            std::set<std::string> keys;
            if (rt && rt->kind == JsonValue::Kind::Object) for (const auto& [k, v] : rt->members) keys.insert(k);
            if (rt && rt->kind == JsonValue::Kind::Array) for (const auto& v : rt->items) keys.insert(canon(&v));
            expect(keys == std::set<std::string>{"raw.json"}, "RR-002", "raw-json: raw_tables " + canon(rt));
        }
        fs::remove(pl.root / "planted_raw.json");
        writeText(pl.root / "scripts/experiments/e90/analysis.py", std::string(kNotRepresentable) + kStandin);
        p = pair("raw-not-representable", pl, cat({"E90"}, d));
        man = parseOrEmpty(get(p.tNew, "r6-dry/E-90/manifest.json"));
        {
            const JsonValue* rt = man ? member(&*man, "raw_tables") : nullptr;
            expect(str(member(rt, "not_representable")) == "planted: per-song rows are not a table", "RR-003",
                   "raw-not-representable: raw_tables " + canon(rt));
        }
        plantRender(pl, cases[0].second);
        const std::vector<std::string> ev = {"--evidence-dir", ps(pl.root / "out" / "evidence")};
        p = pair("evidence-dir", pl, cat(cat({"E90"}, d), ev), std::nullopt, "out", declaredCommand);
        bool any = false;
        for (const auto& [k, v] : p.tNew) any = any || endsWith(k, "runner-run.json");
        expect(any, "RR-004", "evidence-dir: runner-run.json not written");
        auto command = [](const fs::path& rr) {
            const auto c = isFile(rr) ? parse(readText(rr)) : std::optional<JsonValue>(JsonValue{JsonValue::Kind::Object});
            return c ? str(member(&*c, "command")) : std::string();
        };
        std::string cmd = command(pl.tmp / "new-evidence-dir" / "evidence" / "runner-run.json");
        expect(startsWith(cmd, "mg_evidence run --entry E90"), "RR-005", "runner-run.json command " + cmd);
        const std::string home = homeFolder();
        auto held = homePaths(pl.tmp / "new-evidence-dir", home);
        expect(held.empty(), "RR-006", "a written file holds the home-directory path");
        expect(contains(cmd + " ", " --dev-bin <dev-bin> "), "RR-007", "runner-run.json --dev-bin not a placeholder " + cmd);
        auto abs = absolutePaths(pl.tmp / "new-evidence-dir");
        expect(abs.empty(), "RR-008", "written files hold absolute paths: " + joinFirst(abs, 6));
        // MAC-TEST-036: the same with the dev-bin under the home folder (HOME and USERPROFILE pointed at the dev-bin's
        // parent for this pair's processes): no written file holds the home folder, the dev-bin path or any absolute
        // path. mg_evidence writes the <dev-bin> placeholder; the oracle writes ~/<rest> there.
        std::error_code ec;
        const fs::path devBin = fs::weakly_canonical(fs::absolute(A.devBin), ec).make_preferred();
        const std::string fakeHome = ps(devBin.parent_path());
        const EnvList homeEnv = {{"HOME", fakeHome}, {"USERPROFILE", fakeHome}};
        plantRender(pl, cases[0].second);
        p = pair("evidence-dir-home", pl, cat(cat({"E90"}, d), ev), std::nullopt, "out", declaredCommand, homeEnv);
        cmd = command(pl.tmp / "new-evidence-dir-home" / "evidence" / "runner-run.json");
        expect(contains(cmd + " ", " --dev-bin <dev-bin> "), "RR-009", "home: runner-run.json command " + cmd);
        for (const std::string side : {"old", "new"}) {
            held = homePaths(pl.tmp / (side + "-evidence-dir-home"), fakeHome, {ps(devBin)});
            expect(held.empty(), "RR-010", "home (" + side + "): written files hold the home or dev-bin path: " + joinFirst(held, 8));
        }
        abs = absolutePaths(pl.tmp / "new-evidence-dir-home");
        expect(abs.empty(), "RR-011", "home: written files hold absolute paths: " + joinFirst(abs, 6));
        // new only: non-finite number (declared allow_nan difference) and an unwritable evidence dir
        writeText(pl.root / "planted_result.json", R"({"outcome": "support", "primary": {"estimate": Infinity}})");
        auto r = runNew(pl.root, cat({"E90"}, d), pl.tmp);
        expect(r.exitCode == 5, "RR-012", "non-finite: exit " + std::to_string(r.exitCode) + " " + tail(r.err, 300));
        if (pathExists(pl.root / "out")) mgh::plant::removeTree(pl.root / "out");
        plantRender(pl, cases[0].second);
        const fs::path blocker = pl.tmp / "a-file";
        writeText(blocker, "x");
        r = runNew(pl.root, cat(cat({"E90"}, d), {"--evidence-dir", ps(blocker / "sub")}), pl.tmp);
        expect(r.exitCode == 3, "RR-013", "unwritable evidence dir: exit " + std::to_string(r.exitCode) + " " + tail(r.err, 300));
    }
    // row O5: the committed result.md files as text only (git ls-files; out/ never walked)
    const auto ls = proc(A.git, {"-C", ps(A.repo), "ls-files", "*result.md"}, {}, {}, 60.0);
    std::vector<std::string> files;
    {
        std::istringstream in(ls.out);
        std::string w;
        while (in >> w) files.push_back(w);
    }
    expect(!files.empty(), "RR-014", "O5: no committed result.md files");
    std::vector<std::string> listed;
    for (const auto& rel : files)
        if (!startsWith(rel, "out/")) listed.push_back(rel);
    // the old side: run_experiment.wording_problems of the repository's runner, one JSON line per file
    const std::string script =
        "import json, sys\nfrom pathlib import Path\nrepo = Path(sys.argv[1])\n"
        "sys.path.insert(0, str(repo / 'scripts' / 'experiments'))\nimport run_experiment as R\n"
        "for rel in sys.stdin.read().split():\n"
        "    text = (repo / rel).read_text(encoding='utf-8')\n"
        "    print(json.dumps([[p['line'], p['rule'], p['text']] for p in R.wording_problems(text)]))\n";
    std::string stdinText;
    for (const auto& rel : listed) stdinText += rel + "\n";
    const auto oracle = proc(A.python, {"-I", "-c", script, ps(A.repo)}, {}, {}, 600.0, stdinText);
    const auto oldLines = mgh::pytext::splitLines(oracle.out);
    for (std::size_t i = 0; i < listed.size(); ++i) {
        const std::string& rel = listed[i];
        std::optional<JsonValue> old = i < oldLines.size() ? parse(oldLines[i]) : std::nullopt;
        const auto r = proc(A.mgEvidence, {"result", "wording", ps(A.repo / rel), "--root", ps(A.repo), "--json"}, {}, {}, 120.0);
        std::optional<JsonValue> nw;
        if (auto doc = parse(r.out)) {
            const JsonValue* res = member(&*doc, "result");
            JsonValue empty{JsonValue::Kind::Object};
            if (!res || res->kind != JsonValue::Kind::Object) res = &empty;
            std::vector<const JsonValue*> xs;
            const JsonValue* fl = member(res, "files");
            if (truthy(fl) && fl->kind == JsonValue::Kind::Array) for (const auto& x : fl->items) xs.push_back(&x);
            else xs.push_back(res);
            JsonValue arr{JsonValue::Kind::Array};
            bool ok = true;
            for (const JsonValue* x : xs) {
                const JsonValue* found = member(x, "problems");
                if (!truthy(found)) found = member(x, "findings");
                if (!truthy(found)) continue;
                if (found->kind != JsonValue::Kind::Array) { ok = false; break; }
                for (const auto& f : found->items) {
                    const JsonValue *l = member(&f, "line"), *ru = member(&f, "rule"), *tx = member(&f, "text");
                    if (!l || !ru || !tx) { ok = false; break; }
                    JsonValue t{JsonValue::Kind::Array};
                    t.items = {*l, *ru, *tx};
                    arr.items.push_back(t);
                }
            }
            if (ok) nw = arr;
        }
        expect(old && nw && mgh::canonical(*old) == mgh::canonical(*nw), "RR-015",
               "O5 " + rel + ": old " + canon(old ? &*old : nullptr).substr(0, 300) + " new " +
                   (nw ? mgh::canonical(*nw).substr(0, 300) : std::string("None")));
    }
    if (gFailed) note("r7_run_rendering: FAIL (" + std::to_string(gFailed) + " of " + std::to_string(gCount) + " checks)");
    else note("r7_run_rendering: OK (" + std::to_string(gCount) + " checks)");
}

// ---------------------------------------------------------------------------------------------- runner_context
// Declared extras of ForwardingContext (state_file, tool) are left out of the attribute note.
const char* const kAttrs = R"(import json
from pathlib import Path

DECLARED_EXTRA = {'state_file', 'tool'}


def plain(v):
    if isinstance(v, Path):
        return v.as_posix()
    if isinstance(v, (set, frozenset)):
        return sorted(plain(x) for x in v)
    if isinstance(v, dict):
        return {str(k): plain(x) for k, x in v.items()}
    if isinstance(v, (list, tuple)):
        return [plain(x) for x in v]
    if hasattr(v, "__dict__"):  # an object (freeze.Entry): its class and fields, never its repr (a memory address)
        return {"__class__": type(v).__name__, **plain(vars(v))}
    return v if v is None or isinstance(v, (str, int, float, bool)) else repr(v)


def analyze(ctx):
    attrs = {k: plain(v) for k, v in sorted(vars(ctx).items()) if not k.startswith("_") and k not in DECLARED_EXTRA}
    ctx.log("attrs: " + json.dumps(attrs, sort_keys=True))
    for program, cfg in (("midigenesis", "release"), ("midigenesis_studio_core", "no-such-config")):
        try:
            ctx.studio(cfg, program, ["info"])
            ctx.log("no exception")
        except Exception as e:
            ctx.log(f"{type(e).__name__}: {e}")
    return {"outcome": "not_estimable", "reason": "planted context check", "coverage": ["planted"]}
)";
const char* const kCrash = R"(def analyze(ctx):
    ctx.studio("no-such-config", "midigenesis_studio_core", ["info"])
    return {"outcome": "not_estimable", "reason": "unreachable", "coverage": []}
)";

JsonValue attrsOf(const Tree& t) {
    for (const auto& ln : mgh::pytext::splitLines(get(t, "r6-dry/E-90/deviations.md")))
        if (startsWith(ln, "- attrs: "))
            if (auto v = parse(ln.substr(9))) return *v;
    return JsonValue{JsonValue::Kind::Object};
}
std::vector<std::string> nameDifference(const JsonValue& a, const JsonValue& b) {
    std::vector<std::string> out;
    for (const auto& [k, v] : a.members) if (!b.find(k)) out.push_back(k);
    for (const auto& [k, v] : b.members) if (!a.find(k)) out.push_back(k);
    std::sort(out.begin(), out.end());
    return out;
}

void caseRunnerContext() {
    {
        Planted pl(plantEnv, PlantOpts{});
        const fs::path analysis = pl.root / "scripts/experiments/e90/analysis.py";
        writeText(analysis, kAttrs);
        Pair p = pair("attributes", pl, cat({"E90"}, dev()), 0);
        const JsonValue old = attrsOf(p.tOld), nw = attrsOf(p.tNew);
        bool complete = !old.members.empty();
        for (const char* k : {"root", "entry", "out_dir", "songs_dir", "bin_dirs", "seq", "notes"})
            complete = complete && old.find(k);
        std::string names;
        for (const auto& [k, v] : old.members) names += (names.empty() ? "" : ", ") + k;
        expect(complete, "RC-001", "attributes: note missing or incomplete [" + names + "]");
        const auto nd = nameDifference(old, nw);
        expect(nd.empty(), "RC-002", "attributes: names differ " + joinFirst(nd, 50));
        std::vector<std::string> diff;
        for (const auto& [k, v] : old.members)
            if (const JsonValue* x = nw.find(k); x && mgh::canonical(v) != mgh::canonical(*x)) diff.push_back(k);
        expect(nd.empty() && diff.empty(), "RC-003", "attributes: values differ " + joinFirst(diff, 50));
        const std::string md = get(p.tNew, "r6-dry/E-90/deviations.md");
        expect(contains(md, "- ValueError: ") && contains(md, "- RuntimeError: "), "RC-004",
               "exception types not preserved: " + tail(md, 600));
        // planted failing verdict: one extra attribute name must be reported
        JsonValue extra = nw;
        extra.members["planted_extra"] = mgh::parseJson("1");
        const auto pe = nameDifference(old, extra);
        expect(pe.size() == 1 && pe[0] == "planted_extra", "RC-005", "planted extra attribute not reported");
        writeText(analysis, kCrash);
        p = pair("crash", pl, cat({"E90"}, dev()), 7);
        const JsonValue res = resultOf(p.tNew, "E90");
        expect(str(member(&res, "outcome")) == "not_run" && str(member(&res, "reason")) == "analysis_error: RuntimeError",
               "RC-006", "crash: " + str(member(&res, "outcome")) + " " + str(member(&res, "reason")));
    }
    if (gFailed) note("r7_runner_context: FAILED (" + std::to_string(gFailed) + " of " + std::to_string(gCount) + " checks)");
    else note("r7_runner_context: OK (" + std::to_string(gCount) + " checks)");
}

std::string option(int argc, char** argv, const std::string& name) {
    for (int i = 0; i + 1 < argc; ++i)
        if (argv[i] == name) return argv[i + 1];
    return std::string();
}

}  // namespace

MG_TEST_MAIN_ARGS(r7_run_harness, int argc, char** argv) {
    A.kase = option(argc, argv, "--case");
    A.mgEvidence = option(argc, argv, "--mg-evidence");
    A.devBin = option(argc, argv, "--dev-bin");
    A.standin = option(argc, argv, "--standin");
    A.repo = option(argc, argv, "--repo");
    A.python = option(argc, argv, "--python");
    A.git = option(argc, argv, "--git");
    const char* oracle = std::getenv("MG_R7_ORACLE_RUNNER");
    if (A.kase.empty() || A.mgEvidence.empty() || A.devBin.empty() || A.repo.empty() || A.python.empty() || A.git.empty()) {
        std::cout << "r7_run_harness: --case, --mg-evidence, --dev-bin, --repo, --python and --git are required" << std::endl;
        return 2;
    }
    if (!oracle || !*oracle) {
        std::cout << "FAIL RE-000: MG_R7_ORACLE_RUNNER is not set (the evidence.r7_oracle_runner export)" << std::endl;
        return 1;
    }
    A.oracle = oracle;
    plantEnv.repo = A.repo;
    plantEnv.python = A.python;
    plantEnv.git = A.git;
    plantEnv.midigenesis = ps(A.devBin / mgh::plant::exeName("midigenesis"));
    plantEnv.studio = ps(A.devBin / mgh::plant::exeName("midigenesis_studio_core"));
    try {
        if (A.kase == "run_entry") {
            if (A.standin.empty()) {
                std::cout << "r7_run_harness: run_entry needs --standin" << std::endl;
                return 2;
            }
            caseRunEntry();
        } else if (A.kase == "kept_songs") {
            caseKeptSongs();
        } else if (A.kase == "index_failure") {
            caseIndexFailure();
        } else if (A.kase == "run_rendering") {
            caseRunRendering();
        } else if (A.kase == "runner_context") {
            caseRunnerContext();
        } else {
            std::cout << "r7_run_harness: unknown case " << A.kase << std::endl;
            return 2;
        }
    } catch (const std::exception& e) {
        std::cout << "FAIL RE-000: " << A.kase << " stopped: " << e.what() << std::endl;
        return 1;
    }
    return gFailed ? 1 : 0;
}
