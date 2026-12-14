// MG-735 (R6-169) governance.r6_mgl_diag_registry_fresh: the committed diagnostics registry equals the registry export
// byte for byte; a planted one-byte difference is detected. MG-1019 (the refactor plan F07-2): the registry lives at
// resources/mgl/diagnostics.json, and the sha256 of its row mgl.diagnostics in resources/MANIFEST.json must equal the
// digest of the generated text; a planted stale manifest digest is detected. --write prints the digest to record (the
// manifest stays hand-edited).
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

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/diagnostic_registry.h"

namespace {
namespace fs = std::filesystem;
constexpr const char* kPath = "resources/mgl/diagnostics.json";
constexpr const char* kManifest = "resources/MANIFEST.json";
constexpr const char* kRowId = "mgl.diagnostics";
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
// The manifest row's digest against the digest of the generated registry (LF text, so the manifest's CRLF folding
// changes nothing).
std::string manifestDefect(const std::string& want, const std::optional<std::string>& manifest) {
    if (!manifest) return std::string("missing ") + kManifest;
    auto j = mg::Json::parse(*manifest);
    if (!j.ok()) return std::string(kManifest) + " is not JSON";
    const mg::Json& rows = j.value()["resources"];
    if (!rows.isArray()) return std::string(kManifest) + " has no resources array";
    for (const auto& row : rows.asArray()) {
        if (row["id"].asString() != kRowId) continue;
        const std::string got = row["sha256"].asString();
        if (got != want)
            return std::string("stale manifest digest for ") + kRowId + ": " + got + " != " + want +
                   " (set the row's sha256 to the digest --write prints)";
        if (row["path"].asString() != kPath) return std::string("manifest row ") + kRowId + " does not name " + kPath;
        return {};
    }
    return std::string(kManifest) + " has no row " + kRowId;
}
}  // namespace

MG_TEST_MAIN_ARGS(r6_mgl_diag_registry_fresh, int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: r6_mgl_diag_registry_fresh ROOT [--write]\n");
        return 2;
    }
    const fs::path root = argv[1];
    const std::string text = mg::mgl::diagnosticRegistryJsonText();
    const std::string digest = mg::sha256Hex(text);
    if (argc > 2 && std::strcmp(argv[2], "--write") == 0) {
        fs::create_directories((root / kPath).parent_path());
        std::ofstream(root / kPath, std::ios::binary) << text;
        std::printf("r6_mgl_diag_registry_fresh: wrote %s (%zu bytes) sha256 %s\n", kPath, text.size(), digest.c_str());
        return 0;
    }
    int failures = 0;
    const auto d = defect(text, readFile(root / kPath));
    if (!d.empty()) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", d.c_str());
    }
    const auto manifest = readFile(root / kManifest);
    const auto m = manifestDefect(digest, manifest);
    if (!m.empty()) {
        ++failures;
        std::fprintf(stderr, "FAIL: %s\n", m.c_str());
    }
    std::string changed = text;
    changed[changed.size() / 2] = changed[changed.size() / 2] == 'x' ? 'y' : 'x';
    int planted = 0;
    if (defect(text, changed).rfind("stale ", 0) == 0) ++planted;
    else std::fprintf(stderr, "FAIL: planted one-byte difference not detected\n");
    // Planted stale manifest digest: the real manifest with this row's digest replaced by the digest of the changed text.
    std::optional<std::string> staleManifest;
    if (manifest) {
        std::string s = *manifest;
        const auto at = s.find(digest);
        if (at != std::string::npos) staleManifest = s.replace(at, digest.size(), mg::sha256Hex(changed));
    }
    if (staleManifest && manifestDefect(digest, staleManifest).rfind("stale manifest digest", 0) == 0) ++planted;
    else std::fprintf(stderr, "FAIL: planted stale manifest digest not detected\n");
    failures += 2 - planted;
    if (failures) {
        std::fprintf(stderr, "r6_mgl_diag_registry_fresh: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("r6_mgl_diag_registry_fresh: OK %s fresh (%zu bytes) manifest digest equal planted %d/2\n", kPath,
                text.size(), planted);
    return 0;
}
