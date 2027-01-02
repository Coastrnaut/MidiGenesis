// MG-2435 (R8-162 AC-3, extends MG-322; the dispatcher is MG-392): one fixed refusal order of the studio command dispatcher:
// unknown, disabled, no_song, read_only, stale. For every pair of reasons and for all five, from each command source, the
// refusal is the earlier one and no handler runs. Qt-free; links only mg_core.
// "no_song" and "read_only" cannot both hold in the presentation model: only a published song can be read-only. That pair
// is asked with nothing published, where no_song must be the answer.
#include "mg_test_main.h"
#include <cstdio>
#include <optional>
#include <string>

#include "midigenesis/core/score.h"
#include "midigenesis/shell/commands.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg;
using namespace mg::shell;

namespace {
enum Reason { Unknown, Disabled, NoSong, ReadOnly, Stale, ReasonCount };
const char* const kCodes[ReasonCount] = {"shell.command.unknown", "shell.command.disabled", "shell.command.no_song",
                                         "shell.command.read_only", "shell.command.stale"};

// Asks a song-changing command in a state where exactly the reasons in `holds` are present.
int ask(const bool (&holds)[ReasonCount], CommandSource source, std::string& code, int& handled) {
    PresentationModel model;
    CommandDispatcher dispatcher(model);
    const bool enabled = !holds[Disabled];
    CHECK(dispatcher.add({"actionUndo", "Undo", true, true},
                         [&handled](const CommandContext&) {
                             ++handled;
                             return okStatus();
                         },
                         [enabled] { return enabled; })
              .ok());
    Composition song;
    if (!holds[NoSong]) CHECK(model.publish("r2", &song, holds[ReadOnly]).ok());
    std::optional<std::string> seen;
    if (holds[Stale]) seen = "r1";
    const auto st = dispatcher.dispatch(holds[Unknown] ? "actionNope" : "actionUndo", source, seen);
    code = st.ok() ? std::string() : st.error().code;
    CHECK(dispatcher.log().size() == 1 && dispatcher.log().back().code == code && dispatcher.log().back().source == source);
    return 0;
}
}  // namespace

MG_TEST_MAIN(shell_refusal_order_check) {
    int handled = 0, pairs = 0;
    std::string code;
    for (auto source : {CommandSource::Menu, CommandSource::Shortcut, CommandSource::Button, CommandSource::Search, CommandSource::Script}) {
        for (int first = 0; first < ReasonCount; ++first) {
            bool one[ReasonCount] = {};
            one[first] = true;
            CHECK(ask(one, source, code, handled) == 0);
            CHECK(code == kCodes[first]);  // each reason alone really refuses
            for (int second = first + 1; second < ReasonCount; ++second) {
                bool two[ReasonCount] = {};
                two[first] = two[second] = true;
                CHECK(ask(two, source, code, handled) == 0);
                if (code != kCodes[first]) std::fprintf(stderr, "%s with %s: '%s'\n", kCodes[first], kCodes[second], code.c_str());
                CHECK(code == kCodes[first]);
                ++pairs;
            }
        }
        const bool all[ReasonCount] = {true, true, true, true, true};
        CHECK(ask(all, source, code, handled) == 0);
        CHECK(code == kCodes[Unknown]);
        CHECK(handled == 0);
        const bool none[ReasonCount] = {};
        CHECK(ask(none, source, code, handled) == 0);
        CHECK(code.empty() && handled == 1);  // without a reason the command runs, so the zero above means something
        handled = 0;
    }
    CHECK(pairs == 50);
    std::printf("shell_refusal_order_check: OK (%d pairs)\n", pairs);
    return 0;
}
