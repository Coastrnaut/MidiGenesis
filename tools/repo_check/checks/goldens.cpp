// goldens (MG-859, R6-284): the golden front end of MG-651 (RP-170 P2/P3), formerly scripts/update_goldens.py.
//   mg_repo_check goldens check-pins [--root DIR] [--files LIST]
//   mg_repo_check goldens update --step preflight|mcp|pins|report ...   (driven by cmake/goldens_update.cmake)
//   mg_repo_check goldens changed-lines DIR_A DIR_B
//   mg_repo_check goldens serve-planted --registry F --version X --model-ref-sha H --schema-sha H [--verbose]
//                                       [--drop TOOL] [--break nojsonrpc|both|extra]
// Classes (default all, in this order): mcp (MCP stdio interop goldens and the shared tool catalogue), regression
// (`regression_tool check`, else `repin` with the reason), journeys (`round5_journeys_check --write-oracles`), pins
// (tests/fixtures/pins-manifest.json; a determinism value never changes in place). The CMake front end runs every
// program (git, tests/cmake/mcp_stdio_test.cmake, mg_core_tests); this subcommand makes every decision and writes
// every golden, snapshot and report. Exit 0 OK, 1 FAIL or pin problems, 2 REFUSED (nothing written) or usage.
// Offline: the report holds paths, hashes, counts, tool names, the reason and the revision.
#include <iostream>
#include <iterator>
#include <set>

#include "checks/golden_util.h"

namespace mg::repo_check {
namespace {

using goldenutil::Plan;
using goldenutil::startsWith;
using goldenutil::endsWith;

const std::vector<std::string> kClasses = {"mcp", "regression", "journeys", "catalogs", "pins"};
const std::string kDefaultClasses = "mcp,regression,journeys,catalogs,pins";
// C7 (2026-12-06): the studio catalogs, regenerated together from the built programs so one update covers every page
// and the Python client's generated api block (they all follow the studio registration table).
const std::vector<std::string> kStudioCatalogs = {"tests/resources/generated/reference/cli/command-catalog.md",
                                                  "tests/resources/generated/reference/cli/studio-action-audit.json",
                                                  "tests/resources/generated/reference/cli/studio-action-audit.md",
                                                  "scripts/experiments/studio.py"};
const std::string kInterop = "tests/fixtures/mcp/interop";
const std::string kCatalog = kInterop + "/tools.catalog.txt";
const std::set<std::string> kOversized = {"noise"};
const std::string kManifest = "tests/fixtures/pins-manifest.json";
const std::vector<std::string> kPinClasses = {"determinism", "behaviour", "input"};

struct Refused {
    std::string text;
};
struct Failure {
    std::string text;
};

// ------------------------------------------------------------------------------------------------ helpers
bool validUtf8(std::string_view s) {
    for (std::size_t i = 0; i < s.size();) {
        const auto c = static_cast<unsigned char>(s[i]);
        int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : (c >> 3) == 30 ? 4 : 0;
        if (n == 0 || i + n > s.size()) return false;
        unsigned cp = n == 1 ? c : n == 2 ? (c & 0x1F) : n == 3 ? (c & 0x0F) : (c & 0x07);
        for (int k = 1; k < n; ++k) {
            const auto d = static_cast<unsigned char>(s[i + k]);
            if ((d & 0xC0) != 0x80) return false;
            cp = (cp << 6) | (d & 0x3F);
        }
        if ((n == 2 && cp < 0x80) || (n == 3 && cp < 0x800) || (n == 4 && (cp < 0x10000 || cp > 0x10FFFF)) ||
            (cp >= 0xD800 && cp <= 0xDFFF))
            return false;
        i += n;
    }
    return true;
}

bool isHex(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }

// re.findall(r"(?<![0-9A-Fa-f])[0-9a-f]{64}(?![0-9A-Fa-f])", text): maximal hex runs of exactly 64 lower-case digits.
std::vector<std::string> hex64(std::string_view text) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < text.size();) {
        if (!isHex(text[i])) {
            ++i;
            continue;
        }
        std::size_t j = i;
        bool lower = true;
        while (j < text.size() && isHex(text[j])) {
            if (text[j] >= 'A' && text[j] <= 'F') lower = false;
            ++j;
        }
        if (j - i == 64 && lower) out.emplace_back(text.substr(i, 64));
        i = j;
    }
    return out;
}

std::string pyStr(const py::Value* v, const std::string& missing) { return v ? py::str(*v) : missing; }

std::string pinClassesRepr() { return "('determinism', 'behaviour', 'input')"; }

// ------------------------------------------------------------------------------------------------ pins (P3)
std::map<std::string, std::vector<std::string>> scanLiterals(const fs::path& root, const std::vector<std::string>& files,
                                                             const std::vector<std::string>& roots) {
    std::vector<std::string> prefixes;
    for (auto r : roots) {
        while (!r.empty() && r.back() == '/') r.pop_back();
        prefixes.push_back(r + "/");
    }
    std::map<std::string, std::vector<std::string>> out;
    for (const auto& rel : files) {
        if (rel == kManifest) continue;
        bool under = false;
        for (const auto& p : prefixes) under = under || startsWith(rel, p);
        if (!under) continue;
        const auto text = goldenutil::readBytes(root / pathFromUtf8(rel));
        if (!text || !validUtf8(*text)) continue;
        auto hits = hex64(*text);
        if (!hits.empty()) out[rel] = std::move(hits);
    }
    return out;
}

