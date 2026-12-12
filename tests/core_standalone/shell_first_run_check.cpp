// Qt-free first-run accessibility check (MG-539): links only mg_core; runs in every preset.
// Acceptance: keyboard-only create, generate offline and save journey; listening is never required.
// - next-action table with alternatives: Created offers Open in Edit next to Listen; when playback is not available
//   Open in Edit becomes primary and Listen stays as "Try listening again"; Listened has no alternative;
// - playbackUnavailable() acts only in Created and is cleared by the next start; its status text says so without a
//   percentage or time estimate and names the non-audio ways forward;
// - keyboard guide: describe, create, export (MG-1074), save, help steps with the given keys; an unbound key gives the menu path text;
//   the guide text names every bound key and never an empty key;
// - first run: an empty stored workspace choice only.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/shell/simple.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

namespace {
bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }
bool noInventedProgress(const std::string& s) { return !has(s, "%") && !has(s, "remaining") && !has(s, "ETA"); }

FirstSongFlow created() {
    FirstSongFlow f;
    f.setBrief(true, false);
    (void)f.start(7);
    f.finished(7, "done");
    return f;
}

int alternatives() {
    FirstSongFlow f;
    CHECK(f.next().altId.empty());  // Empty
    f.setBrief(true, false);
    CHECK(f.next().id == "create" && f.next().altId.empty());
    CHECK(f.start(3));
    CHECK(f.next().id == "cancel" && f.next().altId.empty());
    f.finished(3, "done");
    CHECK(f.state() == FlowState::Created);
    CHECK(f.next().id == "listen" && f.next().label == "Listen");
    CHECK(f.next().altId == "edit" && f.next().altLabel == "Open in Edit");
    CHECK(has(f.statusText(), "save"));  // saving is named as a way forward without listening
    f.listened();
    CHECK(f.next().id == "edit" && f.next().altId.empty());
    FirstSongFlow g;
    g.setBrief(true, false);
    (void)g.start(4);
    g.finished(4, "failed", "engine refused");
    CHECK(g.next().id == "retry" && g.next().altId.empty());
    return 0;
}

int playback() {
    FirstSongFlow f;
    f.setBrief(true, false);
    f.playbackUnavailable();  // ignored outside Created
    CHECK(!f.playbackIsUnavailable());
    (void)f.start(1);
    f.playbackUnavailable();
    CHECK(!f.playbackIsUnavailable() && f.state() == FlowState::Creating);
    f.finished(1, "done");
    f.playbackUnavailable("nothing to play: no unmuted track has notes");
    CHECK(f.playbackIsUnavailable());
    CHECK(f.state() == FlowState::Created);  // listening is not required to continue
    CHECK(f.next().id == "edit" && f.next().label == "Open in Edit");
    CHECK(f.next().altId == "listen" && f.next().altLabel == "Try listening again");
    const std::string s = f.statusText();
    CHECK(has(s, "did not start") && has(s, "no unmuted track") && has(s, "Edit") && has(s, "save") && noInventedProgress(s));
    f.listened();  // a later successful retry
    CHECK(f.state() == FlowState::Listened && !f.playbackIsUnavailable());
    FirstSongFlow g = created();
    g.playbackUnavailable();
    g.setBrief(true, true);
    CHECK(g.start(2));  // a new song clears the flag
    CHECK(!g.playbackIsUnavailable());
    return 0;
}

int guide() {
    const auto steps = keyboardGuide("Ctrl+Enter", "Ctrl+S", "F1");
    CHECK(steps.size() == 5);  // MG-1074: the export step follows create
    CHECK(steps[0].id == "describe" && steps[0].key.empty());
    CHECK(steps[1].id == "create" && steps[1].key == "Ctrl+Enter");
    CHECK(steps[2].id == "export" && steps[2].key.empty());
    CHECK(steps[3].id == "save" && steps[3].key == "Ctrl+S");
    CHECK(steps[4].id == "help" && steps[4].key == "F1");
    const std::string t = guideText(steps);
    CHECK(has(t, "Ctrl+Enter") && has(t, "Ctrl+S") && has(t, "F1"));
    CHECK(!has(t, "()") && !has(t, "press ."));
    const auto unbound = keyboardGuide("Ctrl+Enter", "", "");
    CHECK(unbound[3].key.empty() && has(unbound[3].text, "File > Save"));
    CHECK(unbound[4].key.empty() && has(unbound[4].text, "Help"));
    const std::string u = guideText(unbound);
    CHECK(has(u, "File > Save") && !has(u, "press ."));
    return 0;
}

int firstRun() {
    CHECK(isFirstRun(""));
    CHECK(!isFirstRun("compose"));
    CHECK(!isFirstRun("edit"));
    CHECK(!isFirstRun("bogus"));  // a stored (even unrecognised) choice is not a first run
    return 0;
}
}  // namespace

MG_TEST_MAIN(shell_first_run_check) {
    if (int r = alternatives()) return r;
    if (int r = playback()) return r;
    if (int r = guide()) return r;
    if (int r = firstRun()) return r;
    std::printf("shell_first_run_check: OK\n");
    return 0;
}
