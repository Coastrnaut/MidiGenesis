// MG-1611 backlog.cap_0223.ac04_comp_takes_then_accept: parts of three draft takes (branches) are combined into a comp,
// edited and auditioned; accept is refused before an audition and after a later edit, then stores exactly one version on
// the target branch holding the comp with every edit; nothing is written before accept; stale, other-branch, no-op and
// start refusals store nothing and keep the comp. Qt-free, in-memory workspace, Qt-free transport state.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/workspace/take_comp.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)
#define CODE(r, c) ([&](const auto& res_) { return !res_.ok() && res_.error().code == (c); }(r))

namespace {
using namespace mg;
using namespace mg::ws;

constexpr Tick kBar = 1920;
constexpr StableId kBass = 1, kLead = 2;

Composition take(int offset) {
    Composition c;
    c.title = "Takes";
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = static_cast<StableId>(k + 1);
        t.name = k == 0 ? "Bass" : "Lead";
        t.role = k == 0 ? TrackRole::Bass : TrackRole::Lead;
        t.channel = k;
        c.tracks.push_back(t);
    }
    c.nextId = 3;
    for (int k = 0; k < 2; ++k)
        for (int i = 0; i < 16; ++i) {
            Note n;
            n.id = c.allocateId();
            n.start = i * 960;
            n.duration = 480;
            n.pitch = (k == 0 ? 36 : 64) + offset + i % 3;
            c.tracks[k].notes.push_back(n);
        }
    return c;
}

using Key = std::tuple<Tick, int, Tick, int>;
std::vector<Key> keys(const Composition& c, StableId track, Tick from, Tick to) {
    std::vector<Key> out;
    for (const auto& t : c.tracks)
        if (t.id == track)
            for (const auto& n : t.notes)
                if (n.start >= from && n.start < to) out.emplace_back(n.start, n.pitch, n.duration, n.velocity);
    std::sort(out.begin(), out.end());
    return out;
}

struct Counts {
    std::size_t versions = 0, events = 0;
    bool operator==(const Counts&) const = default;
};
Counts counts(WorkspaceService& s, MemoryWorkspaceStore& st) {
    return {s.graph().take().size(), st.read().take()->events(1000000).take().size()};
}