std::string registeredTests(const fs::path& root, const std::vector<std::string>& files) {
    std::set<std::string> names;
    for (const auto& rel : files) {
        if (startsWith(rel, "tests/") && (endsWith(rel, "CMakeLists.txt") || endsWith(rel, ".cmake"))) {
            if (auto t = readText(root / pathFromUtf8(rel))) names.insert(*t);
        } else if (startsWith(rel, "tests/unit/test_") && endsWith(rel, ".cpp")) {
            const std::string base = rel.substr(rel.rfind('/') + 1);
            names.insert(" " + base.substr(0, base.size() - 4) + " ");
        }
    }
    return goldenutil::join({names.begin(), names.end()}, "\n");
}

std::optional<py::Value> loadManifest(const fs::path& root) {
    const auto text = py::readText(root / pathFromUtf8(kManifest));
    if (!text) return std::nullopt;
    std::string err;
    auto v = py::loads(*text, &err);
    if (!v) throw Failure{"Expecting value: " + err};
    return v;
}

std::vector<std::string> rootsOf(const py::Value& m) {
    std::vector<std::string> roots = {"tests", "include"};
    if (const auto* r = m.find("roots")) {
        roots.clear();
        for (const auto& x : r->items()) roots.push_back(x.str());
    }
    return roots;
}

struct PinResult {
    std::vector<std::string> problems;
    std::size_t files = 0;
    std::size_t literals = 0;
};

PinResult checkPins(const fs::path& root, const std::vector<std::string>& files) {
    PinResult res;
    const auto m = loadManifest(root);
    if (!m) {
        res.problems.push_back(kManifest + ": missing");
        return res;
    }
    const py::Value* schema = m->find("schema");
    if (!schema || !schema->isStr() || schema->str() != "mg.pins.manifest/1")
        res.problems.push_back(kManifest + ": schema must be mg.pins.manifest/1");
    const auto lits = scanLiterals(root, files, rootsOf(*m));
    std::map<std::string, py::Value> entries;
    if (const auto* fl = m->find("files"))
        for (const auto& e : fl->items()) entries[e["path"].str()] = e;
    const std::string cmakeText = registeredTests(root, files);
    for (const auto& [rel, hits] : lits)
        if (!entries.count(rel))
            res.problems.push_back(rel + ": unlisted (" + std::to_string(hits.size()) +
                                   " SHA-256 literal(s) without a class)");
    for (const auto& [rel, e] : entries) {
        const py::Value* clsV = e.find("class");
        const std::string cls = clsV && clsV->isStr() ? clsV->str() : std::string();
        const bool known = clsV && clsV->isStr() && std::find(kPinClasses.begin(), kPinClasses.end(), cls) != kPinClasses.end();
        if (!known)
            res.problems.push_back(rel + ": class " + (clsV ? py::repr(*clsV) : "None") + " not in " + pinClassesRepr());
        std::error_code ec;
        if (!fs::is_regular_file(root / pathFromUtf8(rel), ec)) {
            res.problems.push_back(rel + ": missing file");
            continue;
        }
        const auto it = lits.find(rel);
        const std::vector<std::string> found = it == lits.end() ? std::vector<std::string>{} : it->second;
        if (cls != "behaviour") {
            const py::Value* cnt = e.find("count");
            const bool same = cnt && py::eq(*cnt, py::Value::integer(static_cast<long long>(found.size())));
            if (!same)
                res.problems.push_back(rel + ": count " + pyStr(cnt, "None") + " != " + std::to_string(found.size()));
        }
        if (cls == "determinism") {
            const std::set<std::string> have(found.begin(), found.end());
            const py::Value* vals = e.find("values");
            if (vals && vals->isArr())
                for (const auto& v : vals->items())
                    if (!have.count(py::str(v)))
                        res.problems.push_back(rel + ": determinism value " + py::str(v) +
                                               " changed in place (add a new version with a reason and keep the old value)");
            if (!vals || !vals->truthy()) res.problems.push_back(rel + ": determinism entry without recorded values");
        }
        if (cls == "behaviour") {
            const py::Value* pc = e.find("property_check");
            std::string test, what;
            if (pc && pc->isObj()) {
                if (const auto* t = pc->find("test"); t && t->isStr()) test = py::strip(t->str());
                if (const auto* w = pc->find("what"); w && w->isStr()) what = py::strip(w->str());
            }
            if (test.empty() || what.empty())
                res.problems.push_back(rel + ": behaviour without property check");
            else if (cmakeText.find(test) == std::string::npos)
                res.problems.push_back(rel + ": property check test " + test + " not registered");
        }
        const py::Value* why = e.find("why");
        if (py::strip(why ? py::str(*why) : std::string()).empty()) res.problems.push_back(rel + ": entry without why");
    }
    res.files = entries.size();
    for (const auto& [rel, hits] : lits) res.literals += hits.size();
    return res;
}

