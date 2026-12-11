// Self-test support and the helper self-test cases of mg_repo_check (MG-836). Planted trees live in temporary
// directories, so no planted defect is ever committed to the repository.
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <random>
#include <sstream>
#include <system_error>
#include <thread>

#include "repo_check.h"

namespace mg::repo_check {

// Gate fix 2026-12-11: the folder name keeps at most 20 characters of the tag. Long case tags ("rel_" plus a case name) under
// a deep build folder (a gate worktree inside a worktree) pushed planted files past the Windows 260-character path
// limit, so copied ADRs and claim registers were silently missing. The random suffix keeps names unique.
TempTree::TempTree(std::string_view tag) {
    tag = tag.substr(0, 20);
    std::random_device rd;
    std::mt19937_64 gen((static_cast<std::uint64_t>(rd()) << 32) ^ rd());
    std::error_code ec;
    const fs::path base = fs::temp_directory_path(ec);
    for (int attempt = 0; attempt < 100; ++attempt) {
        std::ostringstream name;
        name << "mg_repo_check_" << tag << "_" << std::hex << gen();
        fs::path candidate = base / name.str();
        if (fs::create_directories(candidate, ec) && !ec) {
            root_ = candidate;
            return;
        }
    }
    root_ = base / "mg_repo_check_fallback";
    fs::create_directories(root_, ec);
}

// Chore C11 (2026-12-06): read-only files (planted git objects) and brief holds by an ending child or a scanner made
// remove_all leave folders in %TEMP%; clear read-only attributes and try again for up to 2 s. MG_KEEP_TEMP=1 keeps
// the folder for debugging a failure.
TempTree::~TempTree() {
    const char* keep = std::getenv("MG_KEEP_TEMP");  // NOLINT(concurrency-mt-unsafe): read-only test setting
    if (keep && std::string(keep) == "1") {
        std::cerr << "MG_KEEP_TEMP=1: kept " << utf8(root_) << "\n";
        return;
    }
    std::error_code ec;
    for (int attempt = 0; attempt < 10; ++attempt) {
        fs::remove_all(root_, ec);
        if (!fs::exists(root_, ec)) return;
        for (auto it = fs::recursive_directory_iterator(root_, fs::directory_options::skip_permission_denied, ec);
             !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
            fs::permissions(it->path(), fs::perms::owner_write, fs::perm_options::add, ec);
        ec.clear();
        fs::remove_all(root_, ec);
        if (!fs::exists(root_, ec)) return;
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }
}

void TempTree::write(std::string_view rel, std::string_view text) const { writeText(root_ / pathFromUtf8(rel), text); }

void TempTree::remove(std::string_view rel) const {
    std::error_code ec;
    fs::remove_all(root_ / pathFromUtf8(rel), ec);
}

bool Outcome::contains(std::string_view needle) const {
    return std::any_of(lines.begin(), lines.end(), [&](const std::string& l) { return l.find(needle) != std::string::npos; });
}

Outcome runCaptured(RunFn run, const Context& ctx) {
    std::ostringstream buffer;
    std::streambuf* old = std::cout.rdbuf(buffer.rdbuf());
    Outcome o;
    try {
        o.exit = run(ctx);
    } catch (...) {
        o.exit = -1;
    }
    std::cout.rdbuf(old);
    o.lines = splitLines(buffer.str());
    return o;
}

namespace {

void rootCases(Cases& c) {
    TempTree t("root");
    t.write("CMakePresets.json", "{}\n");
    t.write("a/b/c/keep.txt", "x\n");
    const auto found = findRoot(t.root() / "a" / "b" / "c");
    c.expect("root/nested", found && fs::equivalent(*found, t.root()), "root not found from a nested folder");
    TempTree none("noroot");
    none.write("x/y.txt", "y\n");
    const auto missing = findRoot(none.root() / "x");
    // The temporary folder itself may sit below a repository only by accident; the walk must not stop inside it.
    c.expect("root/missing", !missing || !fs::equivalent(*missing, none.root()), "a folder without the marker was taken as root");
}

void textCases(Cases& c) {
    const auto lines = splitLines("a\r\nb\rc\nd\x0b" "e\xc2\x85" "f\xe2\x80\xa8g\n\n");
    c.expect("splitlines/python", lines == std::vector<std::string>{"a", "b", "c", "d", "e", "f", "g", ""},
             "line boundaries differ from str.splitlines");
    c.expect("splitlines/no-final-empty", splitLines("x\n").size() == 1 && splitLines("").empty(), "trailing newline handling");
    c.expect("suffix/python", pySuffix("a/b.TXT") == ".TXT" && pySuffix(".gitignore").empty() && pySuffix("a.").empty() &&
                                  pySuffix("dir.d/file").empty() && pySuffix("x.tar.gz") == ".gz",
             "suffix differs from PurePath.suffix");
}

const char* kPage =
    "# Guide Title\n"
    "\n"
    "See [the other page](other.md) and [a section](other.md#second-part).\n"
    "Broken file: [gone](missing.md).\n"
    "Broken anchor: [nowhere](other.md#no-such-part).\n"
    "Local: [up](#guide-title) and ![pic](img/p.svg \"title\").\n"
    "External [site](https://example.org/x) is skipped.\n"
    "Code `[not](a-link.md)` is not a link.\n"
    "```\n"
    "[fenced](also-not.md)\n"
    "```\n"
    "## Notes, and *More*!\n"
    "## Notes, and *More*!\n"
    "<a id=\"custom-anchor\"></a>\n"
    "\n"
    "| Kind | Path |\n"
    "|---|:---:|\n"
    "| a | b/c.md |\n";

void markdownCases(Cases& c) {
    const auto links = markdownLinks(kPage);
    std::vector<std::string> targets;
    for (const auto& l : links) targets.push_back(l.target + "@" + std::to_string(l.line));
    c.expect("markdown/links", targets == std::vector<std::string>{"other.md@3", "other.md#second-part@3", "missing.md@4",
                                                                  "other.md#no-such-part@5", "#guide-title@6",
                                                                  "img/p.svg@6", "https://example.org/x@7"},
             "unexpected links (code spans and fences must be skipped)");
    c.expect("markdown/image", links.size() > 5 && links[5].image && !links[4].image, "image flag");
    const auto anchors = markdownAnchors(kPage);
    c.expect("markdown/anchors", anchors == std::vector<std::string>{"guide-title", "notes-and-more", "notes-and-more-1",
                                                                    "custom-anchor"},
             "unexpected anchors");
    const auto rows = markdownTableRows(kPage);
    c.expect("markdown/table", rows.size() == 2 && rows[0].cells == std::vector<std::string>{"Kind", "Path"} &&
                                   rows[1].cells == std::vector<std::string>{"a", "b/c.md"} && rows[1].line == 18,
             "unexpected table rows");
    TempTree t("links");
    t.write("docs/page.md", kPage);
    t.write("docs/other.md", "# Other\n\n## Second part\n");
    t.write("docs/img/p.svg", "<svg/>\n");
    const auto broken = brokenLinks(t.root(), "docs/page.md");
    std::vector<std::string> got;
    for (const auto& d : broken) got.push_back(d.file + ":" + std::to_string(d.line) + " " + d.text);
    c.expect("links/broken", got == std::vector<std::string>{"docs/page.md:4 broken link missing.md (no such file)",
                                                             "docs/page.md:5 broken link other.md#no-such-part (no such anchor)"},
             "broken links not reported exactly once each with their line");
}

void fileCases(Cases& c) {
    TempTree t("files");
    t.write("src/a.cpp", "a\n");
    t.write("src/__pycache__/x.pyc", "p\n");
    t.write("build/out.txt", "b\n");
    t.write("docs/build/kept.md", "k\n");
    t.write(".git/HEAD", "h\n");
    t.write("README.md", "r\n");
    const auto walked = walkFiles(t.root());
    c.expect("files/walk", walked == std::vector<std::string>{"README.md", "docs/build/kept.md", "src/a.cpp"},
             "walk pruning differs from the reference pruning rules");
    t.write("list.txt", std::string("src/a.cpp\0README.md\0gone.txt\0src/a.cpp\0", 39));
    const auto listed = listFiles(t.root(), t.root() / "list.txt");
    c.expect("files/list", listed == std::vector<std::string>{"README.md", "src/a.cpp"},
             "list file not filtered to existing files, sorted and unique");
    t.write("list2.txt", "README.md\r\nsrc/a.cpp\n");
    c.expect("files/list-newline", listFiles(t.root(), t.root() / "list2.txt").size() == 2, "newline list not read");
    c.expect("files/unreadable", !readText(t.root() / "nope.txt"), "missing file read as text");
}

void reporterCases(Cases& c) {
    Reporter r;
    r.defect("a.md", 3, "first");
    r.defect("b.md", 7, "second");
    std::ostringstream buffer;
    std::streambuf* old = std::cout.rdbuf(buffer.rdbuf());
    const int exit = r.finish();
    const int clean = Reporter{}.finish();
    std::cout.rdbuf(old);
    c.expect("report/defects", exit == kExitDefects && buffer.str() == "DEFECT a.md:3 first\nDEFECT b.md:7 second\n",
             "defect lines or exit code");
    c.expect("report/clean", clean == kExitOk, "clean reporter exit code");
}

void jsonCases(Cases& c) {
    TempTree t("json");
    t.write("ok.json", "{\"icons\": {\"a\": {\"file\": \"a.svg\"}}, \"n\": 3}");
    t.write("bad.json", "{\"icons\": ");
    std::string err;
    const auto ok = readJson(t.root() / "ok.json", &err);
    c.expect("json/read", ok && (*ok)["icons"]["a"]["file"].asString() == "a.svg" && (*ok)["n"].asInt() == 3, "values");
    err.clear();
    const auto bad = readJson(t.root() / "bad.json", &err);
    c.expect("json/malformed", !bad && err.find("malformed JSON") != std::string::npos, "malformed JSON not reported");
    c.expect("json/missing", !readJson(t.root() / "none.json", &err), "missing JSON file not reported");
}

}  // namespace

// MG-1005: shared CTest listing reader (backtrace chain, missing command, kind refusal, program keys).
static void ctestCases(Cases& c) {
    TempTree t("ctest_json");
    t.write("ok.json", R"({"kind": "ctestInfo", "version": {"major": 1, "minor": 0},
      "backtraceGraph": {"commands": ["add_test", "include"], "files": ["C:/s/tests/a.cmake", "C:/s/tests/CMakeLists.txt"],
        "nodes": [{"file": 1}, {"file": 1, "line": 14, "command": 1, "parent": 0}, {"file": 0, "line": 7, "command": 0, "parent": 1}]},
      "tests": [{"name": "core.a", "backtrace": 2, "command": ["C:/b/mg_core_tests.exe", "a"],
                 "properties": [{"name": "LABELS", "value": ["x"]}]},
                {"name": "core.b", "backtrace": 9}]})");
    t.write("bad.json", R"({"kind": "other", "tests": []})");
    std::string err;
    const auto ok = readCtestListing(t.root() / "ok.json", &err);
    const auto bad = readCtestListing(t.root() / "bad.json", &err);
    c.expect("ctest-listing-kind", ok.has_value() && !bad.has_value(), "a non-ctestInfo listing is refused");
    if (!ok) return;
    const auto& tests = (*ok)["tests"].asArray();
    bool r1 = false, r2 = true;
    const auto chain = ctestBacktrace(*ok, tests[0], &r1);
    const auto none = ctestBacktrace(*ok, tests[1], &r2);
    c.expect("ctest-backtrace-chain",
             r1 && chain.size() == 2 && chain[0] == "C:/s/tests/a.cmake:7" && chain[1] == "C:/s/tests/CMakeLists.txt:14",
             "innermost first, file:line per node with a line");
    c.expect("ctest-backtrace-out-of-range", !r2 && none.empty());
    c.expect("ctest-missing-command", ctestProgramKey(tests[1]["command"]).empty() && ctestProperty(tests[1], "LABELS") == nullptr);
    c.expect("ctest-property", ctestProperty(tests[0], "LABELS") && ctestProperty(tests[0], "LABELS")->isArray());
    const auto cmd = [](std::initializer_list<const char*> a) {
        Json j = Json::array();
        for (const char* s : a) j.push(s);
        return j;
    };
    c.expect("ctest-program-keys",
             ctestProgramKey(cmd({"C:/b/MG_CORE_TESTS.exe", "a"})) == "mg_core_tests.exe" &&
                 ctestProgramKey(cmd({"/usr/bin/cmake", "-DX=1", "-P", "/s/x_check.cmake"})) == "x_check.cmake" &&
                 ctestProgramKey(cmd({"python3", "-I", "/s/y.py", "--all"})) == "y.py",
             "cmake -P script, python script, else the executable name");
}

void helperSelfTest(Cases& cases) {
    rootCases(cases);
    textCases(cases);
    markdownCases(cases);
    fileCases(cases);
    reporterCases(cases);
    jsonCases(cases);
    ctestCases(cases);
}

}  // namespace mg::repo_check
