// Qt-free shared presentation model and command dispatcher check (MG-392): links only mg_core; runs in every preset.
// Acceptance: all five workspaces read the same revision; no duplicated ownership.
// - workspace/level tables and parsers;
// - publish rules (null refused, same revision no-op, serial advances, listeners once);
// - randomized 2,000-step oracle over five workspace views: publishes of owner songs, partial reads, view-state
//   changes; after every full read round all five views equal the owner's revision, serial and song object (pointer
//   identity: the model holds a reference, never a copy); staleViews names exactly the views that did not read;
// - view-state changes never alter the song view;
// - dispatcher: refusal table (unknown, disabled, no_song, read_only, stale) x five sources calls no handler and gives
//   the same code for every source; one handler call per accepted dispatch; bounded log; duplicate/empty ids.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <set>
#include <string>
#include <type_traits>
#include <vector>

#include "midigenesis/core/score.h"
#include "midigenesis/shell/commands.h"
#include "midigenesis/shell/presentation.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

// No duplicated ownership, by type: the published song is a non-owning const pointer.
static_assert(std::is_same_v<decltype(SongView::song), const Composition*>);
static_assert(kWorkspaces.size() == 5);
static_assert(CommandDispatcher::kLogCapacity == 256);

namespace {

struct Lcg {
    std::uint64_t s;
    std::uint32_t next() {
        s = s * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<std::uint32_t>(s >> 33);
    }
    std::uint32_t below(std::uint32_t n) { return next() % n; }
};

int tables() {
    const char* ids[] = {"compose", "edit", "arrange", "analyze", "history"};
    const char* labels[] = {"Compose", "Edit", "Arrange", "Analyze", "History"};
    for (std::size_t i = 0; i < kWorkspaces.size(); ++i) {
        CHECK(workspaceId(kWorkspaces[i]) == ids[i]);
        CHECK(workspaceLabel(kWorkspaces[i]) == labels[i]);
        CHECK(parseWorkspace(ids[i]) == kWorkspaces[i]);
    }
    CHECK(!parseWorkspace("Compose"));
    CHECK(!parseWorkspace(""));
    CHECK(!parseWorkspace("mixer"));
    CHECK(levelId(Level::Simple) == "simple" && levelId(Level::Professional) == "professional");
    CHECK(levelLabel(Level::Simple) == "Simple" && levelLabel(Level::Professional) == "Professional");
    CHECK(parseLevel("simple") == Level::Simple && parseLevel("professional") == Level::Professional);
    CHECK(!parseLevel("pro") && !parseLevel(""));
    CHECK(commandSourceId(CommandSource::Menu) == "menu" && commandSourceId(CommandSource::Search) == "search");
    return 0;
}

int publishRules() {
    PresentationModel m;
    int notified = 0;
    m.subscribe([&](const SongView&) { ++notified; });
    Composition a, b;
    CHECK(m.current().serial == 0 && m.current().song == nullptr);
    auto st = m.publish("r1", nullptr);
    CHECK(!st && st.error().code == "shell.publish.no_song");
    CHECK(m.current().serial == 0 && notified == 0);
    CHECK(m.publish("r1", &a).ok());
    CHECK(m.current().serial == 1 && m.current().revision == "r1" && m.current().song == &a && notified == 1);
    CHECK(m.publish("r1", &a).ok());  // repaint-style republish: no-op
    CHECK(m.current().serial == 1 && notified == 1);
    CHECK(m.publish("r1", &a, true).ok());  // read-only flag changed
    CHECK(m.current().serial == 2 && m.current().readOnly && notified == 2);
    CHECK(m.publish("r2", &b).ok());
    CHECK(m.current().serial == 3 && m.current().song == &b && !m.current().readOnly && notified == 3);
    CHECK(!m.publish("r3", nullptr));
    CHECK(m.current().revision == "r2" && m.current().song == &b);
    // self-unsubscribing listener does not break the others
    std::size_t self = 0;
    int selfCalls = 0, other = 0;
    self = m.subscribe([&](const SongView&) { ++selfCalls; m.unsubscribe(self); });
    m.subscribe([&](const SongView&) { ++other; });
    CHECK(m.publish("r4", &a).ok());
    CHECK(m.publish("r5", &b).ok());
    CHECK(selfCalls == 1 && other == 2);
    return 0;
}

int fiveViewOracle() {
    Lcg rng{392};
    PresentationModel m;
    std::vector<PresentationModel::ViewId> ids;
    for (Workspace w : kWorkspaces) ids.push_back(m.attachView(w, std::string(workspaceId(w))));
    CHECK(m.views().size() == 5);
    CHECK(m.allViewsCurrent());  // nothing published, nothing read: serial 0 everywhere
    // Owner: a stable set of songs (as a document replacing its committed head) and a revision counter.
    std::vector<std::unique_ptr<Composition>> songs;
    for (int i = 0; i < 4; ++i) songs.push_back(std::make_unique<Composition>());
    const Composition* ownerSong = nullptr;
    std::string ownerRev;
    int rounds = 0, partial = 0;
    for (int step = 0; step < 2000; ++step) {
        const auto op = rng.below(10);
        if (op < 4) {
            ownerSong = songs[rng.below(4)].get();
            ownerRev = "w1-" + std::to_string(step) + "-h";
            CHECK(m.publish(ownerRev, ownerSong).ok());
            // after a changed publish every view is behind until it reads
            CHECK(m.staleViews().size() == 5);
            CHECK(!m.allViewsCurrent());
        } else if (op < 6 && ownerSong) {
            // partial read: a random subset reads; staleViews names exactly the others
            std::set<std::string> unread;
            for (std::size_t i = 0; i < ids.size(); ++i) {
                if (rng.below(2)) (void)m.read(ids[i]);
            }
            for (const auto& v : m.views())
                if (v.serial != m.current().serial) unread.insert(v.name);
            const auto stale = m.staleViews();
            CHECK(std::set<std::string>(stale.begin(), stale.end()) == unread);
            ++partial;
        } else if (op < 8) {
            const Workspace before = m.workspace();
            const std::string rev = m.current().revision;
            const auto serial = m.current().serial;
            const Workspace w = kWorkspaces[rng.below(5)];
            const bool changed = m.setWorkspace(w);
            CHECK(changed == (w != before));
            (void)m.setLevel(rng.below(2) ? Level::Simple : Level::Professional);
            CHECK(m.current().revision == rev && m.current().serial == serial);  // view state never touches music
        } else if (ownerSong) {
            // full read round: every workspace reads; all five equal the owner
            for (auto id : ids) {
                const SongView& v = m.read(id);
                CHECK(v.revision == ownerRev && v.song == ownerSong);
            }
            CHECK(m.allViewsCurrent());
            CHECK(m.staleViews().empty());
            for (const auto& v : m.views()) {
                CHECK(v.revision == ownerRev);
                CHECK(v.song == ownerSong);
                CHECK(v.serial == m.current().serial);
            }
            ++rounds;
        }
    }
    CHECK(rounds > 100 && partial > 100);
    // detach: a detached view is no longer reported
    m.detachView(ids[2]);
    CHECK(m.views().size() == 4);
    CHECK(m.publish("final", songs[0].get()).ok());
    for (const auto& n : m.staleViews()) CHECK(n != "arrange");
    std::printf("five-view oracle: 2000 steps, %d full read rounds, %d partial rounds\n", rounds, partial);
    return 0;
}

int viewState() {
    PresentationModel m;
    int calls = 0;
    Workspace lastW = Workspace::Compose;
    Level lastL = Level::Simple;
    m.subscribeViewState([&](Workspace w, Level l) { ++calls; lastW = w; lastL = l; });
    CHECK(m.workspace() == Workspace::Compose && m.level() == Level::Simple);
    CHECK(!m.setWorkspace(Workspace::Compose) && calls == 0);
    CHECK(m.setWorkspace(Workspace::Edit) && calls == 1 && lastW == Workspace::Edit);
    CHECK(!m.setWorkspace(Workspace::Edit) && calls == 1);
    CHECK(m.setLevel(Level::Professional) && calls == 2 && lastL == Level::Professional);
    CHECK(m.viewSerial() == 2);
    CHECK(m.current().serial == 0);
    return 0;
}

int dispatcher() {
    PresentationModel m;
    CommandDispatcher d(m);
    int handled = 0;
    bool enabled = true;
    CHECK(!d.add({"", "Empty"}, [](const CommandContext&) { return okStatus(); }));
    CHECK(d.add({"", "Empty"}, [](const CommandContext&) { return okStatus(); }).error().code == "shell.command.empty_id");
    CHECK(d.add({"x", "No handler"}, {}).error().code == "shell.command.no_handler");
    CHECK(d.add({"actionUndo", "Undo", true, true}, [&](const CommandContext&) { ++handled; return okStatus(); }, [&] { return enabled; }).ok());
    CHECK(d.add({"actionUndo", "Undo again"}, [](const CommandContext&) { return okStatus(); }).error().code == "shell.command.duplicate");
    CHECK(d.add({"actionAbout", "About"}, [&](const CommandContext& c) { ++handled; return c.source == CommandSource::Script ? Status::fail("x.handler", "h") : okStatus(); }).ok());
    CHECK(d.has("actionUndo") && !d.has("actionNope") && d.isEnabled("actionUndo") && !d.isEnabled("actionNope"));
    CHECK(d.specs().size() == 2 && d.specs()[0].id == "actionUndo");

    const CommandSource sources[] = {CommandSource::Menu, CommandSource::Shortcut, CommandSource::Button, CommandSource::Search, CommandSource::Script};
    Composition song;
    // no_song (nothing published)
    for (auto s : sources) CHECK(d.dispatch("actionUndo", s).error().code == "shell.command.no_song");
    CHECK(handled == 0);
    CHECK(m.publish("r1", &song).ok());
    for (auto s : sources) {
        CHECK(d.dispatch("actionNope", s).error().code == "shell.command.unknown");
        enabled = false;
        CHECK(d.dispatch("actionUndo", s).error().code == "shell.command.disabled");
        enabled = true;
        CHECK(d.dispatch("actionUndo", s, std::string("r0")).error().code == "shell.command.stale");
    }
    CHECK(handled == 0);
    CHECK(m.publish("r1", &song, true).ok());
    for (auto s : sources) CHECK(d.dispatch("actionUndo", s).error().code == "shell.command.read_only");
    CHECK(d.dispatch("actionAbout", CommandSource::Menu).ok());  // not song-changing: allowed while read-only
    CHECK(handled == 1);
    CHECK(m.publish("r2", &song, false).ok());
    for (auto s : sources) CHECK(d.dispatch("actionUndo", s, std::string("r2")).ok());
    CHECK(handled == 6);
    // refusal precedence: disabled wins over stale and read-only
    enabled = false;
    CHECK(m.publish("r3", &song, true).ok());
    CHECK(d.dispatch("actionUndo", CommandSource::Menu, std::string("r0")).error().code == "shell.command.disabled");
    enabled = true;
    CHECK(d.dispatch("actionUndo", CommandSource::Menu, std::string("r0")).error().code == "shell.command.read_only");
    // handler error recorded, not retried
    const int before = handled;
    auto e = d.dispatch("actionAbout", CommandSource::Script);
    CHECK(!e && e.error().code == "x.handler" && handled == before + 1);
    CHECK(d.log().back().code == "x.handler" && d.log().back().source == CommandSource::Script && d.log().back().revision == "r3");
    // log bounded to the newest 256 entries
    for (int i = 0; i < 400; ++i) (void)d.dispatch("actionAbout", CommandSource::Button);
    CHECK(d.log().size() == CommandDispatcher::kLogCapacity);
    CHECK(d.log().front().id == "actionAbout" && d.log().front().source == CommandSource::Button);
    return 0;
}

}  // namespace

MG_TEST_MAIN(shell_presentation_check) {
    if (tables()) return 1;
    if (publishRules()) return 1;
    if (fiveViewOracle()) return 1;
    if (viewState()) return 1;
    if (dispatcher()) return 1;
    std::printf("shell_presentation_check: OK\n");
    return 0;
}
