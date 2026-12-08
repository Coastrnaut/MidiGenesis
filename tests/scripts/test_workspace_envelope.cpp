// MG-320 governance.workspace_envelope_oracle, converted to C++ by MG-967 (Round 7 HA; was test_workspace_envelope.py).
// Independent hash oracle for the canonical revision envelope: runs workspace_envelope_core_check with a dump folder,
// then recomputes every component name with the test-only sha256 of tests/harness (independent of the core SHA-256)
// over "mgblob1 <kind> <size>\0" + bytes, and checks that the envelope object names exactly the dumped components.
// Usage: mg_core_tests workspace_envelope_oracle <path-to-check-exe> [--program NAME] <work-dir>
// Assertion map: specs/967-mg-967-convert-workspace-oracles/evidence/test_workspace_envelope.assertion-map.md
#include "files.h"
#include "json_canon.h"
#include "mg_test_main.h"
#include "subprocess.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

MG_TEST_MAIN_ARGS(workspace_envelope_oracle, int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    std::vector<std::string> program;
    const auto it = std::find(args.begin(), args.end(), "--program");
    if (it != args.end()) {
        if (it + 1 != args.end()) {
            program.push_back(*(it + 1));
            args.erase(it, it + 2);
        } else {
            args.erase(it);
        }
    }
    if (args.size() < 2) {
        std::printf("usage: workspace_envelope_oracle <check-exe> [--program NAME] <work-dir>\n");
        return 2;
    }
    const std::string exe = args[0];
    const fs::path work = args[1];
    std::error_code ec;
    fs::remove_all(work, ec);

    mgh::RunSpec spec;
    spec.program = exe;
    spec.args = program;
    spec.args.push_back(work.string());
    spec.timeoutSeconds = 120;
    const auto r = mgh::run(spec);
    if (r.exitCode != 0 || r.out.find("workspace_envelope_check: OK") == std::string::npos) {  // "ENV-001"
        std::printf("%s%s\n", r.out.c_str(), r.err.c_str());
        std::printf("workspace_envelope_oracle: FAIL (check executable failed)\n");
        return 1;
    }

    std::vector<fs::path> files;
    for (const auto& e : fs::directory_iterator(work, ec)) {
        if (e.is_regular_file() && e.path().extension() == ".bin") {
            files.push_back(e.path());
        }
    }
    std::sort(files.begin(), files.end(), [](const fs::path& a, const fs::path& b) {
        return a.filename().string() < b.filename().string();
    });

    std::vector<std::string> errors;
    std::map<std::string, std::vector<std::pair<std::string, std::string>>> byKind;
    for (const auto& f : files) {
        const std::string fname = f.filename().string();
        const auto dash = fname.find('-');
        const std::string kind = dash == std::string::npos ? fname : fname.substr(0, dash);
        const std::string rest = dash == std::string::npos ? std::string() : fname.substr(dash + 1);
        const std::string name = rest.size() >= 4 ? rest.substr(0, rest.size() - 4) : std::string();
        const std::string data = mgh::readBytes(f);
        std::string pre = "mgblob1 " + kind + " " + std::to_string(data.size());
        pre.push_back('\0');
        const std::string digest = mgh::sha256Hex(pre + data);
        if (digest != name) {
            errors.push_back(fname + ": oracle hash " + digest);  // "ENV-002"
        }
        byKind[kind].push_back({name, data});
    }
    const auto envIt = byKind.find("envelope");
    if (envIt == byKind.end() || envIt->second.size() != 1) {
        errors.push_back("expected exactly one envelope component");  // "ENV-003"
    } else {
        const std::string& envBytes = envIt->second[0].second;
        mgh::JsonValue env;
        bool parsed = true;
        try {
            env = mgh::parseJson(envBytes);
        } catch (const mgh::JsonError& e) {
            errors.push_back(std::string("envelope is not JSON: ") + e.what());  // "ENV-008"
            parsed = false;
        }
        if (parsed) {
            const auto* schema = env.find("schema");
            if (!schema || schema->kind != mgh::JsonValue::Kind::String || schema->text != "mg.revision.envelope/1") {
                errors.push_back("envelope schema field");  // "ENV-004"
            }
            for (const char* field : {"score", "constraints", "locks"}) {
                std::vector<std::string> dumped;
                const auto k = byKind.find(field);
                if (k != byKind.end()) {
                    for (const auto& [n, d] : k->second) {
                        (void)d;
                        dumped.push_back(n);
                    }
                }
                const auto* v = env.find(field);
                const bool names = v && v->kind == mgh::JsonValue::Kind::String && dumped.size() == 1 &&
                                   dumped[0] == v->text;
                if (!names) {
                    errors.push_back(std::string("envelope field ") + field +
                                     " does not name the dumped component");  // "ENV-005"
                }
            }
            const auto* planState = env.find("plan_state");
            const auto* plan = env.find("plan");
            if (planState && planState->kind == mgh::JsonValue::Kind::String && planState->text == "none" && plan &&
                plan->kind != mgh::JsonValue::Kind::Null) {
                errors.push_back("plan hash present with plan state none");  // "ENV-006"
            }
            // Canonical form: no insignificant whitespace, sorted keys.
            if (mgh::canonical(env) != envBytes) {
                errors.push_back("envelope bytes are not in sorted-key, whitespace-free form");  // "ENV-007"
            }
        }
    }
    for (const auto& e : errors) {
        std::printf("ERROR %s\n", e.c_str());
    }
    std::printf("verified %zu components with the test-only sha256\n", files.size());
    std::printf("%s\n", errors.empty() ? "workspace_envelope_oracle: OK" : "workspace_envelope_oracle: FAIL");
    return errors.empty() ? 0 : 1;
}
