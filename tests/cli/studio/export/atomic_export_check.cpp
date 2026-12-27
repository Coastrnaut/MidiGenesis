// MG-3922 (part c of MG-2119, CAP-0502 AC-4) backlog.cap_0502.ac04_atomic_export: an interrupted studio export leaves either
// the old file or the complete new file, never a partial one, and no temporary file.
//   atomic_export_check <song.mgl> <scratch dir>
// In process on an in-memory project (as export_take_check, MG-3524). For `mid` and `musicxml`, version 1 is exported into a
// folder; version 2 (one note fewer) is then exported over it with the test-only switch Host::exportFaults.outputSave set to
// each save step (MG-1282). Create, Write, Flush and Replace keep the old bytes; FolderFlush (after the replace) leaves the new
// file and the export warns; with no fault the file equals version 2 exported into an empty folder. The fault runs through
// the real atomic writer (MG-3922 changed Invocation::writeOutput so), so its temporary file is made and must be removed. The folder never holds a name the export did not
// write. Planted fault partial-write: a copy cut to half its bytes is refused by the comparison. The kill case is proven at the
// writer level by core.util_save_atomic_kill and the package replace by the MG-1041 bundle tests; nothing is killed here.
// Prints "atomic_export_check: OK". Offline, 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/commands.h"
#include "midigenesis/workspace/envelope.h"
#include "midigenesis/workspace/legacy_import.h"
#include "midigenesis/workspace/store.h"
#include "studio_core.h"

namespace fs = std::filesystem;
using mg::Json;
namespace st = mg::studio;
namespace ws = mg::ws;
using mg::platform::SaveStep;

namespace {

int g_failures = 0;
#define EXPECT(cond, what)                                                                         \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            ++g_failures;                                                                          \
            std::fprintf(stderr, "FAIL %s (%s:%d)\n", std::string(what).c_str(), __FILE__, __LINE__); \
        }                                                                                          \
    } while (0)

std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::set<std::string> names(const fs::path& dir) {
    std::set<std::string> out;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(dir, ec)) out.insert(e.path().filename().generic_string());
    return out;
}

std::string joined(const std::set<std::string>& s) {
    std::string out;
    for (const auto& x : s) out += (out.empty() ? "" : ", ") + x;
    return out;
}

struct RunOut {
    int code = -1;
    std::string out, err;
    Json env;
};

RunOut runStudio(const std::vector<std::string>& args, const st::Host& host) {
    std::ostringstream out, err;
    std::istringstream in;
    RunOut r;
    r.code = st::run(args, host, out, err, in);
    r.out = out.str();
    r.err = err.str();
    auto j = Json::parse(r.out);
    if (j.ok()) r.env = j.value();
    return r;
}
std::string errCode(const RunOut& r) { return r.env["error"]["code"].asString(); }

struct TestProject {
    std::unique_ptr<ws::MemoryWorkspaceStore> store = std::make_unique<ws::MemoryWorkspaceStore>();
    fs::path dir;
    st::Host host() {
        st::Host h;
        h.program = "atomic_export_check";
        ws::MemoryWorkspaceStore* s = store.get();
        h.openProject = [s](const std::string&, bool, bool) -> mg::Result<st::ProjectAccess> {
            st::ProjectAccess a;
            a.store = std::shared_ptr<ws::WorkspaceStore>(std::shared_ptr<void>(), s);  // non-owning
            return a;
        };
        return h;
    }
};

bool makeProject(TestProject& proj, const std::string& song, const fs::path& work) {
    proj.dir = work / "project";
    fs::create_directories(proj.dir);
    auto created = ws::WorkspaceService::create(*proj.store, "atomic export check");
    if (!created.ok()) return std::fprintf(stderr, "create: %s\n", created.error().message.c_str()), false;
    ws::WorkspaceService svc = std::move(created).take();
    auto read = ws::readLegacy(song, ws::LegacyFormat::Mgl, 1);
    if (!read.ok()) return std::fprintf(stderr, "read: %s\n", read.error().message.c_str()), false;
    auto imported = ws::importLegacy(svc, read.value(), std::nullopt, ws::hostActor(ws::Host::Cli));
    if (!imported.ok()) return std::fprintf(stderr, "import: %s\n", imported.error().message.c_str()), false;
    return true;
}

// Version 2 on main: one note fewer (a manual edit).
bool editHead(TestProject& proj) {
    auto opened = ws::WorkspaceService::open(*proj.store);
    if (!opened.ok()) return false;
    ws::WorkspaceService svc = std::move(opened).take();
    const ws::Snapshot head = svc.snapshot("main").value();
    mg::Composition edited = head.envelope.score;
    bool dropped = false;
    for (auto& t : edited.tracks)
        if (!t.notes.empty() && !t.locked) {
            t.notes.pop_back();
            dropped = true;
            break;
        }
    auto env = ws::applyManualEdit(head.envelope, edited, "drop one note");
    if (!dropped || !env.ok()) return false;
    ws::ChangeRequest change;
    change.branch = "main";
    change.baseToken = head.token.str();
    change.proposed = env.value();
    change.reason = "drop one note";
    return svc.commit(change, ws::hostActor(ws::Host::Cli)).ok();
}

std::vector<std::string> exportCmd(const TestProject& proj, const std::string& format, const fs::path& out, bool overwrite) {
    std::vector<std::string> v = {"studio", "export", "--format", format, "--out", out.generic_string()};
    if (overwrite) v.push_back("--overwrite");
    v.insert(v.end(), {"--project", proj.dir.generic_string(), "--json"});
    return v;
}

