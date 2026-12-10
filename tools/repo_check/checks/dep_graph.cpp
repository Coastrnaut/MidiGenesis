// dep-graph (CTest governance.r8_dep_graph_selftest and governance.r8_dep_graph_fixture, MG-1006, Round 8 R8F05-AC06):
// unit -> include graph from a compile command list plus a static include scan, and a conservative test selection.
//   mg_repo_check dep-graph --compile-commands FILE [--census TSV] [--changed PATH ...] [--source-root DIR]
//                           [--build-root DIR] --out DIR
// Units, include directories (-I, /I, -isystem, -external:I, /external:I; joined or separate) and object outputs come
// from compile_commands.json; `#include "x"` resolves in the includer's folder then the unit's include directories,
// `#include <x>` in the include directories. Only files below the source or build root are graph nodes (a header found
// elsewhere, such as a toolchain or Qt header, is not followed); a quoted include found nowhere is an
// `unresolved:<name>` edge. The target of a unit is the `CMakeFiles/<target>.dir/` part of its output. With --census
// (MG-1005 schema) a target is a test program when a census runner is `<target>` or `<target> <case>`; a changed path
// selects tests only when it reaches test program units or is a resource named by a census row, else the verdict is
// `full-gate` with each reason (unknown edge, unresolved include, product target). Writes DIR/graph.tsv (units and
// direct edges, sorted), DIR/summary.txt (counts and the graph digest) and DIR/query.txt. Prints one
// `affected-object <output>` line per affected unit for the fixture comparison. Starts no process.
#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <sstream>
#include <tuple>

#include "midigenesis/core/project.h"  // mg::sha256Hex (MG-1026: the checker no longer compiles the oracle SHA-256)
#include "repo_check.h"

namespace mg::repo_check {
namespace {

std::string slashes(std::string s) {
    std::replace(s.begin(), s.end(), '\\', '/');
    return s;
}

std::string normal(const fs::path& p) { return slashes(utf8(p.lexically_normal())); }

// Relative part of `path` below `root` (both generic, normalised), compared without case; nullopt when outside.
std::optional<std::string> below(const std::string& path, const std::string& root) {
    std::string r = root;
    while (!r.empty() && r.back() == '/') r.pop_back();
    if (path.size() <= r.size() || path[r.size()] != '/') return std::nullopt;
    if (asciiLower(path.substr(0, r.size())) != asciiLower(r)) return std::nullopt;
    return path.substr(r.size() + 1);
}

// Splits a compile command: whitespace separates; double quotes group; \" is a quote; other backslashes are literal.
std::vector<std::string> splitCommand(const std::string& cmd) {
    std::vector<std::string> out;
    std::string cur;
    bool inQuote = false, have = false;
    for (std::size_t i = 0; i < cmd.size(); ++i) {
        const char c = cmd[i];
        if (c == '\\' && i + 1 < cmd.size() && cmd[i + 1] == '"') {
            cur += '"';
            have = true;
            ++i;
        } else if (c == '"') {
            inQuote = !inQuote;
            have = true;
        } else if (!inQuote && (c == ' ' || c == '\t' || c == '\n' || c == '\r')) {
            if (have) out.push_back(cur);
            cur.clear();
            have = false;
        } else {
            cur += c;
            have = true;
        }
    }
    if (have) out.push_back(cur);
    return out;
}

struct Unit {
    std::string file;    // node name of the source file
    std::string output;  // object output relative to the build root
    std::string target;
    int dirsKey = 0;
};

struct Graph {
    std::string sourceRoot, buildRoot;
    std::vector<Unit> units;
    std::vector<std::vector<std::string>> dirSets;           // interned include directory lists (absolute)
    std::set<std::pair<std::string, std::string>> edges;     // includer node -> included node
    std::map<std::string, std::set<std::size_t>> reachedBy;  // header node -> unit indexes
    std::set<std::string> unresolvedNames;
    std::map<std::string, bool> exists;
    std::map<std::string, std::vector<std::pair<std::string, bool>>> includesOf;  // absolute file -> (name, quoted)

