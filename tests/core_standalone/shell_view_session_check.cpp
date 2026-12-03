// Qt-free session view restore check (MG-404): links only mg_core; runs in every preset.
// Acceptance: reopen restores preferences without altering music revision.
// - view session text: fixed example, round trip of 200 random views, 12 kinds of damaged text refused, size limit;
// - reconcile drops missing tracks and the missing active track, never adds tracks;
// - the workspace service stores view preferences per branch scope: set/get, overwrite, other scope independent,
//   limits refused (scope, key, value), read-only refused; across 50 save cycles the branch heads, the revision count
//   (max sequence), the event count and the score are unchanged.
#include "mg_test_main.h"
#include <cstdio>
#include <random>
#include <string>

#include "midigenesis/shell/view_session.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

static_assert(kViewSessionVersion == 1);
static_assert(kViewSessionMaxBytes == 4096);

MG_TEST_MAIN(shell_view_session_check) {
    // ---- text ----
    ViewSession ex;
    ex.workspace = Workspace::Edit;
    ex.level = Level::Professional;
    ex.zoomNum = 1;
    ex.zoomDen = 8;
    ex.rowHeight = 10;
    ex.scrollX = 3840;
    ex.scrollY = 400;
    ex.inspectorVisible = true;
    ex.hiddenTracks = {7, 3};
    ex.activeTrack = 5;
    const auto exText = encodeViewSession(ex);
    if (!exText.ok()) std::fprintf(stderr, "encode: %s %s\n", exText.error().code.c_str(), exText.error().message.c_str());
    CHECK(exText.ok());
    const auto exBack = decodeViewSession(exText.value());
    CHECK(exBack.ok());
    ViewSession sorted = ex;
    sorted.hiddenTracks = {3, 7};
    CHECK(exBack.value() == sorted);
    CHECK(exText.value().find("\"workspace\":\"edit\"") != std::string::npos);
    std::mt19937 rng(404);
    for (int i = 0; i < 200; ++i) {
        ViewSession v;
        v.workspace = kWorkspaces[rng() % kWorkspaces.size()];
        v.level = rng() % 2 ? Level::Simple : Level::Professional;
        v.zoomNum = 1;
        v.zoomDen = std::int64_t(1) << (rng() % 6);
        v.rowHeight = 4 + int(rng() % 20);
        v.scrollX = std::int64_t(rng() % 100000);
        v.scrollY = std::int64_t(rng() % (128u * unsigned(v.rowHeight)));  // within the rows of the roll
        v.inspectorVisible = rng() % 2;
        for (int k = int(rng() % 12); k > 0; --k) v.hiddenTracks.push_back(1 + StableId(rng() % 200));
        v.activeTrack = rng() % 3 ? 1 + StableId(rng() % 200) : 0;
        const auto t = encodeViewSession(v);
        CHECK(t.ok());
        const auto back = decodeViewSession(t.value());
        CHECK(back.ok());
        const auto again = encodeViewSession(back.value());
        CHECK(again.ok() && again.value() == t.value());
        CHECK(back->workspace == v.workspace && back->level == v.level && back->activeTrack == v.activeTrack);
    }
    const std::string good = exText.value();
    auto with = [&](const std::string& from, const std::string& to) {
        std::string s = good;
        const auto p = s.find(from);
        if (p != std::string::npos) s.replace(p, from.size(), to);
        return s;
    };
    int refused = 0;
    for (const std::string& bad :
         {std::string(), std::string("not json"), std::string("[]"), with("\"v\":1", "\"v\":2"), with("\"v\":1", "\"v\":\"1\""),
          with("\"workspace\":\"edit\"", "\"workspace\":\"studio\""), with("\"level\":\"professional\"", "\"level\":7"),
          with("\"zoomDen\":8", "\"zoomDen\":0"), with("\"rowHeight\":10", "\"rowHeight\":-3"), with("\"hidden\":[3,7]", "\"hidden\":[0]"),
          with("\"hidden\":[3,7]", "\"hidden\":\"3,7\""), with("\"inspector\":true", "\"inspector\":1"),
          std::string(5000, ' ')}) {
        CHECK(!decodeViewSession(bad).ok());
        ++refused;
    }
    CHECK(refused >= 12);
    ViewSession huge = ex;
    for (StableId id = 1; id <= 300; ++id) huge.hiddenTracks.push_back(id);
    CHECK(!encodeViewSession(huge).ok());
    // ---- reconcile ----
    ViewSession r = sorted;
    CHECK(reconcileViewSession(r, {3, 5, 9}) == 1);  // 7 dropped
    CHECK(r.hiddenTracks == std::vector<StableId>{3} && r.activeTrack == 5);
    CHECK(reconcileViewSession(r, {9}) == 2);  // 3 and the active 5 dropped
    CHECK(r.hiddenTracks.empty() && r.activeTrack == 0);
    ViewSession all = sorted;  // hiding every remaining track would show nothing: the hidden list is dropped
    all.activeTrack = 0;
    CHECK(reconcileViewSession(all, {3, 7}) == 2);
    CHECK(all.hiddenTracks.empty());
    // ---- workspace service ----
    ws::MemoryWorkspaceStore store;
    auto svc = ws::WorkspaceService::create(store, "View song");
    CHECK(svc.ok());
    auto& s = svc.value();
    auto branches = s.branches();
    CHECK(branches.ok() && !branches->empty());
    const std::string mainScope = viewScopeForBranch(branches->front().id.str());
    CHECK(mainScope.rfind("branch:", 0) == 0 && mainScope.size() <= 64);
    const auto headBefore = s.snapshot(branches->front().id.str());
    CHECK(headBefore.ok());
    std::uint64_t seqBefore = 0;
    std::size_t eventsBefore = 0;
    {
        auto rd = store.read();
        CHECK(rd.ok());
        const auto seq = rd.value()->maxSequence();
        const auto evs = rd.value()->events(1000);
        CHECK(seq.ok() && evs.ok());
        seqBefore = seq.value();
        eventsBefore = evs.value().size();
    }
    CHECK(!s.viewPreference(mainScope, std::string(kViewSessionKey)).value().has_value());
    for (int i = 0; i < 50; ++i) {
        ViewSession v = ex;
        v.scrollX = i * 100;
        CHECK(s.setViewPreference(mainScope, std::string(kViewSessionKey), encodeViewSession(v).value()).ok());
    }
    const auto stored = s.viewPreference(mainScope, std::string(kViewSessionKey));
    CHECK(stored.ok() && stored->has_value());
    CHECK(decodeViewSession(stored.value().value()).value().scrollX == 4900);
    CHECK(!s.viewPreference("branch:other", std::string(kViewSessionKey)).value().has_value());  // per branch
    CHECK(s.setViewPreference("branch:other", std::string(kViewSessionKey), good).ok());
    CHECK(s.viewPreference("branch:other", std::string(kViewSessionKey)).value().value() == good);
    CHECK(decodeViewSession(s.viewPreference(mainScope, std::string(kViewSessionKey)).value().value()).value().scrollX == 4900);
    CHECK(!s.setViewPreference("", "k", "v").ok());
    CHECK(!s.setViewPreference(std::string(65, 's'), "k", "v").ok());
    CHECK(!s.setViewPreference("scope", std::string(129, 'k'), "v").ok());
    CHECK(!s.setViewPreference("scope", "k", std::string(4097, 'v')).ok());
    // Music untouched: head revision, max sequence, events.
    const auto headAfter = s.snapshot(branches->front().id.str());
    CHECK(headAfter.ok() && headAfter->token.str() == headBefore->token.str());
    {
        auto rd = store.read();
        CHECK(rd.ok());
        const auto seq = rd.value()->maxSequence();
        const auto evs = rd.value()->events(1000);
        CHECK(seq.ok() && evs.ok());
        CHECK(seq.value() == seqBefore);
        CHECK(evs.value().size() == eventsBefore);
    }
    store.setReadOnly(true);
    const auto ro = s.setViewPreference(mainScope, std::string(kViewSessionKey), good);
    CHECK(!ro.ok() && ro.error().code == "ws.service.read_only");
    CHECK(s.viewPreference(mainScope, std::string(kViewSessionKey)).ok());  // reading still works
    std::printf("shell_view_session_check: OK (200 views, %d damaged texts refused, 50 saves without a revision)\n", refused);
    return 0;
}