int runCheckPins(const Context& ctx) {
    const auto files = listFiles(ctx.root, ctx.files);
    PinResult r;
    try {
        r = checkPins(ctx.root, files);
    } catch (const Failure& f) {
        std::cout << "pins: error " << f.text << "\n";
        return kExitError;
    }
    for (const auto& p : r.problems) std::cout << "pins: " << p << "\n";
    if (!r.problems.empty()) {
        std::cout << "pins: FAIL " << r.problems.size() << " problems\n";
        return kExitDefects;
    }
    std::cout << "pins: OK " << r.files << " files " << r.literals << " literals\n";
    return kExitOk;
}

void regenPins(const fs::path& root, const std::vector<std::string>& files) {
    auto m = loadManifest(root);
    if (!m) throw Failure{kManifest + " missing: create it with rules first"};
    const auto lits = scanLiterals(root, files, rootsOf(*m));
    std::map<std::string, py::Value> old;
    if (const auto* fl = m->find("files"))
        for (const auto& e : fl->items()) old[e["path"].str()] = e;
    std::set<std::string> rels;
    for (const auto& [k, v] : lits) rels.insert(k);
    for (const auto& [k, v] : old) rels.insert(k);
    py::Value out = py::Value::array();
    std::vector<std::string> errors;
    for (const auto& rel : rels) {
        const auto it = lits.find(rel);
        const std::vector<std::string> found = it == lits.end() ? std::vector<std::string>{} : it->second;
        py::Value e = old.count(rel) ? old[rel] : py::Value::object();
        if (e.keys().empty()) {
            const py::Value* rule = nullptr;
            if (const auto* rules = m->find("rules"))
                for (const auto& r : rules->items())
                    if (goldenutil::fnmatch(rel, r["glob"].str())) {
                        rule = &r;
                        break;
                    }
            if (!rule) {
                errors.push_back(rel + ": no rule classifies it; add a rule or an entry to " + kManifest);
                continue;
            }
            e.set("path", py::Value::string(rel));
            e.set("class", (*rule)["class"]);
            e.set("why", (*rule)["why"]);
            if (const auto* pc = rule->find("property_check"); pc && pc->truthy()) e.set("property_check", *pc);
        }
        const std::string cls = e.find("class") && e["class"].isStr() ? e["class"].str() : std::string();
        if (found.empty()) {
            if (cls == "determinism") errors.push_back(rel + ": determinism file lost all its values");
            continue;
        }
        if (cls == "determinism") {
            const std::set<std::string> have(found.begin(), found.end());
            if (const auto* vals = e.find("values"); vals && vals->isArr())
                for (const auto& v : vals->items())
                    if (!have.count(py::str(v))) {
                        errors.push_back(rel + ": determinism value " + py::str(v) + " changed in place");
                        break;
                    }
            e.set("values", goldenutil::strList({have.begin(), have.end()}));
        }
        e.set("count", py::Value::integer(static_cast<long long>(found.size())));
        py::Value kept = py::Value::object();
        for (const char* k : {"path", "class", "count", "values", "property_check", "why"})
            if (const auto* v = e.find(k)) kept.set(k, *v);
        out.push(kept);
    }
    if (!errors.empty()) throw Failure{goldenutil::join(errors, "\n")};
    m->set("files", out);
    if (!writeText(root / pathFromUtf8(kManifest), py::dumps(*m, 2, true) + "\n"))
        throw Failure{"cannot write " + kManifest};
}

// ------------------------------------------------------------------------------------------------ update steps
std::vector<std::string> globNames(const fs::path& dir, std::string_view prefix, std::string_view suffix) {
    std::vector<std::string> out;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        const std::string name = utf8(it->path().filename());
        if (name.size() >= prefix.size() + suffix.size() && startsWith(name, prefix) && endsWith(name, suffix))
            out.push_back(name);
    }
    std::sort(out.begin(), out.end());
    return out;
}

std::vector<std::string> parseClasses(const std::string& raw) {
    std::vector<std::string> out;
    for (const auto& c : goldenutil::splitOn(raw, ',')) {
        const std::string t = py::strip(c);
        if (!t.empty()) out.push_back(t);
    }
    return out;
}

std::vector<std::string> sessionsOf(const fs::path& root) {
    std::vector<std::string> out;
    for (const auto& n : globNames(root / pathFromUtf8(kInterop), "", ".in.jsonl"))
        out.push_back(n.substr(0, n.size() - std::string_view(".in.jsonl").size()));
    return out;
}

std::vector<std::string> targetsOf(const fs::path& root, const std::string& cls) {
    std::vector<std::string> out;
    if (cls == "mcp") {
        for (const auto& n : globNames(root / pathFromUtf8(kInterop), "", ".expected.jsonl")) out.push_back(kInterop + "/" + n);
        out.push_back(kCatalog);
    } else if (cls == "regression") {
        for (const auto& n : globNames(root / "tests/fixtures/regression", "library_v", ".txt"))
            out.push_back("tests/fixtures/regression/" + n);
    } else if (cls == "journeys") {
        for (const auto& n : globNames(root / "tests/fixtures/round5_journeys/oracles", "", ".json"))
            out.push_back("tests/fixtures/round5_journeys/oracles/" + n);
    } else if (cls == "catalogs") {
        out = kStudioCatalogs;
    } else if (cls == "pins") {
        out.push_back(kManifest);
    }
    return out;
}