int run() {
    MemoryWorkspaceStore store;
    auto svc = WorkspaceService::create(store, "song").take();
    auto main = DocumentBridge::attach(svc).take();
    CHECK(main.edit(take(0), "start").ok());
    for (int k = 1; k <= 3; ++k) {
        const std::string name = "take " + std::to_string(k);
        CHECK(svc.createBranch(name, BranchKind::Draft, "main", Actor::user()).ok());
        auto b = DocumentBridge::attach(svc, name).take();
        CHECK(b.edit(take(k * 2), name).ok());
    }
    const Composition t1 = svc.snapshot("take 1").take().envelope.score;
    const Composition t2 = svc.snapshot("take 2").take().envelope.score;
    const Composition t3 = svc.snapshot("take 3").take().envelope.score;

    // Start refusals.
    CHECK(CODE(TakeComp::start(svc, "main", {"take 1"}), "ws.comp.takes"));
    CHECK(CODE(TakeComp::start(svc, "main", {"take 1", "nope"}), "ws.comp.take"));
    CHECK(CODE(TakeComp::start(svc, "main", {"take 1", "take 1"}), "ws.comp.take"));
    CHECK(CODE(TakeComp::start(svc, "main", {"take 1", "main"}), "ws.comp.take"));

    const Counts c0 = counts(svc, store);
    auto comp = TakeComp::start(svc, "main", {"take 1", "take 2", "take 3"});
    CHECK(comp.ok());
    CHECK(comp->pick(0, kBass, 0, 4).ok());
    CHECK(comp->pick(2, kBass, 4, 4).ok());
    CHECK(comp->pick(1, kLead, 0, 8).ok());
    CHECK(comp->picks().size() == 3);
    CHECK(comp->picks()[1].take == 2 && comp->picks()[1].track == kBass && comp->picks()[1].startBar == 4 && comp->picks()[1].bars == 4);
    // Pick refusals leave the comp unchanged.
    const std::string before = toJson(comp->comp()).dump();
    CHECK(CODE(comp->pick(5, kBass, 0, 1), "ws.comp.take"));
    CHECK(CODE(comp->pick(0, 99, 0, 1), "ws.comp.track"));
    CHECK(CODE(comp->pick(0, kBass, -1, 1), "ws.comp.range"));
    CHECK(CODE(comp->pick(0, kBass, 0, 0), "ws.comp.range"));
    CHECK(toJson(comp->comp()).dump() == before && comp->picks().size() == 3);
    // The comp is the takes' parts.
    CHECK(keys(comp->comp(), kBass, 0, 4 * kBar) == keys(t1, kBass, 0, 4 * kBar));
    CHECK(keys(comp->comp(), kBass, 4 * kBar, 8 * kBar) == keys(t3, kBass, 4 * kBar, 8 * kBar));
    CHECK(keys(comp->comp(), kLead, 0, 8 * kBar) == keys(t2, kLead, 0, 8 * kBar));

    // An edit made during comping.
    Composition edited = comp->comp();
    edited.findTrack(kLead)->notes[3].pitch = 90;
    comp->edit(edited);
    transport::TransportState player;
    CHECK(CODE(comp->accept(main, "too early"), "ws.comp.not_auditioned"));
    CHECK(comp->audition(player, 16.0).ok());
    CHECK(player.snapshot().owner == transport::TransportOwner::CandidateAudition && player.snapshot().contentKey == comp->contentKey());
    CHECK(comp->auditioned());
    // A later pick (another edit) needs a new audition; the earlier edit survives it.
    CHECK(comp->pick(1, kBass, 6, 1).ok());
    CHECK(!comp->auditioned());
    CHECK(CODE(comp->accept(main, "stale audition"), "ws.comp.not_auditioned"));
    CHECK(comp->comp().tracks[1].notes[3].pitch == 90);
    CHECK(counts(svc, store) == c0);  // nothing written before accept

    // A refused audition does not count.
    CHECK(!comp->audition(player, 0.0).ok());
    CHECK(!comp->auditioned());
    CHECK(comp->audition(player, 16.0).ok());

    // Accepting through another branch's view: refused.
    auto t1Bridge = DocumentBridge::attach(svc, "take 1").take();
    CHECK(CODE(comp->accept(t1Bridge, "wrong branch"), "ws.bridge.branch"));
    CHECK(counts(svc, store) == c0);

    // Accept: exactly one version, equal to the comp with every edit.
    const std::string expected = toJson(comp->comp()).dump();
    auto done = comp->accept(main, "best of three");
    CHECK(done.ok());
    CHECK(counts(svc, store).versions == c0.versions + 1);
    auto head = svc.snapshot("main").take();
    CHECK(toJson(head.envelope.score).dump() == expected);
    CHECK(head.envelope.score.tracks[1].notes[3].pitch == 90);
    CHECK(keys(head.envelope.score, kBass, 6 * kBar, 7 * kBar) == keys(t2, kBass, 6 * kBar, 7 * kBar));
    auto meta = svc.revisionMetadata(head.revision.id.str()).take();
    CHECK(meta.author == "user" && meta.operation == "manual_edit");
    CHECK(meta.rationale.find("take 1") != std::string::npos && meta.rationale.find("take 3") != std::string::npos);

    // A second session whose start head moved: stale, the comp kept.
    auto again = TakeComp::start(svc, "main", {"take 1", "take 2"});
    CHECK(again.ok());
    CHECK(again->pick(0, kLead, 0, 2).ok());
    CHECK(again->audition(player, 8.0).ok());
    Composition later = main.score();
    later.findTrack(kBass)->notes[0].pitch = 30;
    CHECK(main.edit(later, "someone else").ok());
    const Counts c1 = counts(svc, store);
    const std::string kept = toJson(again->comp()).dump();
    CHECK(CODE(again->accept(main, "late"), "ws.service.stale"));
    CHECK(counts(svc, store) == c1);
    CHECK(toJson(again->comp()).dump() == kept);

    // A comp equal to the song: nothing to accept.
    auto same = TakeComp::start(svc, "main", {"take 1", "take 2"});
    CHECK(same.ok());
    CHECK(same->audition(player, 8.0).ok());
    CHECK(CODE(same->accept(main, "nothing"), "ws.comp.noop"));
    CHECK(counts(svc, store) == c1);
    return 0;
}

}  // namespace

MG_TEST_MAIN(take_comp_check) {
    if (int r = run()) return r;
    std::printf("take_comp_check: OK\n");
    return 0;
}