// The comparison of the check: empty when `got` is exactly one of the allowed files; else what it is.
std::string notWhole(const std::string& got, const std::string& oldBytes, const std::string& newBytes) {
    if (got == oldBytes || got == newBytes) return {};
    return std::to_string(got.size()) + " bytes, neither the old (" + std::to_string(oldBytes.size()) + ") nor the new (" + std::to_string(newBytes.size()) + ") file";
}

const char* stepName(SaveStep s) {
    switch (s) {
        case SaveStep::Create: return "create";
        case SaveStep::Write: return "write";
        case SaveStep::Flush: return "flush";
        case SaveStep::Replace: return "replace";
        case SaveStep::FolderFlush: return "folder flush";
        default: return "none";
    }
}

int run(const std::string& song, const fs::path& work) {
    TestProject proj;
    if (!makeProject(proj, song, work)) return 1;
    st::Host host = proj.host();
    const std::vector<std::string> formats = {"mid", "musicxml"};
    // Version 1 into d-<format>.
    for (const auto& f : formats) {
        fs::create_directories(work / ("d-" + f));
        const auto r = runStudio(exportCmd(proj, f, work / ("d-" + f), false), host);
        EXPECT(r.code == 0, f + ": version 1 export: " + r.out + r.err);
    }
    EXPECT(editHead(proj), "version 2 committed");
    int failedExports = 0, leftovers = 0;
    for (const auto& f : formats) {
        const fs::path d = work / ("d-" + f), ref = work / ("ref-" + f);
        const std::string file = "song." + f;
        fs::create_directories(ref);
        auto r = runStudio(exportCmd(proj, f, ref, false), host);
        EXPECT(r.code == 0, f + ": reference export: " + r.out + r.err);
        const std::string oldBytes = readFile(d / file), newBytes = readFile(ref / file);
        EXPECT(!oldBytes.empty() && !newBytes.empty() && oldBytes != newBytes, f + ": versions 1 and 2 differ");
        const std::set<std::string> before = names(d);

        for (const SaveStep step : {SaveStep::Create, SaveStep::Write, SaveStep::Flush, SaveStep::Replace}) {
            host.exportFaults = {};
            host.exportFaults.outputSave = step;
            r = runStudio(exportCmd(proj, f, d, true), host);
            ++failedExports;
            const std::string where = f + " at " + stepName(step);
            EXPECT(r.code == 3 && errCode(r) == "studio.io.output", where + ": the export fails: " + r.out);
            EXPECT(readFile(d / file) == oldBytes, where + ": the old bytes are kept");
            if (names(d) != before) {
                ++leftovers;
                EXPECT(false, where + ": the folder holds " + joined(names(d)) + ", not " + joined(before));
            }
        }
        // After the replace: the new file is in place.
        host.exportFaults = {};
        host.exportFaults.outputSave = SaveStep::FolderFlush;
        r = runStudio(exportCmd(proj, f, d, true), host);
        ++failedExports;
        EXPECT(r.code == 0 && r.env["warnings"].size() == 1 && r.env["warnings"].asArray()[0].asString().rfind("studio.io.folder_flush: ", 0) == 0,
               f + " at folder flush: the export warns that the folder was not flushed: " + r.out);
        EXPECT(readFile(d / file) == newBytes, f + " at folder flush: the new file is complete");
        if (names(d) != before) {
            ++leftovers;
            EXPECT(false, f + " at folder flush: the folder holds " + joined(names(d)));
        }
        // No fault: complete and equal to the reference.
        host.exportFaults = {};
        r = runStudio(exportCmd(proj, f, d, true), host);
        EXPECT(r.code == 0 && readFile(d / file) == newBytes, f + ": with no fault the file equals the reference: " + r.out + r.err);
        EXPECT(notWhole(readFile(d / file), oldBytes, newBytes).empty(), f + ": the comparison accepts a whole file");
        // Planted fault partial-write: half the new bytes.
        const std::string half = newBytes.substr(0, newBytes.size() / 2);
        EXPECT(!notWhole(half, oldBytes, newBytes).empty(), f + ": planted fault partial-write not caught");
        // No target yet: a failed save leaves nothing.
        const fs::path empty = work / ("empty-" + f);
        fs::create_directories(empty);
        host.exportFaults.outputSave = SaveStep::Write;
        r = runStudio(exportCmd(proj, f, empty, false), host);
        host.exportFaults = {};
        EXPECT(r.code == 3 && names(empty).empty(), f + ": a failed save into an empty folder leaves " + joined(names(empty)));
    }
    std::printf("%d failed exports, %d with leftover files; kill case: core.util_save_atomic_kill; package replace: MG-1041 bundle tests\n",
                failedExports, leftovers);
    EXPECT(failedExports == 10 && leftovers == 0, "10 failed exports, 0 leftovers");
    if (g_failures) return 1;
    std::printf("atomic_export_check: OK\n");
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(atomic_export_check, int argc, char** argv) {
    if (argc != 3) {
        std::fprintf(stderr, "usage: atomic_export_check SONG.mgl SCRATCH\n");
        return 2;
    }
    try {
        std::error_code ec;
        fs::remove_all(argv[2], ec);
        fs::create_directories(argv[2]);
        return run(argv[1], argv[2]);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
}