std::vector<std::string> readList(const std::optional<std::string>& path) {
    std::vector<std::string> out;
    if (!path) return out;
    const auto text = readText(pathFromUtf8(*path));
    if (!text) return out;
    for (auto& l : splitLines(*text))
        if (!l.empty()) out.push_back(l);
    return out;
}

void appendList(const std::optional<std::string>& path, const std::vector<std::string>& rels) {
    if (!path) return;
    std::string text = readText(pathFromUtf8(*path)).value_or("");
    for (const auto& r : rels) text += r + "\n";
    writeText(pathFromUtf8(*path), text);
}

fs::path binary(const fs::path& build, const std::string& config, const std::string& name) {
    std::error_code ec;
    for (const auto& cand : {build / config / (name + ".exe"), build / config / name, build / (name + ".exe"),
                             build / "tests" / config / (name + ".exe")})
        if (fs::is_regular_file(cand, ec)) return cand;
    return build / config / (name + ".exe");
}

std::vector<std::string> inputSet(const std::vector<std::string>& tracked, bool withTests) {
    std::vector<std::string> out;
    for (const auto& p : tracked) {
        if (startsWith(p, "src/") || startsWith(p, "include/") || p == "CMakeLists.txt" || endsWith(p, "/CMakeLists.txt"))
            out.push_back(p);
        else if (withTests && startsWith(p, "tests/") && (endsWith(p, ".cpp") || endsWith(p, ".h") || endsWith(p, ".hpp")))
            out.push_back(p);
    }
    return out;
}

void checkFresh(const fs::path& root, const fs::path& exe, const std::vector<std::string>& tracked, bool withTests) {
    std::error_code ec;
    if (!fs::is_regular_file(exe, ec))
        throw Refused{"binary " + utf8(exe.filename()) + " not found at " + goldenutil::nativePath(exe) + "; build first"};
    auto t = fs::last_write_time(exe, ec);
    const std::string name = utf8(exe.stem());
    const fs::path buildDir = exe.parent_path().parent_path();
    const std::string config = utf8(exe.parent_path().filename());
    // MSBuild stamps <target>.tlog/<target>.lastbuildstate on every build of the project, even when the binary is
    // left untouched: <build>/<name>.dir/<cfg>/... and <build>/*/<name>.dir/<cfg>/...
    std::vector<fs::path> dirs = {buildDir / (name + ".dir")};
    for (fs::directory_iterator it(buildDir, ec), end; !ec && it != end; it.increment(ec))
        if (it->is_directory(ec)) dirs.push_back(it->path() / (name + ".dir"));
    for (const auto& d : dirs) {
        std::error_code ec2;
        for (fs::directory_iterator it(d, ec2), end; !ec2 && it != end; it.increment(ec2)) {
            const fs::path stamp = it->path() / (name + ".tlog") / (name + ".lastbuildstate");
            std::error_code ec3;
            if (utf8(it->path().filename()) == config && fs::is_regular_file(stamp, ec3))
                t = std::max(t, fs::last_write_time(stamp, ec3));
        }
    }
    std::vector<std::string> newer;
    for (const auto& p : inputSet(tracked, withTests)) {
        const fs::path f = root / pathFromUtf8(p);
        std::error_code ec2;
        if (fs::is_regular_file(f, ec2) && fs::last_write_time(f, ec2) > t) newer.push_back(p);
    }
    if (!newer.empty())
        throw Refused{"stale build: " + utf8(exe.filename()) + " (" + goldenutil::nativePath(exe) + ") is older than " +
                      std::to_string(newer.size()) + " tracked input(s), e.g. " + newer[0] + "; rebuild first"};
}

std::optional<std::string> cmakeVersion(const fs::path& build) {
    const auto text = readText(build / "CMakeCache.txt");
    if (!text) return std::nullopt;
    for (const auto& line : splitLines(*text))
        if (startsWith(line, "CMAKE_PROJECT_VERSION:")) {
            const auto eq = line.find('=');
            return py::strip(eq == std::string::npos ? std::string() : line.substr(eq + 1));
        }
    return std::nullopt;
}

