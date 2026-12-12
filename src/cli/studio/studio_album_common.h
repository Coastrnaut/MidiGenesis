#pragma once
// Shared helpers of the Round 6 album analysis commands (MG-702 album arc, MG-703 album motif-map, MG-746 album
// duplicates, MG-765 album sequence): album revision addressing (--album TOKEN or the head), the album revision summary,
// track readings and bible motifs as notes (MG-703, MG-746). Header-only, Qt-free, offline; the MG-691 album commands keep their own copies
// (studio_album_export.cpp) so their behaviour is unchanged.
#include <cstdint>
#include <string>
#include <vector>

#include "studio_core.h"

#include "midigenesis/analysis/album_motif_map.h"
#include "midigenesis/composer/album.h"
#include "midigenesis/composer/album_metrics.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/workspace/album_store.h"

namespace mg::studio::albumcmd {

inline std::string strParam(const Json& p, const char* key) { return p[key].isString() ? p[key].asString() : std::string(); }

inline Json revisionJson(const ws::AlbumRevision& r) {
    Json j = Json::object();
    j["number"] = Json(r.number);
    j["token"] = r.token();
    j["hash"] = r.hash;
    j["tracks"] = Json(static_cast<std::uint64_t>(r.album.tracks.size()));
    return j;
}

// --album TOKEN (an album revision of this workspace) or the head. Errors: ws.album.none (no album, exit 7),
// ws.album.token (malformed or unknown token).
inline Result<ws::AlbumRevision> chosenAlbum(Invocation& inv, ws::AlbumService& albums) {
    const std::string want = strParam(inv.params, "album");
    if (want.empty()) {
        auto h = albums.head();
        if (!h.ok()) return Result<ws::AlbumRevision>(h.error());
        if (!h.value())
            return Result<ws::AlbumRevision>::fail("ws.album.none", "the workspace has no album yet; create one with `studio album create`");
        return *h.value();
    }
    if (auto t = ws::parseAlbumToken(want); !t.ok()) return Result<ws::AlbumRevision>(t.error());
    auto h = albums.history();
    if (!h.ok()) return Result<ws::AlbumRevision>(h.error());
    for (const auto& r : h.value())
        if (r.token() == want) return r;
    return Result<ws::AlbumRevision>::fail("ws.album.token", "no album revision " + want + " in this workspace");
}

// Track ids in album order and, per track, whether its readings were measured (song version) or planned.
inline Json orderJson(const album::Album& a) {
    Json o = Json::array();
    for (const auto& t : a.tracks) o.push(t.id);
    return o;
}
inline Json trackSourcesJson(const std::vector<album::TrackReadings>& readings) {
    Json arr = Json::array();
    for (const auto& r : readings) {
        Json t = Json::object();
        t["id"] = r.trackId;
        t["measured"] = r.measured;
        arr.push(t);
    }
    return arr;
}

// A bible motif as notes at `ppq`: onsets from the resolved MGL motif (whole notes), each note lasting until the next
// pitched onset; the last note keeps the length of its own rhythm value when known, else a quarter.
inline Result<analysis::AlbumMotifInput> motifInput(const album::Motif& m, int ppq) {
    auto shape = album::motifShape(m);
    if (!shape.ok()) return Result<analysis::AlbumMotifInput>(shape.error());
    analysis::AlbumMotifInput in;
    in.name = m.name;
    const auto toTick = [ppq](const Rational& whole) {
        return static_cast<Tick>(whole.num * 4 * ppq / whole.den);
    };
    for (std::size_t i = 0; i < shape->pitches.size(); ++i) {
        Note n;
        n.start = toTick(shape->onsets[i]);
        n.duration = i + 1 < shape->pitches.size() ? toTick(shape->onsets[i + 1]) - n.start : static_cast<Tick>(ppq);
        if (n.duration <= 0) n.duration = 1;
        n.pitch = shape->pitches[i];
        in.notes.push_back(n);
    }
    return in;
}

inline constexpr const char* kAlbumNote = "guards and descriptors, not quality judgements";

}  // namespace mg::studio::albumcmd
