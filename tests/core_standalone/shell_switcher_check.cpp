// Qt-free workspace switcher check (MG-393): links only mg_core; runs in every preset.
// Acceptance: one interaction to switch; state/transport shared.
// - persisted form: every workspace and level round-trips through its setting text; unknown, empty or differently cased
//   values restore the default and report invalid (empty = first run, not invalid);
// - digits 1..5 map to Compose..History and back; action ids are actionWorkspace<Label>;
// - one interaction: from every workspace to every workspace, exactly one dispatch of the target's command changes the
//   workspace (25 pairs x 5 sources), with one view-state notification when it changed and none when it did not;
// - shared state: switching never changes the published revision, song reference, serial or read-only flag, and the
//   five workspace views stay current.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "midigenesis/core/score.h"
#include "midigenesis/shell/commands.h"
#include "midigenesis/shell/switcher.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

static_assert(kDefaultWorkspace == Workspace::Compose);
static_assert(kDefaultLevel == Level::Simple);
static_assert(kWorkspaceSettingKey == "shell/workspace");
static_assert(kLevelSettingKey == "shell/level");

MG_TEST_MAIN(shell_switcher_check) {
    for (Workspace w : kWorkspaces) {
        const auto r = restoreWorkspace(workspaceId(w));
        CHECK(r.workspace == w && !r.invalid);
        CHECK(workspaceForDigit(workspaceDigit(w)) == w);
        CHECK(workspaceActionId(w) == "actionWorkspace" + std::string(workspaceLabel(w)));
    }
    CHECK(workspaceDigit(Workspace::Compose) == 1 && workspaceDigit(Workspace::History) == 5);
    CHECK(!workspaceForDigit(0) && !workspaceForDigit(6) && !workspaceForDigit(-1));
    for (const char* bad : {"mixer", "Edit", "EDIT", " edit", "edit ", "5"}) {
        const auto r = restoreWorkspace(bad);
        CHECK(r.workspace == Workspace::Compose && r.invalid);
    }
    CHECK(!restoreWorkspace("").invalid && restoreWorkspace("").workspace == Workspace::Compose);
    CHECK(restoreLevel("professional").level == Level::Professional && !restoreLevel("professional").invalid);
    CHECK(restoreLevel("expert").level == Level::Simple && restoreLevel("expert").invalid);
    CHECK(!restoreLevel("").invalid);

    // one interaction per switch, through the dispatcher, from every workspace to every workspace and every source
    PresentationModel m;
    CommandDispatcher d(m);
    for (Workspace w : kWorkspaces)
        CHECK(d.add({workspaceActionId(w), std::string(workspaceLabel(w)) + " workspace"}, [&m, w](const CommandContext&) {
                   (void)m.setWorkspace(w);
                   return okStatus();
               }).ok());
    Composition song;
    CHECK(m.publish("w1-7-abc", &song).ok());
    std::vector<PresentationModel::ViewId> views;
    for (Workspace w : kWorkspaces) views.push_back(m.attachView(w, std::string(workspaceId(w))));
    for (auto v : views) (void)m.read(v);
    int notified = 0;
    m.subscribeViewState([&](Workspace, Level) { ++notified; });
    const CommandSource sources[] = {CommandSource::Menu, CommandSource::Shortcut, CommandSource::Button, CommandSource::Search, CommandSource::Script};
    int pairs = 0;
    for (auto src : sources)
        for (Workspace from : kWorkspaces)
            for (Workspace to : kWorkspaces) {
                CHECK(d.dispatch(workspaceActionId(from), src).ok());
                CHECK(m.workspace() == from);
                const int before = notified;
                const auto serial = m.current().serial;
                CHECK(d.dispatch(workspaceActionId(to), src).ok());  // exactly one interaction
                CHECK(m.workspace() == to);
                CHECK(notified - before == (from == to ? 0 : 1));
                CHECK(m.current().serial == serial && m.current().revision == "w1-7-abc" && m.current().song == &song);
                CHECK(!m.current().readOnly);
                CHECK(m.allViewsCurrent());
                ++pairs;
            }
    CHECK(pairs == 125);
    std::printf("shell_switcher_check: OK (%d switch pairs)\n", pairs);
    return 0;
}