    std::optional<std::string> node(const std::string& abs) const {
        if (const auto r = below(abs, sourceRoot)) return *r;
        if (const auto r = below(abs, buildRoot)) return "<build>/" + *r;
        return std::nullopt;
    }
    bool fileExists(const std::string& abs) {
        const auto it = exists.find(abs);
        if (it != exists.end()) return it->second;
        std::error_code ec;
        const bool e = fs::is_regular_file(pathFromUtf8(abs), ec);
        exists[abs] = e;
        return e;
    }
    const std::vector<std::pair<std::string, bool>>& includes(const std::string& abs) {
        const auto it = includesOf.find(abs);
        if (it != includesOf.end()) return it->second;
        std::vector<std::pair<std::string, bool>> inc;
        if (const auto text = readText(pathFromUtf8(abs))) {
            for (const auto& raw : splitLines(*text)) {
                std::size_t i = 0;
                while (i < raw.size() && (raw[i] == ' ' || raw[i] == '\t')) ++i;
                if (i >= raw.size() || raw[i] != '#') continue;
                ++i;
                while (i < raw.size() && (raw[i] == ' ' || raw[i] == '\t')) ++i;
                if (raw.compare(i, 7, "include") != 0) continue;
                i += 7;
                while (i < raw.size() && (raw[i] == ' ' || raw[i] == '\t')) ++i;
                if (i >= raw.size() || (raw[i] != '"' && raw[i] != '<')) continue;
                const char close = raw[i] == '"' ? '"' : '>';
                const auto e = raw.find(close, i + 1);
                if (e == std::string::npos) continue;
                inc.emplace_back(slashes(raw.substr(i + 1, e - i - 1)), close == '"');
            }
        }
        return includesOf.emplace(abs, std::move(inc)).first->second;
    }
};

std::vector<std::string> includeDirs(const std::vector<std::string>& args, const std::string& directory) {
    std::vector<std::string> dirs;
    static const std::vector<std::string> flags = {"-external:I", "/external:I", "-isystem", "-I", "/I"};
    for (std::size_t i = 0; i < args.size(); ++i) {
        for (const auto& f : flags) {
            if (args[i].rfind(f, 0) != 0) continue;
            std::string d = args[i].substr(f.size());
            if (d.empty() && i + 1 < args.size()) d = args[++i];
            if (d.empty()) break;
            fs::path p = pathFromUtf8(slashes(d));
            if (p.is_relative()) p = pathFromUtf8(directory) / p;
            dirs.push_back(normal(p));
            break;
        }
    }
    return dirs;
}

std::string outputOf(const std::vector<std::string>& args) {
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (args[i] == "-o" && i + 1 < args.size()) return args[i + 1];
        if (args[i].rfind("/Fo", 0) == 0 || args[i].rfind("-Fo", 0) == 0) return args[i].substr(3);
    }
    return {};
}

std::string targetOf(const std::string& output) {
    const auto cm = output.rfind("CMakeFiles/");
    if (cm == std::string::npos) return "<unknown>";
    const auto dir = output.find(".dir/", cm);
    if (dir == std::string::npos) return "<unknown>";
    return output.substr(cm + 11, dir - cm - 11);
}

bool load(Graph& g, const fs::path& commands, std::string* err) {
    const auto json = readJson(commands, err);
    if (!json) return false;
    if (!json->isArray()) {
        *err = "the compile command list is not a JSON array";
        return false;
    }
    std::map<std::vector<std::string>, int> dirKeys;
    std::set<std::string> seenOutputs;
    for (const auto& e : json->asArray()) {
        if (!e.contains("file") || !e.contains("directory")) {
            *err = "a compile command entry has no file or directory";
            return false;
        }
        const std::string directory = slashes(e["directory"].asString());
        std::vector<std::string> args;
        if (e.contains("arguments") && e["arguments"].isArray())
            for (const auto& a : e["arguments"].asArray()) args.push_back(a.asString());
        else if (e.contains("command"))
            args = splitCommand(e["command"].asString());
        fs::path file = pathFromUtf8(slashes(e["file"].asString()));
        if (file.is_relative()) file = pathFromUtf8(directory) / file;
        const std::string fileAbs = normal(file);
        std::string out = e.contains("output") ? e["output"].asString() : outputOf(args);
        fs::path outPath = pathFromUtf8(slashes(out));
        if (outPath.is_relative()) outPath = pathFromUtf8(directory) / outPath;
        const std::string outAbs = normal(outPath);
        Unit u;
        const auto fileNode = g.node(fileAbs);
        u.file = fileNode ? *fileNode : "<outside>";
        const auto outRel = below(outAbs, g.buildRoot);
        u.output = outRel ? *outRel : "<outside>/" + slashes(utf8(outPath.filename()));
        if (!seenOutputs.insert(u.output).second) continue;
        u.target = targetOf(u.output);
        const auto dirs = includeDirs(args, directory);
        const auto [it, inserted] = dirKeys.emplace(dirs, static_cast<int>(g.dirSets.size()));
        if (inserted) g.dirSets.push_back(dirs);
        u.dirsKey = it->second;
        g.units.push_back(u);
    }
    // Transitive closure per (source file, include directory set).
    std::map<std::pair<std::string, int>, std::set<std::string>> closures;
    std::map<std::tuple<std::string, int, std::string, bool>, std::string> resolved;
    for (std::size_t ui = 0; ui < g.units.size(); ++ui) {
        const Unit& u = g.units[ui];
        if (u.file == "<outside>") continue;
        const std::string fileAbs = u.file.rfind("<build>/", 0) == 0 ? g.buildRoot + "/" + u.file.substr(8)
                                                                      : g.sourceRoot + "/" + u.file;
        const auto key = std::make_pair(fileAbs, u.dirsKey);
        auto cit = closures.find(key);
        if (cit == closures.end()) {
            std::set<std::string> reached;  // header nodes
            std::vector<std::string> todo{fileAbs};
            std::set<std::string> visited{fileAbs};
            while (!todo.empty()) {
                const std::string cur = todo.back();
                todo.pop_back();
                const std::string curNode = *g.node(cur);
                const std::string curDir = cur.substr(0, cur.rfind('/'));
                for (const auto& [name, quoted] : g.includes(cur)) {
                    const auto rkey = std::make_tuple(quoted ? curDir : std::string(), u.dirsKey, name, quoted);
                    auto rit = resolved.find(rkey);
                    if (rit == resolved.end()) {
                        std::string hit;
                        std::vector<std::string> search;
                        if (quoted) search.push_back(curDir);
                        for (const auto& d : g.dirSets[static_cast<std::size_t>(u.dirsKey)]) search.push_back(d);
                        for (const auto& d : search) {
                            const std::string cand = normal(pathFromUtf8(d) / pathFromUtf8(name));
                            if (g.fileExists(cand)) {
                                hit = cand;
                                break;
                            }
                        }
                        rit = resolved.emplace(rkey, hit).first;
                    }
                    const std::string& hit = rit->second;
                    if (hit.empty()) {
                        if (quoted) {
                            g.edges.insert({curNode, "unresolved:" + name});
                            g.unresolvedNames.insert(name);
                        }
                        continue;
                    }
                    const auto hn = g.node(hit);
                    if (!hn) continue;  // outside the source and build roots: not followed
                    g.edges.insert({curNode, *hn});
                    reached.insert(*hn);
                    if (visited.insert(hit).second) todo.push_back(hit);
                }
            }
            cit = closures.emplace(key, std::move(reached)).first;
        }
        for (const auto& h : cit->second) g.reachedBy[h].insert(ui);
    }
    return true;
}

struct CensusRow {
    std::string name, runner;
    std::vector<std::string> named;  // files_named and environment_files, placeholder form
};

std::string unescapeCell(std::string_view s) {
    std::string o;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            const char n = s[++i];
            o += n == 't' ? '\t' : n == 'n' ? '\n' : n == 'r' ? '\r' : n;
        } else {
            o += s[i];
        }
    }
    return o;
}

