#pragma once
// Shared Qt-free fixture for the MG-758 autonomy loop tests (and its successors MG-761..MG-764): a memory song
// workspace whose main holds the MG-367 mode song, a draft branch `draft-auto`, an autonomous MG-359 session on it
// started by the person with explicit limits, the frozen plan item 004 songs and sidecars, and helpers that build located
// constraints the seed realisation fails. Offline: nothing is sent anywhere; the only provider is the scripted mock.
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "../../../core_standalone/session_mode_fixture.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/mgl/timeline.h"
#include "midigenesis/orchestration/autonomy_loop.h"
#include "midigenesis/workspace/request_journal.h"

#define CHECK(x)                                                                         \
    do {                                                                                 \
        if (!(x)) {                                                                      \
            std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); \
            return 1;                                                                    \
        }                                                                                \
    } while (0)

namespace autoloop {

namespace fs = std::filesystem;
using namespace mg;
using namespace mg::orch;

inline std::string readFile(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// One workspace with a started autonomous session. Every member lives as long as the world.
struct World {
    ws::MemoryWorkspaceStore store;
    ws::IdGenerator ids;
    std::optional<ws::WorkspaceService> song;
    std::unique_ptr<SessionService> sessions;
    std::unique_ptr<ws::RequestJournal> journal;
    std::unique_ptr<AutonomousMode> autonomy;
    std::unique_ptr<AutonomyLoop> loop;
    ws::SessionId session;
    bool ok = false;

    explicit World(AutonomyLimits limits = {10, 3600, 0}, ws::SessionMode mode = ws::SessionMode::Autonomous, bool start = true,
                   const char* branchKind = "draft") {
        auto s = ws::WorkspaceService::create(store, "auto-loop", ids);
        if (!s.ok()) return;
        song.emplace(std::move(s).take());
        auto person = ws::DocumentBridge::attach(*song);
        if (!person.ok() || !person.value().edit(mgtest::modeSong(), "seed").ok()) return;
        const ws::BranchKind kind = std::string(branchKind) == "draft" ? ws::BranchKind::Draft : ws::BranchKind::Alternative;
        if (!song->createBranch("draft-auto", kind, "main", ws::Actor::user()).ok()) return;
        sessions = std::make_unique<SessionService>(store, ids, mgtest::StepClock{});
        journal = std::make_unique<ws::RequestJournal>(store, ids, mgtest::StepClock{});
        autonomy = std::make_unique<AutonomousMode>(*song, *sessions, *journal, ids, mgtest::StepClock{});
        auto sid = mgtest::createModeSession(*sessions, mode, "draft-auto");
        if (!sid.ok()) return;
        session = sid.value();
        if (start && mode == ws::SessionMode::Autonomous &&
            !autonomy->start(session, limits, AcceptancePolicy::StageValid, TaskActor::user(), "run the loop").ok())
            return;
        loop = std::make_unique<AutonomyLoop>(*song, *sessions, *autonomy);
        ok = true;
    }
    std::string mainToken() { return song->snapshot("main").take().token.str(); }
    std::size_t mainVersions() { return song->history("main", 1000).take().size(); }
    Composition draftScore() { return song->snapshot("draft-auto").take().envelope.score; }
    std::string draftRevision() {
        auto snap = song->snapshot("draft-auto").take();
        if (!snap.envelope.plan) return {};
        return mgl::revisionOf(mgl::Project{*snap.envelope.plan, snap.envelope.score});
    }
};

struct FrozenSong {
    std::string id, text;
    analysis::AdherenceTargets brief;
};

inline std::vector<FrozenSong> frozenSongs(const fs::path& root) {
    std::vector<std::string> ids;
    for (const auto& e : fs::directory_iterator(root / "tests/fixtures/r6/main/songs"))
        if (e.path().extension() == ".mgl") ids.push_back(e.path().stem().string());
    std::sort(ids.begin(), ids.end());
    std::vector<FrozenSong> out;
    for (const auto& id : ids) {
        auto b = analysis::adherenceTargetsFromText(readFile(root / "tests/fixtures/r6/main/sidecars" / (id + ".targets.json")));
        if (!b.ok()) continue;
        out.push_back(FrozenSong{id, readFile(root / "tests/fixtures/r6/main/songs" / (id + ".mgl")), b.value()});
    }
    return out;
}

// Highest pitch of `track` with an onset in MGL bars from..to of a realisation at `seed`; -1 when none.
inline int spanMaxPitch(const mgl::Document& plan, const std::string& track, int from, int to, std::uint64_t seed) {
    mgl::CompileOptions co;
    co.seed = seed;
    auto r = mgl::compile(plan, co);
    if (!r.ok()) return -1;
    auto tl = mgl::buildTimeline(plan);
    if (!tl.ok()) return -1;
    auto a = tl.timeline->barStart(from), b = tl.timeline->barStart(to + 1);
    if (!a.ok() || !b.ok()) return -1;
    int hi = -1;
    for (const auto& t : r.composition->tracks)
        if (t.name == track)
            for (const auto& n : t.notes)
                if (n.start >= a.value() && n.start < b.value()) hi = std::max(hi, n.pitch);
    return hi;
}

struct LocatedCase {
    FrozenSong song;
    LocatedConstraint constraint;
    int reachSeedOffset = 0;  // the first seed offset (1..8) whose realisation meets the bound
};

// Located cases: a frozen song whose seed-1 realisation satisfies every brief field and every chord fit, and an
// engine track and section whose highest span note at seed 1 is above the best of seeds 2..9, with max_pitch set to
// that best (so a located repair within 8 iterations can meet it; MG-682: the span notes of a located repair with seed
// s equal those of a whole resample with seed s).
inline std::vector<LocatedCase> locatedCases(const fs::path& root, std::size_t want) {
    std::vector<LocatedCase> out;
    for (const auto& fsng : frozenSongs(root)) {
        if (out.size() >= want) break;
        auto parsed = mgl::parseText(fsng.text);
        if (!parsed.ok()) continue;
        const mgl::Document& plan = *parsed.document;
        auto r1 = mgl::compile(plan, mgl::CompileOptions{});
        if (!r1.ok()) continue;
        auto e = evaluateLoopSong(mgl::Project{plan, *r1.composition}, fsng.brief, {}, std::nullopt);
        if (!e.ok() || e.value().satisfiedHard != e.value().hardTotal) continue;
        bool found = false;
        for (const auto& t : r1.composition->tracks) {
            if (found || t.engine.empty() || t.role == TrackRole::Drums || t.role == TrackRole::Percussion) continue;
            for (const auto& sec : r1.composition->sections) {
                const int from = sec.startBar + 1, to = sec.startBar + sec.bars;
                const int h1 = spanMaxPitch(plan, t.name, from, to, 1);
                if (h1 < 0) continue;
                int best = 128, reach = 0;
                for (int k = 1; k <= 8; ++k) {
                    const int h = spanMaxPitch(plan, t.name, from, to, 1 + static_cast<std::uint64_t>(k));
                    if (h >= 0 && h < best) {
                        best = h;
                        reach = k;
                    }
                }
                if (best >= h1 || best >= 128) continue;
                LocatedConstraint c{t.name, from, to, "max_pitch", best, 0, 0};
                // the probe transaction must be accepted for this track and span
                mgl::Project pr{plan, *r1.composition};
                mgl::Transaction tx;
                tx.baseRevision = mgl::revisionOf(pr);
                mgl::TxOp op;
                op.kind = mgl::TxOpKind::RegeneratePhrase;
                op.track = t.name;
                op.from = from;
                op.to = to;
                op.seed = 2;
                tx.ops.push_back(op);
                if (!mgl::applyTransaction(pr, tx).ok) continue;
                out.push_back(LocatedCase{fsng, c, reach});
                found = true;
                break;
            }
        }
    }
    return out;
}

inline LoopOptions frozenOptions(const LocatedCase& c) {
    LoopOptions o;
    o.planText = c.song.text;
    o.brief = c.song.brief;
    o.located = {c.constraint};
    o.seed = 1;
    return o;
}

inline bool contains(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }

}  // namespace autoloop
