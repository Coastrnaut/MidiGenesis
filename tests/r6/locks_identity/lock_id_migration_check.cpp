// MG-829 (R6-253) Qt-free check core.r6_lock_id_migration (spec US3): songs stored before track locks were matched by
// id keep every lock. Tracks without a usable id get ids in stored order on import (assignMissingTrackIds, legacy
// project import into a workspace); a song already stored in a workspace without track ids is not rewritten and its
// tracks are identified in stored order, so the same locks stay in force.
#include "mg_test_main.h"

#include <filesystem>
#include <random>

#include "fixtures.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/legacy_import.h"

namespace {
using namespace mg829;
namespace ws = mg::ws;
namespace fs = std::filesystem;

StableId maxUsedId(const Composition& c) {
    StableId m = 0;
    for (const auto& t : c.tracks) {
        m = std::max(m, t.id);
        for (const auto& n : t.notes) m = std::max(m, n.id);
    }
    return m;
}

// US3 AS1 / AS4 and the duplicate-id edge case on the composition itself.
int checkAssign() {
    Composition c = withLock(idlessDupSong(), 1, true);
    const StableId used = maxUsedId(c);
    CHECK(mg::assignMissingTrackIds(c) == 2);
    CHECK(c.tracks[0].id == used + 1 && c.tracks[1].id == used + 2);  // stored order, above every used id
    CHECK(c.nextId == used + 3);
    CHECK(c.tracks[0].name == "Piano" && c.tracks[1].name == "Piano");
    CHECK(!c.tracks[0].locked && c.tracks[1].locked);  // the lock stays on the second Piano
    const Composition once = c;
    CHECK(mg::assignMissingTrackIds(c) == 0);
    CHECK(mg::toJson(c).dump() == mg::toJson(once).dump());
    // Duplicated id: the earlier track keeps it, the later one gets a fresh id.
    Composition d = dupSong();
    d.tracks[1].id = d.tracks[0].id;
    const StableId keep = d.tracks[0].id, usedD = maxUsedId(d);
    CHECK(mg::assignMissingTrackIds(d) == 1);
    CHECK(d.tracks[0].id == keep && d.tracks[1].id == std::max<StableId>(usedD, d.nextId - 1));
    CHECK(d.tracks[1].id > usedD);
    // Distinct ids: unchanged.
    Composition e = dupSong();
    const Composition before = e;
    CHECK(mg::assignMissingTrackIds(e) == 0);
    CHECK(mg::toJson(e).dump() == mg::toJson(before).dump());
    std::puts("  assign: ok");
    return 0;
}

// US3 AS1 / AS2: an old project file without track ids imported into a new workspace.
int checkLegacyImport() {
    std::mt19937_64 rng(std::random_device{}());
    const fs::path dir = fs::temp_directory_path() / ("mg829-" + std::to_string(rng()));
    fs::create_directories(dir);
    struct Cleanup {
        fs::path p;
        ~Cleanup() {
            std::error_code ec;
            fs::remove_all(p, ec);
        }
    } cleanup{dir};
    const std::string path = (dir / "two-pianos.mgproj").string();
    CHECK(mg::saveProject(path, withLock(idlessDupSong(), 1, true)).ok());
    auto read = ws::readLegacy(path, ws::LegacyFormat::Project);
    if (!read.ok()) std::fprintf(stderr, "  readLegacy: %s: %s\n", read.error().code.c_str(), read.error().message.c_str());
    CHECK(read.ok());
    const auto& tracks = read.value().envelope.score.tracks;
    CHECK(tracks.size() == 2 && tracks[0].name == "Piano" && tracks[1].name == "Piano");
    CHECK(tracks[0].id != 0 && tracks[1].id != 0 && tracks[0].id < tracks[1].id);
    CHECK(!tracks[0].locked && tracks[1].locked);

    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "imported").take();
    auto out = ws::importLegacy(svc, read.value(), std::nullopt, ws::Actor::user());
    if (!out.ok()) std::fprintf(stderr, "  importLegacy: %s: %s\n", out.error().code.c_str(), out.error().message.c_str());
    CHECK(out.ok());
    auto main = ws::DocumentBridge::attach(svc).take();
    CHECK(main.score().tracks[1].locked && main.score().tracks[0].id != main.score().tracks[1].id);
    CHECK(committed(main.edit(editNote(main.score(), 0), "edit first Piano")));
    CHECK(committed(main.edit(tempoOnly(main.score()), "tempo")));
    CHECK(refusedWith(main.edit(editNote(main.score(), 1), "edit second Piano"), "ws.service.locked", "track:Piano#2 (track 2 of 2)"));
    std::puts("  legacy import: ok");
    return 0;
}

// US3 AS3: a workspace stored before the change keeps its locks on open. The workspace already refuses zero and
// duplicate track ids (score.duplicate_id), so stored versions always carry distinct ids and are never rewritten; songs
// held in memory without ids (older documents before import) are identified in stored order by the lock check.
int checkStored() {
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "stored before").take();
    Composition stored;
    {
        auto writer = ws::DocumentBridge::attach(svc).take();
        CHECK(committed(writer.edit(dupSong(), "seed (older version)")));
        CHECK(committed(writer.edit(withLock(writer.score(), 1, true), "lock second Piano")));
        stored = writer.score();
    }
    // A zero id cannot be stored: the stored song always has ids, so there is nothing to rewrite.
    {
        auto writer = ws::DocumentBridge::attach(svc).take();
        Composition zero = writer.score();
        zero.tracks[0].id = 0;
        CHECK(!writer.edit(zero, "zero id").ok());
    }
    auto main = ws::DocumentBridge::attach(svc).take();  // reopen
    CHECK(mg::toJson(main.score()).dump() == mg::toJson(stored).dump());  // not rewritten, ids unchanged
    CHECK(!main.score().tracks[0].locked && main.score().tracks[1].locked);
    CHECK(committed(main.edit(editNote(main.score(), 0), "edit first Piano")));
    CHECK(committed(main.edit(tempoOnly(main.score()), "tempo")));
    const std::size_t n = versions(svc);
    CHECK(refusedWith(main.edit(editNote(main.score(), 1), "edit second Piano"), "ws.service.locked", "track:Piano#2 (track 2 of 2)"));
    CHECK(versions(svc) == n);

    // In memory, without ids: stored-order identification keeps the lock on the second Piano.
    const Composition idless = withLock(idlessDupSong(), 1, true);
    CHECK(mg::orch::lockViolations(idless, editNote(idless, 0)).empty());
    CHECK(mg::orch::lockViolations(idless, tempoOnly(idless)).empty());
    CHECK((mg::orch::lockViolations(idless, editNote(idless, 1)) == std::vector<std::string>{"track:Piano#2"}));
    CHECK(mg::orch::trackIdentityKey(idless, 1) == "trackname:Piano#2");
    CHECK(mg::orch::lockViolations(idless, withLock(idless, 1, false), {"trackname:Piano#2"}).empty());
    std::puts("  stored: ok");
    return 0;
}

}  // namespace

MG_TEST_MAIN(r6_lock_id_migration_check) {
    if (checkAssign() || checkLegacyImport() || checkStored()) return 1;
    std::puts("r6_lock_id_migration_check: OK");
    return 0;
}