int stepPreflight(const Context& ctx) {
    const auto& a = ctx.args;
    const fs::path& root = ctx.root;
    const auto reason = goldenutil::opt(a, "--reason");
    const std::string rawClasses = goldenutil::opt(a, "--class").value_or(kDefaultClasses);
    try {
        if (!reason || py::strip(*reason).empty())
            throw Refused{"--reason is required and must not be empty (it is recorded in the diff report)"};
        const auto classes = parseClasses(rawClasses);
        std::vector<std::string> unknown;
        for (const auto& c : classes)
            if (std::find(kClasses.begin(), kClasses.end(), c) == kClasses.end()) unknown.push_back(c);
        if (!unknown.empty() || classes.empty())
            throw Refused{"unknown class " + (unknown.empty() ? py::reprString(rawClasses) : goldenutil::reprList(unknown)) +
                          "; known classes: " + goldenutil::join(kClasses, ", ")};
        // git status --porcelain --untracked-files=all, run by the front end
        const std::string statusRc = goldenutil::opt(a, "--status-rc").value_or("0");
        if (statusRc != "0") {
            const std::string err = readText(pathFromUtf8(goldenutil::opt(a, "--status-err").value_or(""))).value_or("");
            throw Refused{"not a git work tree: " + goldenutil::nativePath(root) + " (" + py::strip(err) + ")"};
        }
        std::vector<std::string> dirty;
        const auto statusPath = goldenutil::opt(a, "--status");
        const std::string status = statusPath ? readText(pathFromUtf8(*statusPath)).value_or("") : std::string();
        for (const auto& line : splitLines(status))
            if (!py::strip(line).empty()) dirty.push_back(line.size() > 3 ? line.substr(3) : std::string());
        if (!dirty.empty()) {
            std::vector<std::string> first(dirty.begin(), dirty.begin() + std::min<std::size_t>(10, dirty.size()));
            throw Refused{"dirty tree (" + std::to_string(dirty.size()) + " path(s)): " + goldenutil::join(first, ", ") +
                          "; commit or remove them first"};
        }
        std::error_code ec;
        const auto bd = goldenutil::opt(a, "--build-dir");
        const fs::path build = bd ? fs::absolute(pathFromUtf8(*bd), ec).lexically_normal() : root / "build" / "windows-msvc";
        const std::string config = goldenutil::opt(a, "--config").value_or("Release");
        const fs::path mcpExe = binary(build, config, "midigenesis_mcp");
        const fs::path testsExe = binary(build, config, "mg_core_tests");
        const auto tracked = readList(goldenutil::opt(a, "--tracked"));
        const auto has = [&](const char* c) { return std::find(classes.begin(), classes.end(), c) != classes.end(); };
        std::string version = goldenutil::opt(a, "--version").value_or("");
        if (has("mcp")) {
            checkFresh(root, mcpExe, tracked, false);
            if (version.empty()) version = cmakeVersion(build).value_or("");
            if (version.empty())
                throw Refused{"server version unknown: no CMakeCache.txt in " + goldenutil::nativePath(build) + "; pass --version"};
        }
        if (has("regression") || has("journeys") || has("catalogs")) checkFresh(root, testsExe, tracked, true);
        const fs::path wsExe = binary(build, config, "midigenesis_ws");
        const fs::path mgExe = binary(build, config, "midigenesis");
        if (has("catalogs")) {
            checkFresh(root, wsExe, tracked, false);
            checkFresh(root, mgExe, tracked, false);
        }

        // Snapshot of every existing target file before any class runs.
        const auto snap = goldenutil::opt(a, "--snapshot");
        const auto planPath = goldenutil::opt(a, "--plan");
        if (!snap || !planPath) {
            std::cout << "goldens update --step preflight: --snapshot DIR and --plan FILE are required\n";
            return kExitError;
        }
        const fs::path snapDir = pathFromUtf8(*snap);
        std::set<std::string> targets;
        for (const auto& c : classes)
            for (const auto& t : targetsOf(root, c)) targets.insert(t);
        std::string index;
        for (const auto& rel : targets) {
            const auto data = goldenutil::readBytes(root / pathFromUtf8(rel));
            if (!data) continue;
            writeText(snapDir / "files" / pathFromUtf8(rel), *data);
            index += rel + "\n";
        }
        writeText(snapDir / "index.txt", index);
        writeText(snapDir / "written.txt", "");
        std::vector<std::string> server;
        if (const auto s = goldenutil::opt(a, "--mcp-server"))
            server = goldenutil::splitOn(*s, '|');
        else
            server = {utf8(mcpExe), "--verbose"};
        std::vector<std::string> serverArgs(server.begin() + 1, server.end());
        const auto sessions = sessionsOf(root);
        std::vector<std::string> oversized;
        for (const auto& s : sessions)
            if (kOversized.count(s)) oversized.push_back(s);
        goldenutil::writePlan(pathFromUtf8(*planPath), {{"classes", goldenutil::join(classes, ",")},
                                                  {"version", version},
                                                  {"server_exe", server[0]},
                                                  {"server_args", goldenutil::join(serverArgs, "|")},
                                                  {"tests_exe", utf8(testsExe)},
                                                  {"ws_exe", utf8(wsExe)},
                                                  {"mg_exe", utf8(mgExe)},
                                                  {"sessions", goldenutil::join(sessions, ";")},
                                                  {"oversized", goldenutil::join(oversized, ";")}});
    } catch (const Refused& r) {
        std::cout << "update_goldens: REFUSED " << r.text << "\n";
        return kExitError;
    }
    return kExitOk;
}