std::optional<std::vector<CensusRow>> readCensus(const fs::path& p, std::string* err) {
    const auto text = readText(p);
    if (!text) {
        *err = "cannot read the census";
        return std::nullopt;
    }
    std::vector<CensusRow> rows;
    std::map<std::string, std::size_t> col;
    for (const auto& line : splitLines(*text)) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> cells;
        std::stringstream ss(line);
        std::string c;
        while (std::getline(ss, c, '\t')) cells.push_back(c);
        if (col.empty()) {
            for (std::size_t i = 0; i < cells.size(); ++i) col[cells[i]] = i;
            if (!col.count("name") || !col.count("runner")) {
                *err = "the census header has no name or runner column";
                return std::nullopt;
            }
            continue;
        }
        auto get = [&](const char* k) {
            const auto it = col.find(k);
            return it != col.end() && it->second < cells.size() ? unescapeCell(cells[it->second]) : std::string();
        };
        CensusRow r{get("name"), get("runner"), {}};
        for (const char* k : {"files_named", "environment_files"}) {
            std::stringstream fs2(get(k));
            std::string f;
            while (std::getline(fs2, f, ';'))
                if (!f.empty()) r.named.push_back(f);
        }
        rows.push_back(r);
    }
    return rows;
}

bool buildFile(const std::string& rel) {
    const std::string name = rel.substr(rel.rfind('/') == std::string::npos ? 0 : rel.rfind('/') + 1);
    return name == "CMakeLists.txt" || name == "CMakePresets.json" || rel.rfind("cmake/", 0) == 0;
}

