// RP-173 governance.reconcile_no_side_effects, converted to C++ by MG-967 (Round 7 HA; was
// test_reconcile_no_side_effects.py). The reconcile and readiness tools have no side effects (MG-643 FR-010,
// MG-619 FR-016):
//   * the native tools (`mg_repo_check round5-handoff` live and --self-test, `release-readiness verify`, `check` and
//     `summary`; binary in MG_REPO_CHECK_EXE) run against the tree, and around each run the git tags, this checkout's
//     HEAD and .autonomy/ledger.json must be byte-identical before and after; each must exit 0 or 1;
//   * the Python guard of the old harness wrapped Python reconcile tools only, and none exists since MG-867 (its TOOLS
//     list was empty); its assertions become one check that no Python reconcile tool exists under scripts/;
//   * the plan lint (src/mgl/lint.cpp, include/midigenesis/mgl/lint.h) uses no file, network, process, Qt or non-core
//     API, checked statically (text after // ignored).
// Prints `ran <tool>: exit <n>` per run and `reconcile no side effects: OK (...)` only when no error was found.
// Usage: mg_core_tests reconcile_no_side_effects [--root <repo root>]   (MG_REPO_CHECK_EXE in the environment)
// Assertion map: specs/967-mg-967-convert-workspace-oracles/evidence/test_reconcile_no_side_effects.assertion-map.md
#include "files.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <regex>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

namespace {

const std::vector<std::vector<std::string>> kNativeTools = {
    {"round5-handoff"},
    {"round5-handoff", "--self-test"},
    {"release-readiness", "verify"},
    {"release-readiness", "check"},
    {"release-readiness", "summary"},
};

const std::vector<std::string> kLintSources = {"src/mgl/lint.cpp", "include/midigenesis/mgl/lint.h"};

// File and network APIs the lint must not use (MG-619 FR-016); the patterns of the old harness, ECMAScript syntax.
const std::vector<std::pair<std::string, std::string>> kLintBanned = {
    {R"(#\s*include\s*<(fstream|filesystem|cstdio|stdio\.h|io\.h|fcntl\.h|windows\.h|winsock2?\.h|ws2tcpip\.h)>)",
     "file/OS/network header"},
    {R"(#\s*include\s*<Q\w+)", "Qt header"},
    {R"(#\s*include\s*"midigenesis/(qt|workspace_qt|shell|mcp)/)", "non-core header"},
    {R"(\b(std::)?(i|o)?fstream\b)", "file stream"},
    {R"(\bstd::filesystem\b)", "std::filesystem"},
    {R"(\b(fopen|_wfopen|fopen_s|freopen|CreateFile[AW]?|ReadFile|WriteFile|_open|_wopen)\s*\()", "file call"},
    {R"(\b(socket|WSAStartup|getaddrinfo|gethostbyname|send|recv|URLDownloadToFile\w*|WinHttp\w+|InternetOpen\w*)\s*\()",
     "network call"},
    {R"(\bstd::system\s*\(|\bsystem\s*\(|\b_popen\s*\(|\bCreateProcess\w*\s*\()", "process call"},
};

fs::path defaultRoot() {
    const fs::path fromSource = fs::path(__FILE__).parent_path().parent_path().parent_path();
    if (fs::exists(fromSource / ".autonomy")) {
        return fromSource;
    }
    for (fs::path p = fs::current_path(); !p.empty(); p = p.parent_path()) {
        if (fs::exists(p / ".autonomy" / "ledger.json")) {
            return p;
        }
        if (p == p.parent_path()) {
            break;
        }
    }
    return fs::current_path();
}

std::string runGit(const fs::path& root, std::vector<std::string> args) {
    mgh::RunSpec spec;
    spec.program = "git";
    spec.args = std::move(args);
    spec.workingDir = root.string();
    spec.timeoutSeconds = 120;
    return mgh::run(spec).out;
}

// Tags and this checkout's HEAD (branch refs are shared between worktrees and move while the test runs).
std::string refsSnapshot(const fs::path& root) {
    return runGit(root, {"for-each-ref", "--format=%(refname) %(objectname)", "refs/tags"}) + "\n--head--\n" +
           runGit(root, {"rev-parse", "HEAD"});
}

std::string ledgerSha(const fs::path& root) {
    const fs::path p = root / ".autonomy" / "ledger.json";
    return fs::is_regular_file(p) ? mgh::sha256File(p) : std::string("missing");
}

std::string trimmed(const std::string& s) {
    const auto b = s.find_first_not_of(" \t\r\n");
    const auto e = s.find_last_not_of(" \t\r\n");
    return b == std::string::npos ? std::string() : s.substr(b, e - b + 1);
}

}  // namespace