int stepMcp(const Context& ctx) {
    const auto stage = goldenutil::opt(ctx.args, "--stage");
    if (!stage) {
        std::cout << "goldens update --step mcp: --stage DIR is required\n";
        return kExitError;
    }
    const fs::path td = pathFromUtf8(*stage);
    const fs::path interop = ctx.root / pathFromUtf8(kInterop);
    try {
        const auto sessions = sessionsOf(ctx.root);
        if (sessions.empty()) throw Failure{"no session inputs in " + goldenutil::nativePath(interop)};
        std::vector<std::pair<std::string, std::string>> catalogs;
        std::set<std::string> distinct;
        for (const auto& n : sessions)
            if (auto c = goldenutil::readBytes(td / (n + ".tools"))) {
                catalogs.emplace_back(n, *c);
                distinct.insert(*c);
            }
        if (distinct.size() > 1) {
            std::vector<std::string> names;
            for (const auto& [n, c] : catalogs) names.push_back(n);
            throw Failure{"sessions list different tools: " + goldenutil::reprList(goldenutil::sortedUnique(names))};
        }
        std::vector<std::pair<std::string, std::string>> outputs;
        for (const auto& n : sessions) {
            const auto data = goldenutil::readBytes(td / (n + ".expected.jsonl"));
            if (!data)
                throw Failure{"[Errno 2] No such file or directory: '" + goldenutil::nativePath(td / (n + ".expected.jsonl")) + "'"};
            outputs.emplace_back(kInterop + "/" + n + ".expected.jsonl", *data);
        }
        if (!catalogs.empty()) outputs.emplace_back(kCatalog, catalogs.front().second);
        std::vector<std::string> rels;
        for (const auto& [rel, data] : outputs) {
            const fs::path p = ctx.root / pathFromUtf8(rel);
            const auto cur = goldenutil::readBytes(p);
            if (!cur || goldenutil::norm(*cur) != goldenutil::norm(data)) writeText(p, goldenutil::norm(data));
            rels.push_back(rel);
        }
        appendList(goldenutil::opt(ctx.args, "--written"), rels);
    } catch (const Failure& f) {
        std::cout << "update_goldens: FAIL " << f.text << "\n";
        return kExitDefects;
    }
    return kExitOk;
}

int stepPins(const Context& ctx) {
    try {
        regenPins(ctx.root, listFiles(ctx.root, ctx.files));
    } catch (const Failure& f) {
        std::cout << "update_goldens: FAIL " << f.text << "\n";
        return kExitDefects;
    }
    appendList(goldenutil::opt(ctx.args, "--written"), {kManifest});
    return kExitOk;
}

std::map<std::string, std::string> catalogNames(const std::string& data) {
    std::map<std::string, std::string> out;
    for (const auto& line : goldenutil::lines(data)) {
        if (py::strip(line).empty()) continue;
        const auto sp = line.find(' ');
        out[line.substr(0, sp)] = sp == std::string::npos ? std::string() : line.substr(sp + 1);
    }
    return out;
}

py::Value fileEntry(const std::string& rel, const std::optional<std::string>& old, const std::string& now) {
    py::Value e = py::Value::object();
    e.set("path", py::Value::string(rel));
    e.set("old_sha256", old ? py::Value::string(goldenutil::sha(*old)) : py::Value::null());
    e.set("new_sha256", py::Value::string(goldenutil::sha(now)));
    e.set("changed_lines", py::Value::integer(goldenutil::changedLines(old ? goldenutil::lines(*old) : std::vector<std::string>{},
                                                                 goldenutil::lines(now))));
    std::vector<std::string> added, removed, changed;
    if (endsWith(rel, "tools.catalog.txt")) {
        const auto a = old ? catalogNames(*old) : std::map<std::string, std::string>{};
        const auto b = catalogNames(now);
        for (const auto& [n, d] : b)
            if (!a.count(n)) added.push_back(n);
            else if (a.at(n) != d) changed.push_back(n);
        for (const auto& [n, d] : a)
            if (!b.count(n)) removed.push_back(n);
    }
    e.set("tools_added", goldenutil::strList(added));
    e.set("tools_removed", goldenutil::strList(removed));
    e.set("tools_changed", goldenutil::strList(changed));
    return e;
}

int stepReport(const Context& ctx) {
    const auto& a = ctx.args;
    const auto snap = goldenutil::opt(a, "--snapshot");
    if (!snap) {
        std::cout << "goldens update --step report: --snapshot DIR is required\n";
        return kExitError;
    }
    const fs::path snapDir = pathFromUtf8(*snap);
    std::map<std::string, std::string> before;
    for (const auto& rel : readList(utf8(snapDir / "index.txt")))
        if (auto d = goldenutil::readBytes(snapDir / "files" / pathFromUtf8(rel))) before[rel] = *d;
    std::set<std::string> rels;
    for (const auto& rel : readList(goldenutil::opt(a, "--written"))) rels.insert(rel);
    for (const auto& [rel, d] : before) rels.insert(rel);
    py::Value files = py::Value::array();
    std::vector<py::Value> entries;
    for (const auto& rel : rels) {
        const auto now = goldenutil::readBytes(ctx.root / pathFromUtf8(rel));
        if (!now) continue;
        const auto it = before.find(rel);
        if (it != before.end() && goldenutil::norm(it->second) == goldenutil::norm(*now)) continue;
        auto e = fileEntry(rel, it == before.end() ? std::nullopt : std::optional<std::string>(it->second), *now);
        files.push(e);
        entries.push_back(e);
    }
    const std::string revision = goldenutil::opt(a, "--revision").value_or("");
    py::Value report = py::Value::object();
    report.set("schema", py::Value::string("mg.goldens.report/1"));
    report.set("reason", py::Value::string(goldenutil::opt(a, "--reason").value_or("")));
    report.set("revision", revision.empty() ? py::Value::null() : py::Value::string(py::strip(revision)));
    report.set("dirty", py::Value::boolean(false));
    report.set("classes", goldenutil::strList(parseClasses(goldenutil::opt(a, "--class").value_or(kDefaultClasses))));
    report.set("files", files);
    report.set("changed_files", py::Value::integer(static_cast<long long>(entries.size())));
    const auto rp = goldenutil::opt(a, "--report");
    const fs::path out = rp && !rp->empty() ? pathFromUtf8(*rp) : ctx.root / "out" / "goldens-report.json";
    if (!writeText(out, py::dumps(report, 2, true) + "\n")) {
        std::cout << "update_goldens: FAIL cannot write " << goldenutil::nativePath(out) << "\n";
        return kExitDefects;
    }
    for (const auto& e : entries) {
        std::string extra;
        for (const char* k : {"tools_added", "tools_removed", "tools_changed"}) {
            std::vector<std::string> names;
            for (const auto& n : e[k].items()) names.push_back(n.str());
            if (!names.empty()) extra += std::string(" ") + k + "=" + goldenutil::join(names, ",");
        }
        std::cout << "update_goldens: " << e["path"].str() << " " << e["changed_lines"].integer() << " line(s)" << extra << "\n";
    }
    std::cout << "update_goldens: OK " << entries.size() << " changed (report " << goldenutil::nativePath(out) << ")\n";
    return kExitOk;
}