int run(const Context& ctx) {
    const std::string ccArg = optionValue(ctx, "--compile-commands");
    const std::string outArg = optionValue(ctx, "--out");
    if (ccArg.empty() || outArg.empty()) {
        std::cout << "dep-graph: --compile-commands FILE and --out DIR are required\n";
        return kExitError;
    }
    Graph g;
    const std::string srcArg = optionValue(ctx, "--source-root");
    g.sourceRoot = normal(srcArg.empty() ? ctx.root : fs::absolute(pathFromUtf8(srcArg)));
    const fs::path cc = fs::absolute(pathFromUtf8(ccArg));
    const std::string bldArg = optionValue(ctx, "--build-root");
    g.buildRoot = normal(bldArg.empty() ? cc.parent_path() : fs::absolute(pathFromUtf8(bldArg)));
    std::string err;
    if (!load(g, cc, &err)) {
        std::cout << "dep-graph: " << err << "\n";
        return kExitError;
    }
    std::vector<CensusRow> census;
    const std::string censusArg = optionValue(ctx, "--census");
    if (!censusArg.empty()) {
        const auto c = readCensus(fs::absolute(pathFromUtf8(censusArg)), &err);
        if (!c) {
            std::cout << "dep-graph: " << err << "\n";
            return kExitError;
        }
        census = *c;
    }
    auto testsOfTarget = [&](const std::string& target) {
        std::vector<std::string> names;
        for (const auto& r : census)
            if (r.runner == target || r.runner.rfind(target + " ", 0) == 0) names.push_back(r.name);
        return names;
    };
    // Snapshot.
    std::vector<std::string> graphRows;
    for (const auto& u : g.units) graphRows.push_back("unit\t" + u.output + "\t" + u.file + "\t" + u.target);
    for (const auto& [a, b] : g.edges) graphRows.push_back("edge\t" + a + "\t" + b);
    std::sort(graphRows.begin(), graphRows.end());
    std::string graphTsv = "kind\tfrom\tto\textra\n";
    for (const auto& r : graphRows) graphTsv += r + "\n";
    const std::string digest = mg::sha256Hex(graphTsv).substr(0, 16);
    // Queries.
    std::vector<std::string> query;
    std::set<std::string> objects, tests, reasons;
    const auto changed = optionValues(ctx, "--changed");
    for (const auto& rawPath : changed) {
        std::string p = slashes(rawPath);
        if (fs::path pp = pathFromUtf8(p); pp.is_absolute()) {
            const auto n = g.node(normal(pp));
            p = n ? *n : "<outside>";
        }
        std::set<std::size_t> hit;
        for (std::size_t i = 0; i < g.units.size(); ++i)
            if (g.units[i].file == p) hit.insert(i);
        if (const auto it = g.reachedBy.find(p); it != g.reachedBy.end()) hit.insert(it->second.begin(), it->second.end());
        std::set<std::string> targets, myTests;
        std::string why;
        if (!hit.empty()) {
            for (const auto i : hit) {
                objects.insert(g.units[i].output);
                targets.insert(g.units[i].target);
            }
            std::vector<std::string> product;
            for (const auto& t : targets) {
                const auto names = testsOfTarget(t);
                if (names.empty()) product.push_back(t);
                myTests.insert(names.begin(), names.end());
            }
            if (!product.empty())
                why = "product target " + product.front() +
                      (product.size() > 1 ? " and " + std::to_string(product.size() - 1) + " more" : "");
        } else {
            bool unresolved = false;
            for (const auto& name : g.unresolvedNames)
                if (p == name || (p.size() > name.size() && p.compare(p.size() - name.size(), name.size(), name) == 0 &&
                                  p[p.size() - name.size() - 1] == '/'))
                    unresolved = true;
            for (const auto& r : census)
                for (const auto& f : r.named)
                    if (f == "<src>/" + p) myTests.insert(r.name);
            if (unresolved) why = "unresolved include";
            else if (buildFile(p) || myTests.empty()) why = "unknown edge";
        }
        if (!why.empty()) reasons.insert(why + " (" + p + ")");
        tests.insert(myTests.begin(), myTests.end());
        std::string tl;
        std::size_t shown = 0;
        for (const auto& t : targets)
            if (shown++ < 8) tl += (tl.empty() ? "" : ",") + t;
        if (targets.size() > 8) tl += ",+" + std::to_string(targets.size() - 8);
        query.push_back("changed " + p + ": units=" + std::to_string(hit.size()) + " targets=" + (tl.empty() ? "-" : tl) +
                        " tests=" + std::to_string(myTests.size()) + (why.empty() ? "" : " full-gate: " + why));
    }
    const std::string verdict = changed.empty() ? "none" : reasons.empty() ? "selected" : "full-gate";
    for (const auto& o : objects) query.push_back("affected-object " + o);
    for (const auto& t : tests) query.push_back("affected-test " + t);
    for (const auto& r : reasons) query.push_back("full-gate reason: " + r);
    std::string summary = "# mg_repo_check dep-graph (MG-1006, R8F05-AC06)\n";
    summary += "units=" + std::to_string(g.units.size()) + " edges=" + std::to_string(g.edges.size()) +
               " headers=" + std::to_string(g.reachedBy.size()) +
               " unresolved-includes=" + std::to_string(g.unresolvedNames.size()) + "\n";
    summary += "graph-digest=" + digest + "\n";
    std::string queryText;
    for (const auto& q : query) queryText += q + "\n";
    std::error_code ec;
    const fs::path out = pathFromUtf8(outArg);
    fs::create_directories(out, ec);
    if (!writeText(out / "graph.tsv", graphTsv) || !writeText(out / "summary.txt", summary) ||
        !writeText(out / "query.txt", queryText)) {
        std::cout << "dep-graph: cannot write into the output folder\n";
        return kExitError;
    }
    std::cout << queryText;
    std::cout << "dep graph: OK units=" << g.units.size() << " verdict=" << verdict << " digest=" << digest << "\n";
    return kExitOk;
}