MG_TEST_MAIN_ARGS(reconcile_no_side_effects, int argc, char** argv) {
    fs::path root = defaultRoot();
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--root") {
            root = argv[i + 1];
        }
    }
    std::vector<std::string> errors;

    // ---- the plan lint sources
    std::vector<std::pair<std::regex, std::string>> banned;
    for (const auto& [pattern, what] : kLintBanned) {
        banned.emplace_back(std::regex(pattern, std::regex::ECMAScript), what);
    }
    for (const auto& rel : kLintSources) {
        const fs::path p = root / rel;
        if (!fs::is_regular_file(p)) {
            errors.push_back("lint: missing " + rel);  // "RNS-001"
            continue;
        }
        std::istringstream in(mgh::readBytes(p));
        std::string line;
        int n = 0;
        while (std::getline(in, line)) {
            ++n;
            if (!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            const std::string code = line.substr(0, line.find("//"));
            for (const auto& [re, what] : banned) {
                if (std::regex_search(code, re)) {
                    errors.push_back("lint: " + rel + ":" + std::to_string(n) + ": " + what + ": " +
                                     trimmed(line));  // "RNS-002"
                }
            }
        }
    }

    // ---- no Python reconcile tool exists (the old guard's TOOLS list was empty since MG-867)
    std::error_code ec;
    int pythonTools = 0;
    if (fs::is_directory(root / "scripts")) {
        for (const auto& e : fs::directory_iterator(root / "scripts", ec)) {
            const std::string name = e.path().filename().string();
            if (e.is_regular_file() && e.path().extension() == ".py" &&
                (name.find("reconcile") != std::string::npos || name.find("readiness") != std::string::npos ||
                 name.find("handoff") != std::string::npos)) {
                errors.push_back("python reconcile tool scripts/" + name +
                                 " exists; reconcile tools are native (mg_repo_check)");  // "RNS-003"
                ++pythonTools;
            }
        }
    }

    // ---- the native tool runs with before/after identity checks
    const char* exeEnv = std::getenv("MG_REPO_CHECK_EXE");
    const std::string exe = exeEnv ? exeEnv : "";
    if (exe.empty()) {
        errors.push_back("MG_REPO_CHECK_EXE is not set (run through CTest): the native tool runs were not checked");  // "RNS-004"
    }
    for (const auto& tool : exe.empty() ? std::vector<std::vector<std::string>>{} : kNativeTools) {
        std::string name = "mg_repo_check";
        for (const auto& t : tool) {
            name += " " + t;
        }
        const std::string refs0 = refsSnapshot(root);
        const std::string ledger0 = ledgerSha(root);
        mgh::RunSpec spec;
        spec.program = exe;
        spec.args = {tool[0], "--root", root.string()};
        spec.args.insert(spec.args.end(), tool.begin() + 1, tool.end());
        spec.workingDir = root.string();
        spec.timeoutSeconds = 600;
        const auto r = mgh::run(spec);
        const std::string refs1 = refsSnapshot(root);
        const std::string ledger1 = ledgerSha(root);
        if (refs0 != refs1) {
            errors.push_back(name + ": git tags or HEAD changed");  // "RNS-005"
        }
        if (ledger0 != ledger1) {
            errors.push_back(name + ": .autonomy/ledger.json changed");  // "RNS-006"
        }
        if (r.exitCode != 0 && r.exitCode != 1) {
            std::string tail = trimmed(r.out + r.err);
            if (tail.size() > 300) {
                tail = tail.substr(tail.size() - 300);
            }
            errors.push_back(name + ": exit " + std::to_string(r.exitCode) + ": " + tail);  // "RNS-007"
        }
        std::printf("ran %s: exit %d\n", name.c_str(), r.exitCode);
    }

    for (const auto& e : errors) {
        std::printf("ERROR %s\n", e.c_str());
    }
    if (!errors.empty()) {
        std::printf("reconcile no side effects: FAIL (%zu error(s))\n", errors.size());
        return 1;
    }
    std::printf("reconcile no side effects: OK (%d tool runs, %zu native tool runs, %zu lint sources)\n", pythonTools,
                kNativeTools.size(), kLintSources.size());
    return 0;
}
