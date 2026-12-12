// read-trace (CTest governance.r8_read_trace_selftest and governance.r8_read_trace_fixture, MG-1006, Round 8
// R8F05-AC03): which programs read files under docs/ and specs/, taken from recorded traces rather than from a text
// search, so reads whose path is built at run time are found.
//   mg_repo_check read-trace [--trace FILE ...] [--strace READER=FILE ...] [--reader NAME=SRC[;SRC...] ...] --out DIR
// Record format (--trace): `<reader>\t<absolute path>[\t<status>]`, status `ok` (default) or `attempted`; a line with
// fewer fields or another status is an input error (exit 2). strace format (--strace, one reader per file): open and
// openat lines with a quoted path; `= -1` is `attempted`; other lines are ignored. A relative path is taken relative to
// the checkout. A read whose checkout-relative path and file name both appear in none of its reader's sources is
// `dynamic-only`. A listed reader with no trace line is `not traced` (never "no reads"). Paths outside the checkout
// print as <outside>; paths below r6-holdout*, the root out, .git or .claude print as <excluded>. Writes DIR/reads.tsv
// and DIR/summary.txt. Starts no process.
#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <sstream>

#include "repo_check.h"

namespace mg::repo_check {
namespace {

std::string slashes(std::string s) {
    std::replace(s.begin(), s.end(), '\\', '/');
    return s;
}

struct Read {
    std::string reader, path, status;
};

// Checkout-relative path, or <outside> / <excluded>.
std::string place(const fs::path& root, const std::string& raw) {
    fs::path p = pathFromUtf8(slashes(raw));
    if (p.is_relative()) p = root / p;
    const std::string abs = slashes(utf8(p.lexically_normal()));
    std::string r = slashes(utf8(root.lexically_normal()));
    while (!r.empty() && r.back() == '/') r.pop_back();
    if (abs.size() <= r.size() || abs[r.size()] != '/' || asciiLower(abs.substr(0, r.size())) != asciiLower(r))
        return "<outside>";
    const std::string rel = abs.substr(r.size() + 1);
    const std::string first = rel.substr(0, rel.find('/'));
    if (first == "out" || first == ".git" || first == ".claude") return "<excluded>";
    std::size_t start = 0;
    while (true) {
        if (rel.compare(start, 10, "r6-holdout") == 0) return "<excluded>";
        const auto slash = rel.find('/', start);
        if (slash == std::string::npos) break;
        start = slash + 1;
    }
    return rel;
}

bool readRecord(const fs::path& file, std::vector<Read>* reads, std::string* err) {
    const auto text = readText(file);
    if (!text) {
        *err = "cannot read the trace " + utf8(file.filename());
        return false;
    }
    int ln = 0;
    for (const auto& line : splitLines(*text)) {
        ++ln;
        if (trim(line).empty() || line[0] == '#') continue;
        std::vector<std::string> cells;
        std::stringstream ss(line);
        std::string c;
        while (std::getline(ss, c, '\t')) cells.push_back(c);
        const std::string status = cells.size() >= 3 ? trim(cells[2]) : "ok";
        if (cells.size() < 2 || cells.size() > 3 || trim(cells[0]).empty() || cells[1].empty() ||
            (status != "ok" && status != "attempted")) {
            *err = "malformed trace line " + std::to_string(ln) + " in " + utf8(file.filename());
            return false;
        }
        reads->push_back(Read{trim(cells[0]), cells[1], status});
    }
    return true;
}

bool readStrace(const std::string& reader, const fs::path& file, std::vector<Read>* reads, std::string* err) {
    const auto text = readText(file);
    if (!text) {
        *err = "cannot read the strace log " + utf8(file.filename());
        return false;
    }
    for (const auto& line : splitLines(*text)) {
        auto at = line.find("openat(");
        std::size_t q;
        if (at != std::string::npos) {
            q = line.find('"', at);
        } else if ((at = line.find("open(")) != std::string::npos && (at == 0 || line[at - 1] == ' ' || line[at - 1] == ']')) {
            q = line.find('"', at);
        } else {
            continue;
        }
        if (q == std::string::npos) continue;
        std::string path;
        std::size_t k = q + 1;
        for (; k < line.size() && line[k] != '"'; ++k) {
            if (line[k] == '\\' && k + 1 < line.size()) ++k;
            path += line[k];
        }
        const auto eq = line.find(") = ", k);
        if (eq == std::string::npos) continue;  // unfinished call: its resumed line carries no path
        const bool failed = line.compare(eq + 4, 2, "-1") == 0;
        reads->push_back(Read{reader, path, failed ? "attempted" : "ok"});
    }
    return true;
}

int run(const Context& ctx) {
    const std::string outArg = optionValue(ctx, "--out");
    if (outArg.empty()) {
        std::cout << "read-trace: --out DIR is required\n";
        return kExitError;
    }
    std::string err;
    std::vector<Read> reads;
    for (const auto& f : optionValues(ctx, "--trace"))
        if (!readRecord(fs::absolute(pathFromUtf8(f)), &reads, &err)) {
            std::cout << "read-trace: " << err << "\n";
            return kExitError;
        }
    for (const auto& spec : optionValues(ctx, "--strace")) {
        const auto eq = spec.find('=');
        if (eq == std::string::npos || eq == 0) {
            std::cout << "read-trace: --strace needs READER=FILE\n";
            return kExitError;
        }
        if (!readStrace(spec.substr(0, eq), fs::absolute(pathFromUtf8(spec.substr(eq + 1))), &reads, &err)) {
            std::cout << "read-trace: " << err << "\n";
            return kExitError;
        }
    }
    std::map<std::string, std::string> sources;  // reader -> concatenated source text
    std::set<std::string> listed;
    for (const auto& spec : optionValues(ctx, "--reader")) {
        const auto eq = spec.find('=');
        if (eq == std::string::npos || eq == 0) {
            std::cout << "read-trace: --reader needs NAME=SRC[;SRC...]\n";
            return kExitError;
        }
        const std::string name = spec.substr(0, eq);
        listed.insert(name);
        std::stringstream ss(spec.substr(eq + 1));
        std::string src;
        while (std::getline(ss, src, ';')) {
            if (src.empty()) continue;
            fs::path p = pathFromUtf8(src);
            if (p.is_relative()) p = ctx.root / p;
            const auto text = readText(p);
            if (!text) {
                std::cout << "read-trace: cannot read a source of reader " << name << "\n";
                return kExitError;
            }
            sources[name] += *text + "\n";
        }
    }
    std::set<std::string> rows, traced;
    std::map<std::string, int> perReader;
    int outside = 0, excluded = 0, other = 0, docsReads = 0;
    for (const auto& r : reads) {
        traced.insert(r.reader);
        const std::string where = place(ctx.root, r.path);
        std::string dyn = "-";
        if (where == "<outside>") {
            ++outside;
        } else if (where == "<excluded>") {
            ++excluded;
        } else if (where.rfind("docs/", 0) == 0 || where.rfind("specs/", 0) == 0) {
            ++docsReads;
            ++perReader[r.reader];
            const auto s = sources.find(r.reader);
            if (s == sources.end()) {
                dyn = "no-sources";
            } else {
                const std::string name = where.substr(where.rfind('/') + 1);
                dyn = s->second.find(where) == std::string::npos && s->second.find(name) == std::string::npos ? "yes"
                                                                                                                : "no";
            }
        } else {
            ++other;
            continue;
        }
        rows.insert(r.reader + "\t" + where + "\t" + r.status + "\t" + dyn);
    }
    std::vector<std::string> notTraced;
    for (const auto& name : listed)
        if (!traced.count(name)) {
            notTraced.push_back(name);
            rows.insert(name + "\t-\tnot traced\t-");
        }
    std::string tsv = "reader\tpath\tstatus\tdynamic_only\n";
    for (const auto& r : rows) tsv += r + "\n";
    std::string summary = "# mg_repo_check read-trace (MG-1006, R8F05-AC03): reads under docs/ and specs/ from traces\n";
    summary += "docs-reads=" + std::to_string(docsReads) + " outside=" + std::to_string(outside) +
               " excluded=" + std::to_string(excluded) + " other=" + std::to_string(other) + "\n";
    for (const auto& [reader, n] : perReader) summary += "reader " + reader + " docs-reads=" + std::to_string(n) + "\n";
    for (const auto& n : notTraced) summary += "reader " + n + " not traced\n";
    std::error_code ec;
    const fs::path out = pathFromUtf8(outArg);
    fs::create_directories(out, ec);
    if (!writeText(out / "reads.tsv", tsv) || !writeText(out / "summary.txt", summary)) {
        std::cout << "read-trace: cannot write into the output folder\n";
        return kExitError;
    }
    std::cout << "read trace: OK reads=" << docsReads << " not-traced=" << notTraced.size() << "\n";
    return kExitOk;
}

void selfTest(Cases& c, const Context&) {
    TempTree t("read_trace");
    const std::string root = slashes(utf8(t.root()));
    t.write("docs/lab/dyn.md", "x\n");
    t.write("docs/guide.md", "x\n");
    t.write("specs/x/spec.md", "x\n");
    t.write("src/fixture.cpp", "// builds the path from parts\n");
    t.write("src/static.cpp", "open(\"guide.md\");\n");
    t.write("src/idle.cpp", "\n");
    t.write("trace.tsv", "fixture\t" + root + "/docs/lab/dyn.md\tok\nstatic\t" + root + "/docs/guide.md\n" +
                             "static\t" + root + "/src/static.cpp\tok\n");
    t.write("strace.log",
            "openat(AT_FDCWD, \"" + root + "/specs/x/spec.md\", O_RDONLY|O_CLOEXEC) = 3\n"
            "[pid 12] openat(AT_FDCWD, \"" + root + "/docs/missing.md\", O_RDONLY) = -1 ENOENT (No such file)\n"
            "12345 open(\"/etc/passwd\", O_RDONLY) = 4\n"
            "openat(AT_FDCWD, \"" + root + "/out/r6-holdout/k.md\", O_RDONLY) = 5\n"
            "read(3, \"...\", 4096) = 4\n");
    const fs::path out = t.root() / "o";
    auto runWith = [&](std::vector<std::string> args) {
        Context k;
        k.root = t.root();
        args.insert(args.end(), {"--out", utf8(out)});
        k.args = args;
        return runCaptured(&run, k);
    };
    const std::vector<std::string> readers = {"--reader", "fixture=src/fixture.cpp", "--reader",
                                              "static=src/static.cpp", "--reader", "idle=src/idle.cpp"};
    auto args = readers;
    args.insert(args.end(), {"--trace", utf8(t.root() / "trace.tsv"), "--strace", "tool=" + utf8(t.root() / "strace.log")});
    const Outcome r1 = runWith(args);
    const std::string tsv = readText(out / "reads.tsv").value_or("");
    const std::string sum = readText(out / "summary.txt").value_or("");
    c.expect("dynamic-only-from-trace", r1.exit == kExitOk && tsv.find("fixture\tdocs/lab/dyn.md\tok\tyes\n") != std::string::npos, tsv);
    c.expect("static-name-not-dynamic", tsv.find("static\tdocs/guide.md\tok\tno\n") != std::string::npos);
    c.expect("not-traced-reader", tsv.find("idle\t-\tnot traced\t-\n") != std::string::npos &&
                                      sum.find("reader idle not traced") != std::string::npos);
    c.expect("strace-ok-and-attempted", tsv.find("tool\tspecs/x/spec.md\tok\tno-sources\n") != std::string::npos &&
                                            tsv.find("tool\tdocs/missing.md\tattempted\tno-sources\n") != std::string::npos);
    c.expect("outside-and-excluded-placeholders", tsv.find("tool\t<outside>\tok") != std::string::npos &&
                                                      tsv.find("tool\t<excluded>\tok") != std::string::npos &&
                                                      tsv.find("passwd") == std::string::npos &&
                                                      tsv.find("r6-holdout") == std::string::npos);
    c.expect("other-reads-counted-not-listed", tsv.find("src/static.cpp") == std::string::npos &&
                                                   sum.find("docs-reads=4 outside=1 excluded=1 other=1") != std::string::npos,
             sum);
    c.expect("root-relative-only", tsv.find(root) == std::string::npos && sum.find(root) == std::string::npos);
    const Outcome r2 = runWith(args);
    c.expect("deterministic", r2.exit == kExitOk && readText(out / "reads.tsv").value_or("") == tsv);
    t.write("empty.tsv", "");
    auto emptyArgs = readers;
    emptyArgs.insert(emptyArgs.end(), {"--trace", utf8(t.root() / "empty.tsv")});
    const Outcome r3 = runWith(emptyArgs);
    c.expect("empty-trace-all-not-traced", r3.exit == kExitOk && r3.contains("read trace: OK reads=0 not-traced=3"));
    t.write("bad.tsv", "fixture only-one-field\n");
    t.write("bad2.tsv", "fixture\t/x\tmaybe\n");
    const Outcome e1 = runWith({"--trace", utf8(t.root() / "bad.tsv")});
    const Outcome e2 = runWith({"--trace", utf8(t.root() / "bad2.tsv")});
    const Outcome e3 = runWith({"--trace", utf8(t.root() / "none.tsv")});
    const Outcome e4 = runWith({"--reader", "x=src/none.cpp"});
    c.expect("input-errors-exit-2", e1.exit == kExitError && e1.contains("malformed trace line 1") &&
                                        e2.exit == kExitError && e3.exit == kExitError && e4.exit == kExitError);
}

}  // namespace

MG_REPO_CHECK(read_trace, "read-trace",
              "MG-1006: docs/ and specs/ reads per program from recorded traces (dynamic-only, not traced)", run,
              selfTest);

}  // namespace mg::repo_check