// ------------------------------------------------------------------------------------------------ test helpers
std::vector<std::string> readLinesNoCr(const fs::path& p) {
    const auto t = goldenutil::readBytes(p);
    if (!t) return {};
    std::string s;
    for (char c : *t)
        if (c != '\r') s += c;
    return splitLines(s);
}

int changedLinesDirs(const fs::path& a, const fs::path& b) {
    std::set<std::string> names;
    std::error_code ec;
    for (const auto& d : {a, b})
        for (fs::directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec)) names.insert(utf8(it->path().filename()));
    int total = 0;
    for (const auto& n : names) total += goldenutil::changedLines(readLinesNoCr(a / pathFromUtf8(n)), readLinesNoCr(b / pathFromUtf8(n)));
    return total;
}

int servePlanted(const Context& ctx) {
    const auto& a = ctx.args;
    const auto reg = goldenutil::opt(a, "--registry");
    if (!reg) {
        std::cerr << "serve-planted: --registry is required\n";
        return kExitError;
    }
    const std::string version = goldenutil::opt(a, "--version").value_or("0.0.0");
    const std::string modelRef = goldenutil::opt(a, "--model-ref-sha").value_or(std::string(64, '0'));
    const std::string schemaSha = goldenutil::opt(a, "--schema-sha").value_or(std::string(64, '1'));
    const std::string drop = goldenutil::opt(a, "--drop").value_or("");
    const std::string brk = goldenutil::opt(a, "--break").value_or("");
    const auto regText = py::readText(pathFromUtf8(*reg));
    const auto regDoc = regText ? py::loads(*regText) : std::nullopt;
    if (!regDoc) {
        std::cerr << "serve-planted: cannot read registry\n";
        return kExitError;
    }
    std::vector<py::Value> tools;
    for (const auto& t : (*regDoc)["tools"].items())
        if (t["name"].str() != drop) tools.push_back(t);
    std::stable_sort(tools.begin(), tools.end(), [](const py::Value& x, const py::Value& y) { return x["name"].str() < y["name"].str(); });
    py::Value toolArr = py::Value::array(tools);
    py::Value server = py::Value::object();
    server.set("name", py::Value::string("planted"));
    server.set("title", py::Value::string("Planted MCP server"));
    server.set("version", py::Value::string(version));
    std::string input((std::istreambuf_iterator<char>(std::cin)), std::istreambuf_iterator<char>());
    std::cerr << "planted server: start\n";
    bool first = true;
    const auto emit = [](const py::Value& v) { std::cout << goldenutil::compact(goldenutil::sortedKeys(v)) << "\n"; };
    for (const auto& raw : splitLines(input)) {
        if (py::strip(raw).empty()) continue;
        const auto req = py::loads(raw);
        if (!req) continue;
        const py::Value* method = req->find("method");
        std::cerr << "planted server: " << (method ? py::str(*method) : std::string("None")) << "\n";
        const py::Value* id = req->find("id");
        if (!id) continue;
        const std::string m = method && method->isStr() ? method->str() : std::string();
        py::Value resp = py::Value::object();
        py::Value result = py::Value::object();
        if (m == "initialize") {
            py::Value tl = py::Value::object();
            tl.set("listChanged", py::Value::boolean(false));
            py::Value caps = py::Value::object();
            caps.set("tools", tl);
            result.set("capabilities", caps);
            result.set("protocolVersion", py::Value::string("2025-11-25"));
            result.set("serverInfo", server);
            resp.set("result", result);
        } else if (m == "tools/list") {
            py::Value meta = py::Value::object();
            meta.set("io.modelcontextprotocol/serverInfo", server);
            result.set("_meta", meta);
            result.set("tools", toolArr);
            resp.set("result", result);
        } else if (m == "resources/list") {
            py::Value g = py::Value::object();
            g.set("description", py::Value::string("Planted guide (reference SHA-256 " + modelRef + ")."));
            g.set("name", py::Value::string("guide"));
            g.set("uri", py::Value::string("planted://guide"));
            py::Value s = py::Value::object();
            s.set("description", py::Value::string("Planted schema (SHA-256 " + schemaSha + ")."));
            s.set("name", py::Value::string("schema"));
            s.set("uri", py::Value::string("planted://schema"));
            result.set("resources", py::Value::array({g, s}));
            resp.set("result", result);
        } else if (m == "ping") {
            resp.set("result", result);
        } else {
            py::Value err = py::Value::object();
            err.set("code", py::Value::integer(-32601));
            err.set("message", py::Value::string("Method not found"));
            resp.set("error", err);
        }
        resp.set("id", *id);
        resp.set("jsonrpc", py::Value::string("2.0"));
        if (first && brk == "nojsonrpc") resp.erase("jsonrpc");
        if (first && brk == "both") {
            py::Value err = py::Value::object();
            err.set("code", py::Value::integer(-1));
            err.set("message", py::Value::string("planted"));
            resp.set("error", err);
            if (!resp.find("result")) resp.set("result", py::Value::object());
        }
        first = false;
        emit(resp);
    }
    if (brk == "extra") {
        py::Value x = py::Value::object();
        x.set("id", py::Value::integer(999));
        x.set("jsonrpc", py::Value::string("2.0"));
        x.set("result", py::Value::object());
        emit(x);
    }
    std::cerr << "planted server: end\n";
    std::cout.flush();
    return kExitOk;
}

