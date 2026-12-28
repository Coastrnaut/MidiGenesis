#pragma once
// mg_repo_check: repository checks as subcommands of one portable, Qt-free C++20 program (MG-836).
// Standard library plus the Qt-free JSON reader of mg_core only: no Windows-only headers or calls, no process start,
// no network. The CTest driver (cmake/RepoCheckDriver.cmake) passes the git file list with --files.
//
// Adding a check: create tools/repo_check/checks/<name>.cpp with
//     static int run(const mg::repo_check::Context& ctx);
//     static void selfTest(mg::repo_check::Cases& cases, const mg::repo_check::Context& ctx);
//     MG_REPO_CHECK(my_check, "my-check", "one-line summary", run, selfTest);
// and register it with mg_add_repo_check(NAME <ctest name> CHECK my-check ...) in tests/repo_check/batches/.
#include <cstddef>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/exit_codes.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/text.h"

namespace mg::repo_check {

namespace fs = std::filesystem;

// Exit codes of every subcommand. A separate table from the canonical one (MG-1023): CTest relies on 1 = defects
// found, so the checker does not use the canonical 1 = internal.
inline constexpr int kExitOk = 0;
inline constexpr int kExitDefects = 1;
inline constexpr int kExitError = 2;
static_assert(mg::exitcode::kRepoCheckTable[0].code == kExitOk && mg::exitcode::kRepoCheckTable[0].key == "ok" &&
              mg::exitcode::kRepoCheckTable[1].code == kExitDefects &&
              mg::exitcode::kRepoCheckTable[1].key == "defects" &&
              mg::exitcode::kRepoCheckTable[2].code == kExitError && mg::exitcode::kRepoCheckTable[2].key == "error");

// MG-1023: the one mapping of a helper error (mg::err registry) to this tool's exit code: always kExitError, never a
// defect verdict and never success.
inline int exitForHelperError(const mg::Error&) { return kExitError; }

// Owner 2026-12-05: gate and run evidence under .autonomy/evidence/ is local only (gitignored, not in git). A recorded
// path there whose file is absent from this checkout (fresh clone, CI) is not a defect; checks verify such files only
// where they are present.
inline bool localEvidenceAbsent(const fs::path& root, std::string_view rel) {
    constexpr std::string_view kPrefix = ".autonomy/evidence/";
    if (rel.substr(0, kPrefix.size()) != kPrefix) return false;
    std::error_code ec;
    return !fs::exists(root / fs::path(std::u8string(rel.begin(), rel.end())), ec);
}

struct Context {
    fs::path root;                  // repository root (absolute)
    std::optional<fs::path> files;  // list file written by the CTest driver (git ls-files), if any
    std::vector<std::string> args;  // remaining subcommand arguments
};

// Planted-case recorder used by --self-test and `mg_repo_check self-test`.
class Cases {
public:
    explicit Cases(std::string prefix) : prefix_(std::move(prefix)) {}
    // Records one case; prints "FAIL <prefix>/<name>: <reason>" when ok is false.
    void expect(std::string_view name, bool ok, std::string_view reason = {});
    int total() const { return total_; }
    int failed() const { return failed_; }

private:
    std::string prefix_;
    int total_ = 0;
    int failed_ = 0;
};

using RunFn = int (*)(const Context&);
using SelfTestFn = void (*)(Cases&, const Context&);

struct Check {
    std::string name;
    std::string summary;
    RunFn run = nullptr;
    SelfTestFn selfTest = nullptr;
};

// Registry (helpers/registry.cpp). Registration happens during static initialisation.
bool registerCheck(Check check);
const std::vector<Check>& checks();       // sorted by name
const Check* findCheck(std::string_view name);
std::vector<std::string> duplicateNames();  // names registered more than once (refused at start)

struct Registrar {
    Registrar(const char* name, const char* summary, RunFn run, SelfTestFn selfTest) {
        registerCheck(Check{name, summary, run, selfTest});
    }
};

#define MG_REPO_CHECK(ident, name, summary, run, selfTest) \
    static const ::mg::repo_check::Registrar mg_repo_check_registrar_##ident(name, summary, run, selfTest)

// ---- paths (helpers/paths.cpp) ----
fs::path pathFromUtf8(std::string_view utf8);
std::string utf8(const fs::path& p);       // generic ('/') UTF-8 form
std::string relPosix(const fs::path& root, const fs::path& p);
// Walks up from start to the first folder holding CMakePresets.json.
std::optional<fs::path> findRoot(const fs::path& start);
// Python PurePath(name).suffix of the last path component.
std::string pySuffix(std::string_view path);
// Python str.splitlines() on UTF-8 text (LF, CR, CRLF, VT, FF, FS, GS, RS, NEL, LS, PS).
std::vector<std::string> splitLines(std::string_view text);
using mg::text::asciiLower;  // MG-1028: the shared helpers (identical behaviour, MG-1023 contract)
using mg::text::trim;        // ASCII whitespace

// ---- files (helpers/files.cpp) ----
// Sorted unique repository-relative posix paths of existing regular files: from the list file (NUL or newline
// separated) when given, otherwise a walk pruning .git, node_modules, __pycache__, .venv, venv, .vs, .mypy_cache and
// .pytest_cache anywhere and build, out and .claude directly below root (the rules of the former scripts/ file-list helper, removed by MG-869).
std::vector<std::string> listFiles(const fs::path& root, const std::optional<fs::path>& listFile);
std::vector<std::string> walkFiles(const fs::path& root);
// Reads a file as bytes; nullopt when it cannot be read.
std::optional<std::string> readText(const fs::path& p);
bool writeText(const fs::path& p, std::string_view text);

// ---- markdown (helpers/markdown.cpp) ----
struct Link {
    std::string target;  // raw target, title stripped
    int line = 0;
    bool image = false;
};
std::vector<Link> markdownLinks(std::string_view text);           // outside code fences and code spans
std::string headingAnchor(std::string_view heading);              // GitHub style slug, no duplicate suffix
std::vector<std::string> markdownAnchors(std::string_view text);  // headings (with -1, -2 duplicates) and <a id>
struct TableRow {
    int line = 0;
    std::vector<std::string> cells;
};
std::vector<TableRow> markdownTableRows(std::string_view text);  // separator rows skipped
struct Defect {
    std::string file;
    int line = 0;
    std::string text;
};
// Broken relative links of one page (file relative to root): a missing target file or a missing #anchor.
std::vector<Defect> brokenLinks(const fs::path& root, const std::string& pageRel);

// ---- report (helpers/report.cpp) ----
class Reporter {
public:
    void defect(std::string file, int line, std::string text);  // printed as DEFECT <file>:<line> <text>
    void raw(std::string line);                                 // a check's own historical line format
    const std::vector<std::string>& lines() const { return lines_; }
    std::size_t count() const { return lines_.size(); }
    int finish() const;  // prints every line; kExitDefects when any, else kExitOk

private:
    std::vector<std::string> lines_;
};

// ---- JSON ----
// Parses a JSON file; nullopt plus an error message when it cannot be read or parsed.
std::optional<mg::Json> readJson(const fs::path& p, std::string* error);

// ---- CTest listing (helpers/ctest_json.cpp, MG-1005) ----
// Value after the first `name` argument (empty when absent) and every value of a repeatable option, in order.
std::string optionValue(const Context& ctx, std::string_view name);
std::vector<std::string> optionValues(const Context& ctx, std::string_view name);
// Reads a `ctest --show-only=json-v1` listing: nullopt plus an error when the file cannot be read or parsed, its
// `kind` is not "ctestInfo" or it has no `tests` array.
std::optional<mg::Json> readCtestListing(const fs::path& p, std::string* error);
// The entries of a test's list property ENVIRONMENT or ENVIRONMENT_MODIFICATION, in order.
std::vector<std::string> ctestEntries(const mg::Json& test, std::string_view property);
// Program key of a CTest command: the script after -P for cmake, the first non-option argument for python, otherwise
// the executable file name; lower-case (".exe" kept). Empty when the command is absent.
mg::Json ctestRealCommand(const mg::Json& command);  // MG-1199: the command without the stamp-runner prefix
std::string ctestProgramKey(const mg::Json& command);
// Registration chain of a test, innermost first, as "<file>:<line>" (files as listed). resolved is false when the
// backtrace index or a parent index is out of range.
std::vector<std::string> ctestBacktrace(const mg::Json& listing, const mg::Json& test, bool* resolved);
// A test property by name, or nullptr.
const mg::Json* ctestProperty(const mg::Json& test, std::string_view name);

// ---- self-test support (helpers/selftest.cpp) ----
class TempTree {
public:
    explicit TempTree(std::string_view tag);
    ~TempTree();
    TempTree(const TempTree&) = delete;
    TempTree& operator=(const TempTree&) = delete;
    const fs::path& root() const { return root_; }
    void write(std::string_view rel, std::string_view text) const;
    void remove(std::string_view rel) const;

private:
    fs::path root_;
};

// Runs a check's run function on a context and captures its stdout lines and exit code.
struct Outcome {
    int exit = -1;
    std::vector<std::string> lines;
    bool contains(std::string_view needle) const;
};
Outcome runCaptured(RunFn run, const Context& ctx);

// Built-in helper self-test cases (helpers/selftest.cpp).
void helperSelfTest(Cases& cases);

}  // namespace mg::repo_check
