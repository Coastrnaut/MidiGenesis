// MG-2483 (R8-210, extends MG-393): a damaged saved workspace or level while no song is open yet. Qt-free; links only mg_core.
// - five damaged kinds (unknown name, wrong case, a number, 300 characters, a control character) in the workspace, the level or
//   both: Compose and Simple come back, only the damaged value is flagged, and selecting the restored workspace is accepted;
// - with nothing published every workspace command is accepted from every source, and a command that needs a song is still
//   refused with shell.command.no_song (its handler never runs);
// - opening the song afterwards keeps the selected workspace, and no later workspace switch changes the published song view.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/core/score.h"
#include "midigenesis/shell/commands.h"
#include "midigenesis/shell/switcher.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

MG_TEST_MAIN(shell_switcher_pending_check) {
    PresentationModel m;
    CommandDispatcher d(m);
    for (Workspace w : kWorkspaces)
        CHECK(d.add({workspaceActionId(w), std::string(workspaceLabel(w)) + " workspace", false, false}, [&m, w](const CommandContext&) {
                   (void)m.setWorkspace(w);
                   return okStatus();
               }).ok());
    int undone = 0;
    CHECK(d.add({"actionUndo", "Undo", true, true}, [&undone](const CommandContext&) {
               ++undone;
               return okStatus();
           }).ok());

    // FR-001: damaged values, nothing published.
    const std::string damaged[] = {"mixer", "Arrange", "3", std::string(300, 'a'), "arrange\n"};
    int restores = 0;
    for (const std::string& bad : damaged)
        for (int part = 0; part < 3; ++part) {  // 0 workspace only, 1 level only, 2 both
            const std::string savedWorkspace = part == 1 ? std::string("arrange") : bad;
            const std::string savedLevel = part == 0 ? std::string("professional") : bad;
            const RestoredWorkspace rw = restoreWorkspace(savedWorkspace);
            const RestoredLevel rl = restoreLevel(savedLevel);
            CHECK(rw.invalid == (part != 1));
            CHECK(rl.invalid == (part != 0));
            CHECK(rw.workspace == (part == 1 ? Workspace::Arrange : kDefaultWorkspace));
            CHECK(rl.level == (part == 0 ? Level::Professional : kDefaultLevel));
            (void)m.setLevel(rl.level);
            CHECK(d.dispatch(workspaceActionId(rw.workspace), CommandSource::Script).ok());
            CHECK(m.workspace() == rw.workspace && m.level() == rl.level);
            CHECK(m.current().serial == 0 && m.current().song == nullptr);
            ++restores;
        }
    CHECK(restores == 15);
    CHECK(!restoreWorkspace("").invalid && restoreWorkspace("").workspace == kDefaultWorkspace);  // a first run, not damage
    CHECK(!restoreLevel("").invalid && restoreLevel("").level == kDefaultLevel);

    // FR-002: every source, nothing published.
    const CommandSource sources[] = {CommandSource::Menu, CommandSource::Shortcut, CommandSource::Button, CommandSource::Search, CommandSource::Script};
    for (auto src : sources) {
        for (Workspace w : kWorkspaces) {
            const Workspace other = w == Workspace::Compose ? Workspace::History : Workspace::Compose;
            CHECK(d.dispatch(workspaceActionId(other), src).ok());
            CHECK(d.dispatch(workspaceActionId(w), src).ok());
            CHECK(m.workspace() == w);
        }
        const auto refused = d.dispatch("actionUndo", src);
        CHECK(!refused.ok() && refused.error().code == "shell.command.no_song");
        CHECK(undone == 0);
    }

    // FR-003, FR-004: the song opens after the restore; the workspace stays, and switching never changes the song view.
    CHECK(d.dispatch(workspaceActionId(Workspace::Analyze), CommandSource::Menu).ok());
    Composition song;
    CHECK(m.publish("w1-7-abc", &song).ok());
    CHECK(m.workspace() == Workspace::Analyze);
    const auto view = m.attachView(Workspace::Analyze, "analyze");
    const SongView seen = m.read(view);
    CHECK(seen.revision == "w1-7-abc" && seen.serial != 0 && !seen.readOnly && seen.song == &song);
    for (auto src : sources)
        for (Workspace w : kWorkspaces) {
            CHECK(d.dispatch(workspaceActionId(w), src).ok());  // one dispatch
            CHECK(m.workspace() == w);
            CHECK(m.current().revision == "w1-7-abc" && m.current().serial == seen.serial && m.current().song == &song && !m.current().readOnly);
        }
    CHECK(song.tracks.empty() && song.metadata.empty());  // nothing about the restore went into the song
    std::printf("shell_switcher_pending_check: OK (%d restores)\n", restores);
    return 0;
}
