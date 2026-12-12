#pragma once
// Shared support of the MG-768 album loop tests (core.r6_auto_album_loop, core.r6_auto_album_locality): runs an album
// brief from tests/r6/autonomy/album/albums/ (with its optional <name>.scripts.json) through AutonomousAlbum on a
// memory workspace (the MG-758 test World), with one decision log for the album session and one for the track loops.
#include <memory>
#include <optional>
#include <string>

#include "../loop/auto_loop_common.h"
#include "midigenesis/composer/autonomous_album.h"
#include "midigenesis/workspace/album_store.h"
#include "midigenesis/orchestration/autonomy_log.h"

namespace albumtest {
using namespace autoloop;
using namespace mg::composer;

struct AlbumWorld {
    World w;
    std::unique_ptr<DecisionLog> log, trackLog;
    std::unique_ptr<AutonomousAlbum> album;
    AlbumWorld() {
        log = std::make_unique<DecisionLog>(w.store, w.ids, mgtest::StepClock{});
        trackLog = std::make_unique<DecisionLog>(w.store, w.ids, mgtest::StepClock{});
        album = std::make_unique<AutonomousAlbum>(*w.song, *w.sessions, *w.autonomy, *w.loop, log.get(), trackLog.get());
    }
    // The envelope hash of a branch head ("" when unreadable).
    std::string hashOf(const std::string& branch) {
        auto s = w.song->snapshot(branch);
        return s.ok() ? s.value().revision.envelopeHash : std::string();
    }
    // The album session's records of run `logRun` (the album session is on branch `run.branch`).
    std::vector<DecisionRecord> records(const AlbumRun& run) {
        std::vector<DecisionRecord> out;
        auto list = w.sessions->list();
        if (!list.ok()) return out;
        auto snap = w.song->snapshot(run.branch);
        if (!snap.ok()) return out;
        for (const auto& r : list.value())
            if (r.branch.str() == snap.value().branch.id.str()) {
                auto recs = log->read(r.id);
                if (recs.ok())
                    for (const auto& x : recs.value())
                        if (x.run == run.logRun) out.push_back(x);
            }
        return out;
    }
};

inline std::optional<AlbumRunOptions> loadAlbum(const fs::path& root, const std::string& name, bool withScripts) {
    const fs::path dir = root / "tests/r6/autonomy/album/albums";
    auto j = Json::parse(readFile(dir / (name + ".json")));
    if (!j.ok()) return std::nullopt;
    auto o = albumRunOptionsFromBrief(j.value());
    if (!o.ok()) {
        std::fprintf(stderr, "%s: %s %s\n", name.c_str(), o.error().code.c_str(), o.error().message.c_str());
        return std::nullopt;
    }
    AlbumRunOptions opts = o.value();
    if (withScripts) {
        auto s = Json::parse(readFile(dir / (name + ".scripts.json")));
        if (!s.ok()) return std::nullopt;
        auto m = albumScriptsFromJson(s.value());
        if (!m.ok()) {
            std::fprintf(stderr, "%s scripts: %s\n", name.c_str(), m.error().message.c_str());
            return std::nullopt;
        }
        opts.mockScripts = m.value();
        opts.provider = "mock";
    }
    opts.stop.maxIterations = 2;
    return opts;
}

// Every check that held after the first album check still holds in the last album check of the run (SC-002).
inline bool heldStillHolds(const AlbumRun& run) {
    if (!run.checks.isArray() || run.checks.asArray().empty()) return true;
    const Json& last = run.checks.asArray().back()["items"];
    for (const auto& h : run.held)
        if (!last[h].asBool(false)) return false;
    return true;
}

}  // namespace albumtest
