// MG-551 follow-up (2026-12-01): a 1,000,000-note .mgproj must import. The project reader uses its own documented
// JSON bounds (projectJsonLimits) instead of the 64 MiB general default, and keeps hard upper bounds against hostile
// input: the file size bound, the nesting bound and the element-count bound still refuse before a score is built.
// Optimized builds import the MG-543 notes1m fixture through loadProject and the workspace legacy reader (MG-332);
// debug builds use notes100k and print that notes1m was skipped. No timing is measured or asserted.
#include "mg_test_main.h"
#include "mg_temp_dir.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/pianoroll/stress.h"
#include "midigenesis/workspace/legacy_import.h"

using namespace mg;

namespace {

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        ++failures;
        std::printf("FAIL: %s\n", what.c_str());
    }
}

#if defined(NDEBUG)
constexpr bool kOptimized = true;
#else
constexpr bool kOptimized = false;
#endif

// The documented bounds (docs/lab/engineering/rounds/migrations.md): 256 MiB file and JSON text, depth 128, and 1 element for 7 bytes (MG-4922).
static_assert(kMaxProjectFileBytes == 256u * 1024u * 1024u);
static_assert(kMaxProjectJsonElements == 38'347'923u);

std::size_t noteCount(const Composition& c) {
    std::size_t n = 0;
    for (const auto& t : c.tracks) n += t.notes.size();
    return n;
}

// Writes a project file whose header carries the correct content hash for an arbitrary body.
void writeRaw(const std::filesystem::path& p, const std::string& body) {
    std::string header = "{\"contentSha256\":\"" + sha256Hex(body) + "\",\"format\":\"midigenesis.project\",\"formatVersion\":1}";
    std::ofstream out(p, std::ios::binary);
    out << header << "\n" << body << "\n";
}

void largeImport(const std::filesystem::path& dir, const char* name) {
    auto made = roll::makeStressCase(name);
    check(made.ok(), std::string("stress case created: ") + name);
    if (!made.ok()) return;
    const Composition& song = made.value();
    const std::string fp = roll::stressFingerprint(song);
    const auto path = dir / (std::string(name) + ".mgproj");
    check(saveProject(mg::pathToUtf8(path), song).ok(), std::string("saved ") + name);
    std::error_code ec;
    const auto bytes = std::filesystem::file_size(path, ec);
    std::printf("project_large_import_check: %s file bytes %llu (64 MiB general JSON default %s)\n", name,
                static_cast<unsigned long long>(bytes), bytes > Json::Limits{}.maxBytes ? "exceeded" : "not exceeded");
    check(bytes <= kMaxProjectFileBytes, std::string(name) + " within the project file bound");

    auto back = loadProject(mg::pathToUtf8(path));
    if (!back.ok()) std::printf("project_large_import_check: loadProject %s: %s\n", name, back.error().code.c_str());
    check(back.ok(), std::string("loadProject imports ") + name);
    if (back.ok()) {
        check(noteCount(back.value()) == noteCount(song), std::string(name) + " note count preserved");
        check(roll::stressFingerprint(back.value()) == fp, std::string(name) + " fingerprint preserved");
    }
    auto legacy = ws::readLegacy(mg::pathToUtf8(path), ws::LegacyFormat::Project);
    if (!legacy.ok()) std::printf("project_large_import_check: readLegacy %s: %s\n", name, legacy.error().code.c_str());
    check(legacy.ok(), std::string("workspace legacy reader imports ") + name);
    if (legacy.ok()) check(legacy.value().dropped.empty(), std::string(name) + " legacy import drops nothing");
    std::filesystem::remove(path, ec);
}

void hostile(const std::filesystem::path& dir) {
    // Element bomb: a valid header and hash over a flat array of more elements than the bound.
    {
        std::string body;
        body.reserve(kMaxProjectJsonElements * 2 + 8);
        body += '[';
        for (std::size_t i = 0; i <= kMaxProjectJsonElements; ++i) body += i ? ",0" : "0";
        body += ']';
        const auto p = dir / "bomb.mgproj";
        writeRaw(p, body);
        auto r = loadProject(mg::pathToUtf8(p));
        check(!r.ok() && r.error().code == "json.too_many", "element bomb refused with json.too_many");
    }
    // Nesting bomb: deeper than the depth bound.
    {
        std::string body(200, '[');
        body += std::string(200, ']');
        const auto p = dir / "deep.mgproj";
        writeRaw(p, body);
        auto r = loadProject(mg::pathToUtf8(p));
        check(!r.ok() && r.error().code == "json.too_deep", "nesting bomb refused with json.too_deep");
    }
    // Size bound: a sparse file one byte over the file bound is refused before it is read.
    {
        const auto p = dir / "huge.mgproj";
        { std::ofstream out(p, std::ios::binary); out << "{}"; }
        std::error_code ec;
        std::filesystem::resize_file(p, kMaxProjectFileBytes + 1, ec);
        check(!ec, "oversized file prepared");
        auto r = loadProject(mg::pathToUtf8(p));
        check(!r.ok() && r.error().code == "io.too_large", "file over the project bound refused with io.too_large");
        auto legacy = ws::readLegacy(mg::pathToUtf8(p), ws::LegacyFormat::Project);
        check(!legacy.ok(), "legacy reader refuses the oversized file");
    }
    // The general JSON default is unchanged for every other reader.
    check(Json::Limits{}.maxBytes == 64u * 1024u * 1024u, "general JSON byte default unchanged");
    check(Json::Limits{}.maxElements == 10'000'000u, "general JSON element default unchanged");
}

}  // namespace

MG_TEST_MAIN(project_large_import_check) {
    std::error_code ec;
    // A folder of its own per run (chore 2026-12-05): std::rand() is unseeded, so every run used the same folder and a
    // concurrent run (another build tree, slot or gate) wrote and deleted its files under this one; the json-bomb and
    // oversized-file checks then failed and passed on the rerun.
    const auto unique = std::to_string(std::random_device{}()) + "_" +
                        std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    const auto dir = std::filesystem::temp_directory_path() / ("mg_project_large_import_" + unique);
    const mgtest::TempGuard tempGuard(dir);  // chore C49: removed on every exit, MG_KEEP_TEMP=1 keeps it
    std::filesystem::create_directories(dir, ec);
    largeImport(dir, "notes100k");
    if (kOptimized) largeImport(dir, "notes1m");
    else std::printf("project_large_import_check: notes1m skipped (debug build)\n");
    hostile(dir);
    std::filesystem::remove_all(dir, ec);
    if (failures) {
        std::printf("project_large_import_check: %d failure(s)\n", failures);
        return 1;
    }
    std::printf("project_large_import_check: OK%s\n", kOptimized ? " notes1m imported" : "");
    return 0;
}