int run(const Context& ctx) {
    const std::string action = ctx.args.empty() ? std::string() : ctx.args[0];
    if (action == "check-pins") return runCheckPins(ctx);
    if (action == "serve-planted") return servePlanted(ctx);
    if (action == "changed-lines") {
        if (ctx.args.size() < 3) {
            std::cout << "goldens changed-lines DIR_A DIR_B\n";
            return kExitError;
        }
        std::cout << "changed lines: " << changedLinesDirs(pathFromUtf8(ctx.args[1]), pathFromUtf8(ctx.args[2])) << "\n";
        return kExitOk;
    }
    if (action == "update") {
        const std::string step = goldenutil::opt(ctx.args, "--step").value_or("");
        if (step == "preflight") return stepPreflight(ctx);
        if (step == "mcp") return stepMcp(ctx);
        if (step == "pins") return stepPins(ctx);
        if (step == "report") return stepReport(ctx);
        std::cout << "goldens update: --step preflight|mcp|pins|report is required (run cmake -P cmake/goldens_update.cmake)\n";
        return kExitError;
    }
    std::cout << "usage: mg_repo_check goldens check-pins | update --step preflight|mcp|pins|report ... | changed-lines A B "
                 "| serve-planted ...\n";
    return kExitError;
}

void selfTest(Cases& cs, const Context&) {
    cs.expect("changed_lines_insert", goldenutil::changedLines({"a", "b"}, {"a", "x", "b"}) == 1);
    cs.expect("changed_lines_replace", goldenutil::changedLines({"a", "b", "c"}, {"a", "B", "c"}) == 1);
    cs.expect("changed_lines_uneven", goldenutil::changedLines({"a", "b", "c", "d"}, {"x"}) == 4);
    cs.expect("changed_lines_empty", goldenutil::changedLines({}, {"a", "b"}) == 2);
    cs.expect("hex64_maximal_run", hex64(std::string(64, 'a')).size() == 1 && hex64(std::string(65, 'a')).empty() &&
                                       hex64(std::string(63, 'a') + "A").empty());
    cs.expect("fnmatch", goldenutil::fnmatch("tests/fixtures/regression/library_v2.txt", "tests/fixtures/regression/library_v*.txt") &&
                             !goldenutil::fnmatch("tests/fixtures/x.json", "tests/fixtures/regression/*"));
    const std::string h1(64, '1'), h2(64, '2');
    TempTree t("goldens_pins");
    t.write("tests/CMakeLists.txt", "add_test(NAME core.p COMMAND x)\n");
    t.write("tests/fixtures/a.txt", "value=" + h1 + "\n");
    t.write(kManifest, "{\"schema\": \"mg.pins.manifest/1\", \"roots\": [\"tests\"], \"files\": [{\"path\": "
                       "\"tests/fixtures/a.txt\", \"class\": \"determinism\", \"count\": 1, \"values\": [\"" + h1 +
                       "\"], \"why\": \"w\"}]}\n");
    auto r = checkPins(t.root(), walkFiles(t.root()));
    cs.expect("pins_clean", r.problems.empty() && r.files == 1 && r.literals == 1);
    t.write("tests/fixtures/a.txt", "value=" + h2 + "\n");
    r = checkPins(t.root(), walkFiles(t.root()));
    cs.expect("pins_in_place", r.problems.size() == 1 && r.problems[0].find("changed in place") != std::string::npos);
    t.write("tests/fixtures/a.txt", "value=" + h1 + "\n");
    t.write("tests/fixtures/b.json", "\"" + h2 + "\"\n");
    r = checkPins(t.root(), walkFiles(t.root()));
    cs.expect("pins_unlisted", r.problems.size() == 1 && r.problems[0] == "tests/fixtures/b.json: unlisted (1 SHA-256 literal(s) without a class)");
}

}  // namespace

MG_REPO_CHECK(goldens, "goldens", "golden front end: update steps, pin manifest check, planted MCP server (MG-651)", run, selfTest);

}  // namespace mg::repo_check
