// Qt-free recovery catalogue check (MG-1077 FR-001, FR-005, US3):
// - every knownRecoveryCodes() entry (7 brief codes of the Compose page, 5 production, 10 bundle including
//   bundle.injected with the bundle.io sentences, 1 of the guided export, 5 wizard codes) has a cause and an action, each one sentence ending
//   in ".", at most 160 characters, without '/' or '\' and without a code-like token (letters.letters);
// - brief codes focus the brief field, export codes the command;
// - unknown codes give the generic sentences (export prefixes and the rest);
// - facts are inserted (value, range, name) and a name with a path separator is reduced to its last component.
#include "mg_test_main.h"
#include <cctype>
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/shell/recovery.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;

namespace {
bool oneSentence(const std::string& s) {
    if (s.empty() || s.size() > 160 || s.back() != '.') return false;
    if (s.find('/') != std::string::npos || s.find('\\') != std::string::npos) return false;
    for (std::size_t i = 0; i + 1 < s.size(); ++i) {
        if (s[i] != '.') continue;
        if (s[i + 1] == ' ') return false;  // a second sentence
        if (i > 0 && std::isalpha(static_cast<unsigned char>(s[i - 1])) && std::isalpha(static_cast<unsigned char>(s[i + 1]))) return false;  // code-like
    }
    return true;
}
bool startsWith(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
}  // namespace

MG_TEST_MAIN(shell_recovery_check) {
    const auto& codes = knownRecoveryCodes();
    CHECK(codes.size() == 49);  // MG-3461: 18 network refusals added; MG-1358: net.relay_endpoint; MG-2334: net.unchecked_destination; MG-4876: bundle.other_files
    std::set<std::string> unique;
    int brief = 0, exportCodes = 0, wizard = 0, net = 0;
    for (auto c : codes) {
        const std::string code(c);
        CHECK(unique.insert(code).second);
        const RecoveryMessage m = recoveryMessage(code);
        if (!oneSentence(m.cause) || !oneSentence(m.action)) {
            std::fprintf(stderr, "bad sentence for %s: '%s' / '%s'\n", code.c_str(), m.cause.c_str(), m.action.c_str());
            return 1;
        }
        CHECK(!m.generic);
        CHECK(m.code == code);
        CHECK(recoveryText(m) == m.cause + " " + m.action);
        const bool isExport = startsWith(code, "production.") || startsWith(code, "bundle.") || startsWith(code, "export.");
        const bool isNet = startsWith(code, "net.");
        CHECK(m.focus == (isExport ? RecoveryFocus::Command : isNet ? RecoveryFocus::None : RecoveryFocus::BriefField));
        brief += startsWith(code, "shell.simple.");
        exportCodes += isExport;
        wizard += startsWith(code, "composer.");
        net += isNet;
    }
    CHECK(brief == 7 && exportCodes == 16 && wizard == 5 && net == 20);
    CHECK(recoveryText(recoveryMessage("bundle.injected")) == recoveryText(recoveryMessage("bundle.io")));
    CHECK(recoveryText(recoveryMessage("bundle.io")) == recoveryText(recoveryMessage("production.io")));
    // generic fallback
    const auto ge = recoveryMessage("production.zzz");
    CHECK(ge.generic && ge.cause == "The export did not finish." && ge.action == "Nothing was changed. Try again, or choose another folder.");
    CHECK(ge.focus == RecoveryFocus::Command);
    const auto gb = recoveryMessage("shell.simple.zzz");
    CHECK(gb.generic && gb.cause == "The action did not finish." && gb.action == "Nothing was changed. Check the brief and try again.");
    CHECK(gb.focus == RecoveryFocus::BriefField);
    CHECK(recoveryMessage("composer.brief.json").generic);
    // facts
    RecoveryFacts t;
    t.value = "250";
    t.range = "40-200";
    CHECK(recoveryMessage("shell.simple.tempo", t).cause == "The tempo 250 is outside the range 40-200 beats per minute.");
    CHECK(recoveryMessage("shell.simple.tempo").cause == "The tempo is outside the range 40-200 beats per minute.");
    RecoveryFacts n;
    n.name = "C:\\Users\\someone\\Music\\missing";
    CHECK(recoveryMessage("production.no_parent", n).cause == "The folder missing does not exist.");
    n.name = "/srv/out/my-song/";
    CHECK(recoveryMessage("production.exists", n).cause == "A folder named my-song is already there, so nothing was replaced.");
    n.name = "Lofi";
    CHECK(recoveryMessage("shell.simple.genre", n).cause == "The style Lofi is not one the studio knows.");
    // MG-1041: the folders of an interrupted export are in the message, and Cancel after a put-back says what was renamed
    RecoveryFacts kept;
    kept.name = "'song.previous-1a2b-123456789abc-1', 'song.previous-1a2b-123456789abd-2'";
    const auto interrupted = recoveryMessage("bundle.interrupted", kept);
    CHECK(interrupted.cause == "An earlier export left 'song.previous-1a2b-123456789abc-1', 'song.previous-1a2b-123456789abd-2' and only you can choose what to keep, so nothing was changed.");
    CHECK(interrupted.action == "In the chosen folder, rename the copy you want to keep to the song's name or move these folders away, then export again.");
    RecoveryFacts back;
    back.name = "song";
    back.putBack = true;
    CHECK(recoveryMessage("bundle.cancelled", back).cause == "The export was cancelled; the copy left by an earlier export was renamed back to song.");
    back.name.reset();
    CHECK(oneSentence(recoveryMessage("bundle.cancelled", back).cause));
    RecoveryFacts foreign;
    foreign.name = "song";
    foreign.notABundle = true;
    CHECK(recoveryMessage("bundle.exists", foreign).cause == "A file or folder named song is already there and is not a song bundle, so it was not changed.");
    CHECK(recoveryMessage("bundle.exists", foreign).action == "Choose another folder, or change the song's title.");
    CHECK(displayName("plain") == "plain" && displayName("a/b\\c") == "c");
    // MG-3461: the refused redirect explains itself; network texts are fixed (facts never change them).
    const auto redirect = recoveryMessage("net.redirect");
    CHECK(redirect.cause == "The model address tried to send the request to another address, and the request did not follow it.");
    CHECK(redirect.action == "Check the endpoint address in the AI settings, then try again.");
    RecoveryFacts noisy;
    noisy.name = "https://example.invalid/v1";
    noisy.value = "sk-ant-secret";
    for (auto c : codes)
        if (startsWith(std::string(c), "net.")) CHECK(recoveryText(recoveryMessage(c, noisy)) == recoveryText(recoveryMessage(c)));
    CHECK(recoveryMessage("net.zzz").generic);
    std::printf("shell_recovery_check: OK (%zu codes)\n", codes.size());
    return 0;
}
