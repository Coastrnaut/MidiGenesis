// Qt-free start screen check (MG-586): links only mg_core; runs in every preset including core-only.
// - show table: the screen appears on launch only with no song open, no "don't show again" and no smoke run;
// - preference text: exact "true" only; - recent songs: newest first, case/separator-insensitive dedupe, cap 8, codec
//   round trip, damaged lines dropped, names from '\' and '/' paths;
// - the three choices in order, AI first and recommended, distinct mnemonics, non-empty descriptions;
// - connection state words per online-offer mode (no percentage; "Connected" only when connected; mocks said in words);
// - action journey counting for the "composing state in at most 3 actions" acceptance.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/shell/start_screen.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

using namespace mg::shell;
using mg::ai::OfferMode;

namespace {
bool has(const std::string& s, const char* p) { return s.find(p) != std::string::npos; }

int showTable() {
    int shown = 0;
    for (int bits = 0; bits < 8; ++bits) {
        const StartScreenContext c{(bits & 1) != 0, (bits & 2) != 0, (bits & 4) != 0};
        const bool want = !c.songOpen && !c.dontShowAgain && !c.smoke;
        CHECK(shouldShowStartScreen(c) == want);
        shown += want ? 1 : 0;
    }
    CHECK(shown == 1);
    CHECK(parseDontShow("true"));
    for (const char* v : {"", "false", "True", "TRUE", "1", "yes", " true", "true "}) CHECK(!parseDontShow(v));
    CHECK(dontShowText(true) == "true" && dontShowText(false) == "false");
    CHECK(parseDontShow(dontShowText(true)) && !parseDontShow(dontShowText(false)));
    static_assert(kStartDontShowKey == "ui/startScreen/dontShowAgain");
    static_assert(kStartRecentKey == "ui/startScreen/recent");
    static_assert(kMaxRecentSongs == 8 && kMaxActionsToCompose == 3);
    return 0;
}

int recent() {
    CHECK(recentName("C:\\Music\\Songs\\Night Drive") == "Night Drive");
    CHECK(recentName("C:\\Music\\Songs\\Night Drive\\") == "Night Drive");
    CHECK(recentName("D:/work/demo.mgproj") == "demo.mgproj");
    CHECK(recentName("plain") == "plain");
    RecentSongs r;
    for (int i = 0; i < 12; ++i) CHECK(r.add("C:\\songs\\s" + std::to_string(i)));
    CHECK(r.entries().size() == kMaxRecentSongs);
    CHECK(r.entries().front().location == "C:\\songs\\s11");  // newest first
    CHECK(r.entries().back().location == "C:\\songs\\s4");
    CHECK(r.add("c:/SONGS/s6"));  // same location, other case and separator: moved to the front, not duplicated
    CHECK(r.entries().size() == kMaxRecentSongs && r.entries().front().location == "c:/SONGS/s6");
    int count6 = 0;
    for (const auto& e : r.entries()) count6 += (e.name == "s6") ? 1 : 0;
    CHECK(count6 == 1);
    CHECK(!r.add(""));
    CHECK(!r.add("bad\x01path"));
    CHECK(!r.add(std::string(kMaxRecentLocationChars + 1, 'a')));
    // Codec round trip.
    const RecentSongs back = RecentSongs::decode(r.encode());
    CHECK(back.entries().size() == r.entries().size());
    for (std::size_t i = 0; i < back.entries().size(); ++i) {
        CHECK(back.entries()[i].location == r.entries()[i].location);
        CHECK(back.entries()[i].name == r.entries()[i].name);
    }
    // Damaged text: blanks, control characters, over-long lines and duplicates dropped; CRLF accepted.
    const std::string damaged = "\r\nC:\\a\\one\r\n\n   \nC:\\a\\b\x02x\n" + std::string(2000, 'z') + "\nc:/A/ONE\nD:\\two\n";
    const RecentSongs d = RecentSongs::decode(damaged);
    CHECK(d.entries().size() == 2);
    CHECK(d.entries()[0].location == "C:\\a\\one" && d.entries()[1].location == "D:\\two");
    std::string many;
    for (int i = 0; i < 20; ++i) many += "E:\\x" + std::to_string(i) + "\n";
    CHECK(RecentSongs::decode(many).entries().size() == kMaxRecentSongs);
    CHECK(RecentSongs::decode("").entries().empty());
    return 0;
}

int items() {
    const auto it = startItems();
    CHECK(it.size() == 3);
    CHECK(it[0].id == "compose_ai" && it[0].recommended && has(it[0].label, "Compose with AI") && has(it[0].label, "recommended"));
    CHECK(it[1].id == "compose_offline" && !it[1].recommended && it[1].label == "Compose offline");
    CHECK(it[2].id == "open_recent" && !it[2].recommended && it[2].label == "Open recent");
    CHECK(it[0].mnemonic == 'A' && it[1].mnemonic == 'O' && it[2].mnemonic == 'R');
    for (const auto& i : it) CHECK(!i.description.empty());
    CHECK(has(it[0].description, "connect"));  // says it starts a connection, not that it composes by itself
    return 0;
}

int stateWords() {
    const std::string offered = connectionStateText(OfferMode::Offered, "", false, "");
    CHECK(has(offered, "Not connected") && has(offered, "Nothing is contacted"));
    const std::string accepted = connectionStateText(OfferMode::Accepted, "claude@api.anthropic.com", false, "");
    CHECK(has(accepted, "Connecting") && has(accepted, "claude@api.anthropic.com") && !has(accepted, "Connected"));
    const std::string connected = connectionStateText(OfferMode::Connected, "claude@api.anthropic.com", false, "");
    CHECK(has(connected, "Connected to claude@api.anthropic.com") && !has(connected, "mock"));
    CHECK(has(connectionStateText(OfferMode::Connected, "mock", true, ""), "(mock)"));
    const std::string offline = connectionStateText(OfferMode::Offline, "", false, "");
    CHECK(has(offline, "Composing offline") && !has(offline, "Connected"));
    const std::string fb = connectionStateText(OfferMode::Fallback, "x", false, "The AI provider could not be reached.");
    CHECK(has(fb, "Offline") && has(fb, "could not be reached") && !has(fb, "Connected"));
    for (const auto& s : {offered, accepted, connected, offline, fb}) CHECK(!has(s, "%"));
    return 0;
}

int journey() {
    ActionJourney j;
    CHECK(j.actionsToComposing() == -1);
    j.act("Enter");
    j.act("confirm");
    j.reachedComposing();
    j.act("type");  // later actions do not move the mark
    j.reachedComposing();
    CHECK(j.actionsToComposing() == 2);
    CHECK(j.actions().size() == 3);
    CHECK(has(j.summary(), "2 actions") && has(j.summary(), "Enter") && has(j.summary(), "confirm"));
    ActionJourney none;
    CHECK(has(none.summary(), "not reached"));
    ActionJourney zero;
    zero.reachedComposing();
    CHECK(zero.actionsToComposing() == 0);
    return 0;
}
}  // namespace

MG_TEST_MAIN(shell_start_screen_check) {
    struct Part { const char* name; int (*fn)(); };
    const Part parts[] = {{"show", showTable}, {"recent", recent}, {"items", items}, {"state", stateWords}, {"journey", journey}};
    int failed = 0;
    for (const auto& p : parts) {
        const int rc = p.fn();
        std::printf("[%s] %s\n", rc ? "FAIL" : "ok", p.name);
        failed += rc;
    }
    if (failed) {
        std::printf("shell_start_screen_check: FAILED (%d parts)\n", failed);
        return 1;
    }
    std::printf("shell_start_screen_check: OK (5 parts)\n");
    return 0;
}
