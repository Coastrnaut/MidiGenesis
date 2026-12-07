// MG-966 (Round 7 HA): mg_tool_standin, a test-only stand-in executable for mutation cases of converted tests that
// call a product tool through an environment variable or path (for example MG_REPO_CHECK_EXE). It accepts any
// arguments; `--root <dir>` names the folder it may change. MG_STANDIN_MODE selects the planted behaviour:
//   exit=<n>      prints `standin: exit <n>` and exits with <n>
//   touch-ledger  appends a newline to <root>/.autonomy/ledger.json (a planted root only), exits 0
//   tag=<name>    runs `git -C <root> tag <name>` (a planted repository only), exits 0
//   copy=<dir>    copies the regular files of <dir> (a planted folder) into the folder named by the last argument
//                 (created), exits 0; for stand-ins of dump-writing check programs
//   proxy=<exe>   runs <exe> with the same arguments and passes its output and exit status through; when an argument
//                 is `-` it reads stdin first and forwards it. If MG_STANDIN_MATCH is set and occurs in that stdin, the
//                 real program is not run: the stand-in prints MG_STANDIN_MATCH_OUT (if set) and exits with
//                 MG_STANDIN_MATCH_EXIT (default 1). A planted fault for one request of a product CLI.
//   (unset)       prints its arguments and exits 0
// MG_STANDIN_PRINT, when set, is printed as one stdout line first (for example a check program's OK line).
// Arguments are read as UTF-8 (wide command line on Windows), so non-ASCII paths pass through a proxy unchanged.
// Never pointed at the real tree by any case file: mutation cases give it a planted root under the work folder.
#include "subprocess.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#endif

namespace {

namespace fs = std::filesystem;

fs::path utf8Path(const std::string& s) { return fs::path(std::u8string(s.begin(), s.end())); }

std::string envOr(const char* name, const std::string& fallback) {
    const char* v = std::getenv(name);
    return v ? std::string(v) : fallback;
}

int standinMain(const std::vector<std::string>& args) {
    std::string root;
    for (size_t i = 0; i + 1 < args.size(); ++i) {
        if (args[i] == "--root") {
            root = args[i + 1];
        }
    }
    const std::string mode = envOr("MG_STANDIN_MODE", "");
    if (const char* printEnv = std::getenv("MG_STANDIN_PRINT")) {
        std::printf("%s\n", printEnv);
    }
    if (mode.rfind("proxy=", 0) == 0) {
        std::string input;
        bool readsStdin = false;
        for (const auto& a : args) {
            readsStdin = readsStdin || a == "-";
        }
        if (readsStdin) {
#ifdef _WIN32
            (void)_setmode(_fileno(stdin), _O_BINARY);
#endif
            input.assign(std::istreambuf_iterator<char>(std::cin), std::istreambuf_iterator<char>());
        }
        const std::string match = envOr("MG_STANDIN_MATCH", "");
        if (!match.empty() && input.find(match) != std::string::npos) {
            const std::string out = envOr("MG_STANDIN_MATCH_OUT", "");
            if (!out.empty()) {
                std::printf("%s\n", out.c_str());
            }
            return std::atoi(envOr("MG_STANDIN_MATCH_EXIT", "1").c_str());
        }
        mgh::RunSpec spec;
        spec.program = mode.substr(6);
        spec.args = args;
        spec.stdinText = input;
        spec.timeoutSeconds = 300;
        const auto r = mgh::run(spec);
        std::fwrite(r.out.data(), 1, r.out.size(), stdout);
        std::fwrite(r.err.data(), 1, r.err.size(), stderr);
        return r.startFailed ? 125 : r.exitCode;
    }
    if (mode.rfind("copy=", 0) == 0) {
        if (args.empty()) {
            std::fprintf(stderr, "standin: copy needs a destination argument\n");
            return 2;
        }
        const fs::path dest = utf8Path(args.back());
        std::error_code ec;
        fs::create_directories(dest, ec);
        for (const auto& e : fs::directory_iterator(utf8Path(mode.substr(5)), ec)) {
            if (e.is_regular_file()) {
                fs::copy_file(e.path(), dest / e.path().filename(), fs::copy_options::overwrite_existing, ec);
            }
        }
        if (ec) {
            std::fprintf(stderr, "standin: copy failed: %s\n", ec.message().c_str());
            return 2;
        }
        return 0;
    }
    if (mode.rfind("exit=", 0) == 0) {
        const int code = std::atoi(mode.c_str() + 5);
        std::printf("standin: exit %d\n", code);
        return code;
    }
    if (mode == "touch-ledger") {
        if (root.empty()) {
            std::fprintf(stderr, "standin: touch-ledger needs --root\n");
            return 2;
        }
        std::ofstream f(utf8Path(root) / ".autonomy" / "ledger.json", std::ios::app | std::ios::binary);
        f << "\n";
        std::printf("standin: touched the planted ledger\n");
        return 0;
    }
    if (mode.rfind("tag=", 0) == 0) {
        if (root.empty()) {
            std::fprintf(stderr, "standin: tag needs --root\n");
            return 2;
        }
        mgh::RunSpec spec;
        spec.program = "git";
        spec.args = {"-C", root, "tag", mode.substr(4)};
        const auto r = mgh::run(spec);
        std::printf("standin: tagged the planted repository (%d)\n", r.exitCode);
        return 0;
    }
    std::printf("standin:");
    for (const auto& a : args) {
        std::printf(" %s", a.c_str());
    }
    std::printf("\n");
    return 0;
}

}  // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t** argv) {
    (void)_setmode(_fileno(stdout), _O_BINARY);
    (void)_setmode(_fileno(stderr), _O_BINARY);
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) {
        const int n = WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, nullptr, 0, nullptr, nullptr);
        std::string s(n > 0 ? static_cast<size_t>(n - 1) : 0, '\0');
        if (n > 1) {
            WideCharToMultiByte(CP_UTF8, 0, argv[i], -1, s.data(), n, nullptr, nullptr);
        }
        args.push_back(s);
    }
    return standinMain(args);
}
#else
int main(int argc, char** argv) { return standinMain(std::vector<std::string>(argv + 1, argv + argc)); }
#endif
