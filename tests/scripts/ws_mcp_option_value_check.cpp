// MG-1713 (specs/1713-mg-1713-mcp-and-role-tools-operator-present) AC-3: midigenesis_ws_mcp given an option with no
// value (last argument, empty value, or another option as the value) prints "<option> needs a value" and exits 2.
// Usage: ws_mcp_option_value_check <midigenesis_ws_mcp>
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "subprocess.h"

MG_TEST_MAIN_ARGS(ws_mcp_option_value_check, int argc, char** argv) {
    if (argc < 2) {
        std::printf("ws_mcp_option_value_check: FAIL usage: ws_mcp_option_value_check <midigenesis_ws_mcp>\n");
        return 2;
    }
    struct Case {
        std::vector<std::string> args;
        std::string option;
    };
    const std::vector<Case> cases = {{{"--workspace"}, "--workspace"},
                                     {{"--workspace", ""}, "--workspace"},
                                     {{"--workspace", "--grant-propose"}, "--workspace"},
                                     {{"--workspace", "x", "--grant-merge"}, "--grant-merge"}};
    int passed = 0;
    for (const auto& c : cases) {
        mgh::RunSpec spec;
        spec.program = argv[1];
        spec.args = c.args;
        spec.timeoutSeconds = 60.0;
        const auto r = mgh::run(spec);
        const std::string want = "midigenesis_ws_mcp: " + c.option + " needs a value";
        if (r.exitCode != 2 || r.err.find(want) == std::string::npos || !r.out.empty()) {
            std::string shown;
            for (const auto& a : c.args) shown += " '" + a + "'";
            std::printf("ws_mcp_option_value_check: FAIL args%s: exit %d, stderr: %s\n", shown.c_str(), r.exitCode,
                        r.err.substr(0, 300).c_str());
            return 1;
        }
        ++passed;
    }
    std::printf("ws_mcp_option_value_check: OK (%d of 4 missing values named, exit 2)\n", passed);
    return 0;
}
