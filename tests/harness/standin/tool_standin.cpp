// MG-966 (Round 7 HA): mg_tool_standin, a test-only stand-in executable for mutation cases of converted tests that
// call a product tool through an environment variable or path (for example MG_REPO_CHECK_EXE). It accepts any
// arguments; `--root <dir>` names the folder it may change. MG_STANDIN_MODE selects the planted behaviour:
//   exit=<n>      prints `standin: exit <n>` and exits with <n>
//   touch-ledger  appends a newline to <root>/.autonomy/ledger.json (a planted root only), exits 0
//   tag=<name>    runs `git -C <root> tag <name>` (a planted repository only), exits 0
//   (unset)       prints its arguments and exits 0
// Never pointed at the real tree by any case file: mutation cases give it a planted root under the work folder.
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

int main(int argc, char** argv) {
    std::string root;
    for (int i = 1; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--root") {
            root = argv[i + 1];
        }
    }
    const char* modeEnv = std::getenv("MG_STANDIN_MODE");
    const std::string mode = modeEnv ? modeEnv : "";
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
        std::ofstream f(root + "/.autonomy/ledger.json", std::ios::app | std::ios::binary);
        f << "\n";
        std::printf("standin: touched the planted ledger\n");
        return 0;
    }
    if (mode.rfind("tag=", 0) == 0) {
        if (root.empty()) {
            std::fprintf(stderr, "standin: tag needs --root\n");
            return 2;
        }
        const std::string cmd = "git -C \"" + root + "\" tag " + mode.substr(4);
        const int rc = std::system(cmd.c_str());
        std::printf("standin: tagged the planted repository (%d)\n", rc);
        return 0;
    }
    std::printf("standin:");
    for (int i = 1; i < argc; ++i) {
        std::printf(" %s", argv[i]);
    }
    std::printf("\n");
    return 0;
}
