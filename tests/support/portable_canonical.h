#pragma once
// MG-567: canonical portable state of a song, compared byte for byte between the exporting song and the song imported
// from its archive in another process, folder and user profile. Holds the MG-356 persistence fingerprint (heads, main
// token, undo/redo, sessions, tasks, attempts, proposals, decisions, stored candidates), the MG-390 history manifest
// (every revision, parent, content hash, branch head and name) and the canonical music of every retained version.
// Events and transcripts are left out on purpose (an import appends restore events; transcripts are excluded from the
// archive by default and checked separately). Test-only; Qt-free (used by the child process and the Qt test alike).
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/core/project.h"
#include "midigenesis/workspace/history_manifest.h"
#include "persistence_fingerprint.h"

namespace mg::test {

inline Result<std::string> portableCanonical(ws::WorkspaceStore& store) {
    auto fp = persistenceFingerprint(store);
    if (!fp.ok()) return fp.error();
    Json j = Json::object();
    j["fingerprint"] = fp.value();
    {
        auto rd = store.read();
        if (!rd.ok()) return rd.error();
        auto hm = ws::buildHistoryManifest(*rd.value());
        if (!hm.ok()) return hm.error();
        j["history"] = ws::historyManifestToJson(hm.value());
        auto inv = rd.value()->inventory();
        if (!inv.ok()) return inv.error();
        rd.value().reset();
        auto svc = ws::WorkspaceService::open(store);
        if (!svc.ok()) return svc.error();
        Json music = Json::object();
        for (const auto& id : inv.value().revisions) {
            auto s = svc.value().snapshotAt(id.str());
            if (!s.ok()) return s.error();
            music[id.str()] = Json(toJson(s.value().envelope.score).dump());
        }
        j["music"] = music;
    }
    return j.dump();
}

}  // namespace mg::test
