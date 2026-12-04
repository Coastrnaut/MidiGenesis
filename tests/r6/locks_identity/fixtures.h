// MG-829 (R6-253) shared Qt-free fixtures of the lock-identity checks (core.r6_lock_by_track_id,
// core.r6_lock_duplicate_names, core.r6_lock_id_migration): the RP-178 duplicate-name song (two tracks named Piano), the
// canon fixture (the product's own MGL example theme_development with ECHO renamed LEAD), and workspace helpers.
// Synthetic notes and the product's own example only; no credentials, no copied music.
#pragma once
#include <algorithm>
#include <cstdio>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/examples.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/state.h"
#include "midigenesis/workspace/document_bridge.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x)                                                                          \
    do {                                                                                  \
        if (!(x)) {                                                                       \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__);   \
            return 1;                                                                     \
        }                                                                                 \
    } while (0)

namespace mg829 {

using mg::Composition;
using mg::StableId;

// Tracks named `names` on channels 0.., four quarter notes each, ids allocated in order (track id, then its notes).
inline Composition songOf(const std::vector<std::string>& names) {
    Composition c;
    c.title = "Lock identity";
    for (std::size_t k = 0; k < names.size(); ++k) {
        mg::Track t;
        t.id = c.allocateId();
        t.name = names[k];
        t.channel = static_cast<int>(k);
        t.role = mg::TrackRole::Piano;
        for (int i = 0; i < 4; ++i) {
            mg::Note n;
            n.id = c.allocateId();
            n.start = i * 480;
            n.duration = 480;
            n.pitch = 60 + 4 * static_cast<int>(k) + i;
            t.notes.push_back(n);
        }
        c.tracks.push_back(std::move(t));
    }
    return c;
}

// RP-178 F2-02: two tracks both named Piano.
inline Composition dupSong() { return songOf({"Piano", "Piano"}); }

// The same song as stored by an older file: every track id 0.
inline Composition idlessDupSong() {
    Composition c = dupSong();
    for (auto& t : c.tracks) t.id = 0;
    return c;
}

// The canon fixture: MGL example theme_development (tracks LEAD and ECHO) compiled offline with seed 1, ECHO renamed
// LEAD. Empty composition when the example cannot be compiled (the caller checks).
inline Composition canonSong() {
    for (const auto& ex : mg::mgl::modelExamples()) {
        if (ex.id != "theme_development") continue;
        auto parsed = mg::mgl::parseAny(ex.text);
        if (!parsed.ok()) return {};
        mg::mgl::CompileOptions o;
        o.seed = 1;
        auto compiled = mg::mgl::compile(*parsed.document, o);
        if (!compiled.ok()) return {};
        Composition c = *compiled.composition;
        for (auto& t : c.tracks)
            if (t.name == "ECHO") t.name = "LEAD";
        return c;
    }
    return {};
}

inline Composition editNote(Composition c, std::size_t track) {
    auto& n = c.tracks[track].notes.front();
    n.velocity = n.velocity == 100 ? 101 : 100;
    return c;
}
inline Composition tempoOnly(Composition c, double bpm = 97.0) {
    c.timeMap.setTempo(0, bpm);
    return c;
}
inline Composition withLock(Composition c, std::size_t track, bool on) {
    c.tracks[track].locked = on;
    return c;
}

inline bool refusedWith(const mg::Result<mg::ws::CommitResult>& r, const std::string& code, const std::string& text = {}) {
    if (r.ok()) {
        std::fprintf(stderr, "  expected %s but the change committed\n", code.c_str());
        return false;
    }
    if (r.error().code != code || r.error().message.find(text) == std::string::npos) {
        std::fprintf(stderr, "  expected %s containing '%s', got %s: %s\n", code.c_str(), text.c_str(), r.error().code.c_str(),
                     r.error().message.c_str());
        return false;
    }
    return true;
}
inline bool committed(const mg::Result<mg::ws::CommitResult>& r) {
    if (!r.ok()) std::fprintf(stderr, "  refused: %s: %s\n", r.error().code.c_str(), r.error().message.c_str());
    return r.ok();
}

inline std::size_t versions(mg::ws::WorkspaceService& svc, const std::string& branch = "main") {
    auto h = svc.history(branch, 1000);
    return h.ok() ? h.value().size() : 0;
}

// A person's whole-score commit of `kind` on `branch` against the bridge's head (bypasses gestureKind).
inline mg::Result<mg::ws::CommitResult> commitAs(mg::ws::WorkspaceService& svc, const mg::ws::DocumentBridge& b, Composition score,
                                                 mg::ws::ChangeKind kind, const mg::ws::Actor& who, const std::string& branch = "main") {
    auto env = mg::ws::envelopeWithScore(b.head().envelope, std::move(score), "mg829 check");
    if (!env.ok()) return env.error();
    mg::ws::ChangeRequest req;
    req.branch = branch;
    req.baseToken = b.token();
    req.proposed = std::move(env).take();
    req.kind = kind;
    req.reason = "mg829 check";
    return svc.commit(req, who);
}

}  // namespace mg829