// ---- self-test ----

void selfTest(Cases& c, const Context&) {
    TempTree t("dep_graph");
    const std::string src = normal(t.root() / "src");
    const std::string bld = normal(t.root() / "bld");
    t.write("src/inc/shared.h", "#pragma once\nint shared();\n");
    t.write("src/inc/mid.h", "#pragma once\n#include \"shared.h\"\n");
    t.write("src/inc/cyc1.h", "#include \"cyc2.h\"\n");
    t.write("src/inc/cyc2.h", "#include \"cyc1.h\"\n");
    t.write("src/a.cpp", "#include \"shared.h\"\n#include \"config.h\"\n#include <vector>\nint a() { return shared(); }\n");
    t.write("src/b.cpp", "  #  include <mid.h>\nint b() { return shared(); }\n");
    t.write("src/c.cpp", "#include \"missing.h\"\n#include \"cyc1.h\"\nint main() { return 0; }\n");
    t.write("src/data/res.json", "{}\n");
    t.write("src/CMakeLists.txt", "project(x)\n");
    t.write("bld/gen/config.h", "#define X 1\n");
    const std::string cc =
        "[\n"
        " {\"directory\": \"" + bld + "\", \"file\": \"" + src + "/a.cpp\", \"output\": \"CMakeFiles/fixa.dir/a.cpp.obj\","
        "  \"command\": \"cl.exe /nologo -DQ=\\\\\\\"x y\\\\\\\" /I" + src + "/inc -external:I " + bld + "/gen /Fo" +
        "CMakeFiles/fixa.dir/a.cpp.obj -c " + src + "/a.cpp\"},\n"
        " {\"directory\": \"" + bld + "\", \"file\": \"" + src + "/b.cpp\","
        "  \"arguments\": [\"c++\", \"-I\", \"" + src + "/inc\", \"-o\", \"CMakeFiles/fixa.dir/b.cpp.o\", \"-c\", \"" +
        src + "/b.cpp\"]},\n"
        " {\"directory\": \"" + bld + "\", \"file\": \"" + src + "/c.cpp\", \"output\": \"" + bld +
        "/CMakeFiles/fixc.dir/c.cpp.obj\", \"command\": \"c++ -isystem" + src + "/inc -c " + src + "/c.cpp\"}\n"
        "]\n";
    t.write("bld/compile_commands.json", cc);
    t.write("census.tsv", "revision\tname\trunner\tfiles_named\tenvironment_files\n"
                          "r\tt.fixc\tfixc\t\t\n"
                          "r\tt.res\tcmake\t<src>/data/res.json;<src>/tests/x.cmake\t\n");
    const fs::path out = t.root() / "out";
    auto query = [&](const std::vector<std::string>& changed) {
        Context k;
        k.root = t.root();
        k.args = {"--compile-commands", utf8(t.root() / "bld" / "compile_commands.json"), "--census",
                  utf8(t.root() / "census.tsv"), "--source-root", src, "--out", utf8(out)};
        for (const auto& p : changed) k.args.insert(k.args.end(), {"--changed", p});
        return runCaptured(&run, k);
    };
    const Outcome q1 = query({"inc/shared.h"});
    c.expect("header-reaches-two-of-three",
             q1.exit == kExitOk && q1.contains("affected-object CMakeFiles/fixa.dir/a.cpp.obj") &&
                 q1.contains("affected-object CMakeFiles/fixa.dir/b.cpp.o") && !q1.contains("fixc.dir") &&
                 q1.contains("changed inc/shared.h: units=2 targets=fixa"));
    c.expect("product-target-full-gate", q1.contains("verdict=full-gate") &&
                                             q1.contains("full-gate reason: product target fixa (inc/shared.h)"));
    const std::string graph1 = readText(out / "graph.tsv").value_or("");
    const std::string sum1 = readText(out / "summary.txt").value_or("");
    c.expect("include-forms-and-build-tree-header",
             graph1.find("edge\ta.cpp\tinc/shared.h") != std::string::npos &&
                 graph1.find("edge\ta.cpp\t<build>/gen/config.h") != std::string::npos &&
                 graph1.find("edge\tb.cpp\tinc/mid.h") != std::string::npos &&
                 graph1.find("edge\tinc/mid.h\tinc/shared.h") != std::string::npos &&
                 graph1.find("vector") == std::string::npos,
             graph1);
    c.expect("unresolved-edge", graph1.find("edge\tc.cpp\tunresolved:missing.h") != std::string::npos);
    const Outcome q2 = query({"data/res.json"});
    c.expect("census-resource-selected", q2.contains("affected-test t.res") && q2.contains("verdict=selected"));
    const Outcome q3 = query({"CMakeLists.txt"});
    c.expect("build-file-unknown-edge", q3.contains("verdict=full-gate") &&
                                            q3.contains("full-gate reason: unknown edge (CMakeLists.txt)"));
    const Outcome q4 = query({"src_never/new.cpp"});
    c.expect("unknown-path-full-gate", q4.contains("unknown edge (src_never/new.cpp)"));
    const Outcome q5 = query({"c.cpp"});
    c.expect("test-program-selected", q5.contains("affected-test t.fixc") && q5.contains("verdict=selected") &&
                                          q5.contains("affected-object CMakeFiles/fixc.dir/c.cpp.obj"));
    const Outcome q6 = query({"inc/missing.h"});
    c.expect("unresolved-full-gate", q6.contains("full-gate reason: unresolved include (inc/missing.h)"));
    const Outcome q7 = query({"inc/cyc2.h"});
    c.expect("cycle-terminates", q7.exit == kExitOk && q7.contains("changed inc/cyc2.h: units=1 targets=fixc"));
    const Outcome q8 = query({"inc/shared.h"});
    c.expect("snapshot-deterministic", readText(out / "graph.tsv").value_or("") == graph1 &&
                                           readText(out / "summary.txt").value_or("") == sum1 &&
                                           sum1.find("graph-digest=") != std::string::npos);
    const std::string root = normal(t.root());
    bool leaked = graph1.find(root) != std::string::npos || sum1.find(root) != std::string::npos;
    for (const auto& l : q1.lines) leaked = leaked || l.find(root) != std::string::npos;
    c.expect("root-relative-only", !leaked);
    t.write("bad.json", "{\"not\": \"an array\"}");
    Context k;
    k.root = t.root();
    k.args = {"--compile-commands", utf8(t.root() / "bad.json"), "--out", utf8(out)};
    const Outcome e1 = runCaptured(&run, k);
    k.args = {"--compile-commands", utf8(t.root() / "none.json"), "--out", utf8(out)};
    const Outcome e2 = runCaptured(&run, k);
    c.expect("input-errors-exit-2", e1.exit == kExitError && e2.exit == kExitError);
    c.expect("command-split", splitCommand("\"C:\\a b\\cl.exe\" -DX=\\\"y\\\" /IC:\\inc") ==
                                  std::vector<std::string>{"C:\\a b\\cl.exe", "-DX=\"y\"", "/IC:\\inc"});
}

}  // namespace

MG_REPO_CHECK(dep_graph, "dep-graph",
              "MG-1006: unit/include graph from compile_commands.json with conservative test selection", run,
              selfTest);

}  // namespace mg::repo_check
