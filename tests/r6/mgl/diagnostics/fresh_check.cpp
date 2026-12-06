// MG-735 (R6-169) governance.r6_mgl_diag_registry_fresh: the committed docs/mgl/grammar/diagnostics.json equals the
// registry export byte for byte; a planted one-byte difference is detected.
//   mg_core_tests r6_mgl_diag_registry_fresh ROOT [--write]
// mg_core only (Qt-free), offline; writes only with --write (the one regeneration command).
#include "mg_test_main.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>

#include "midigenesis/mgl/diagnostic_registry.h"

namespace {
namespace fs = std::filesystem;
constexpr const char* kPath = "docs/mgl/grammar/diagnostics.json";
std::optional<std::string> readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return std::nullopt;
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}
std::string defect(const std::string& generated, const std::optional<std::string>& committed) {
    const std::string cmd = std::string("regenerate with mg_core_tests r6_mgl_diag_registry_fresh <repo> --write");
    if (!committed) return std::string("missing ") + kPath + ": " + cmd;
    if (*committed != generated) return std::string("stale ") + kPath + ": " + cmd;
    return {};
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_mgl_diag_registry_fresh, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_mgl_diag_registry_fresh ROOT [--write]\n");
        return 2;
    }
    const fs::path root = argv[1];
    const std::string text = mg::mgl::diagnosticRegistryJsonText();
    if (argc > 2 && std::strcmp(argv[2], "--write") == 0) {
        std::ofstream(root / kPath, std::ios::binary) << text;
        std::printf("r6_mgl_diag_registry_fresh: wrote %s (%zu bytes)\n", kPath, text.size());
        return 0;
    }
    int failures = 0;
    const auto d = defect(text, readFile(root / kPath));
    if (!d.empty()) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", d.c_str());
    }
    std::string changed = text;
    changed[changed.size() / 2] = changed[changed.size() / 2] == 'x' ? 'y' : 'x';
    const bool planted = defect(text, changed).rfind("stale ", 0) == 0;
    if (!planted) {
        ++failures;
        std::fprintf(stderr, "FAIL: planted one-byte difference not detected\n");
    }
    if (failures) {
        std::fprintf(stderr, "r6_mgl_diag_registry_fresh: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mgl_diag_registry_fresh: OK %s fresh (%zu bytes) planted 1/1\n", kPath, text.size());
    return 0;
}
