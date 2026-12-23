// Qt-free MG-2430 check (specs/2430-mg-2430-extends-mg-308-accessibility-research).
// wording: the announcement built from the song before and after an AI change holds all five parts (AI change applied
//   + role, what changed, author, version, "Undo reverts it"); three-name limit, bar and bars forms, song settings,
//   unknown version, mock label and the refused text; no prompt text reaches it.
// wording-planted: the MG-308 passed state announced only the approval count ("No changes wait for your approval.");
//   the same oracle must report the missing parts.
#include "mg_test_main.h"
#include <cstdio>
#include <string>
#include <vector>

#include "midigenesis/shell/ai_change_announcement.h"

using namespace mg;
using namespace mg::shell;

namespace {

int fail(const std::string& what) {
    std::fprintf(stderr, "ai_change_announcement_check: FAIL %s\n", what.c_str());
    return 1;
}
bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

// The parts an applied-change announcement must say (FR-002); empty when all are there.
std::string missingParts(const std::string& text, const std::string& role) {
    std::string missing;
    if (text.rfind("AI change applied", 0) != 0) missing += " start";
    if (!has(text, role)) missing += " role";
    if (!has(text, " bar") && !has(text, "song settings")) missing += " what";
    if (!has(text, ", by ")) missing += " author";
    if (!has(text, "version ")) missing += " version";
    if (!has(text, "Undo reverts it")) missing += " undo";
    return missing;
}

Composition song(int tracks) {
    Composition c;
    for (int t = 0; t < tracks; ++t) {
        Track tr;
        tr.id = StableId(t + 1);
        tr.name = "Track" + std::to_string(t + 1);
        for (int b = 0; b < 8; ++b) {
            Note n;
            n.id = StableId(100 * (t + 1) + b);
            n.start = Tick(b) * 1920;
            n.duration = 480;
            n.pitch = 48 + t;
            tr.notes.push_back(n);
        }
        c.tracks.push_back(tr);
    }
    return c;
}

int wording() {
    const Composition before = song(5);
    Composition after = before;
    after.tracks[1].name = "Bass";
    after.tracks[1].notes[4].pitch += 2;  // bar 5
    after.tracks[1].notes[7].pitch += 2;  // bar 8
    const AiChangeFacts f = aiChangeFacts(before, after, "bass", aiChangeAuthorLabel(true, "", "", false), 7);
    const std::string text = aiChangeAppliedText(f);
    const std::string want = "AI change applied: bass changed Bass, bars 5-8, by offline engines; version 7. Undo reverts it.";
    if (text != want) return fail("applied text '" + text + "', want '" + want + "'");
    if (const std::string m = missingParts(text, "bass"); !m.empty()) return fail("missing" + m);

    Composition one = before;
    one.tracks[0].notes[2].velocity = 40;  // bar 3 only
    if (const std::string t = aiChangeAppliedText(aiChangeFacts(before, one, "drums", "Claude claude-test", 3));
        t != "AI change applied: drums changed Track1, bar 3, by Claude claude-test; version 3. Undo reverts it.")
        return fail("one-bar text '" + t + "'");

    Composition many = before;
    for (Track& t : many.tracks) t.notes[0].pitch += 1;
    if (const std::string t = aiChangeAppliedText(aiChangeFacts(before, many, "arranger", "offline engines", 4));
        !has(t, "Track1, Track2, Track3 and 2 more, bar 1"))
        return fail("three-name limit '" + t + "'");
    Composition two = before;
    two.tracks[0].notes[0].pitch += 1;
    two.tracks[2].notes[0].pitch += 1;
    if (const std::string t = aiChangeAppliedText(aiChangeFacts(before, two, "arranger", "offline engines", 4));
        !has(t, "Track1 and Track3, bar 1"))
        return fail("two names '" + t + "'");

    Composition settings = before;
    settings.title = "Other";
    const std::string s = aiChangeAppliedText(aiChangeFacts(before, settings, "lead", "offline engines", 0));
    if (s != "AI change applied: lead changed song settings, by offline engines. Undo reverts it.")
        return fail("settings / unknown version '" + s + "'");

    Composition removed = before;
    removed.tracks.pop_back();
    if (const std::string t = aiChangeAppliedText(aiChangeFacts(before, removed, "arranger", "offline engines", 9));
        !has(t, "changed Track5, bars 1-8"))
        return fail("removed track '" + t + "'");

    if (const std::string m = aiChangeAuthorLabel(false, "Claude", "claude-test", true); m != "Claude claude-test (mock)")
        return fail("mock label '" + m + "'");
    if (const std::string m = aiChangeAuthorLabel(false, "LM Studio", "", false); m != "LM Studio unreported")
        return fail("unreported model '" + m + "'");
    if (const std::string r = aiChangeRefusedText("bass", "ws.service.stale", "the song changed since this session was prepared.");
        r != "AI change not applied: bass; ws.service.stale the song changed since this session was prepared.")
        return fail("refused text '" + r + "'");
    // Only the facts reach the text: a role and author label are the only free strings.
    if (has(text, "prompt") || has(text, "\\") || has(text, "sk-")) return fail("text holds more than the facts");
    std::printf("ai_change_announcement_check: OK wording (5 parts; 1, 2 and 5 tracks; bar and bars; song settings; "
                "unknown version; removed track; mock and unreported labels; refused text)\n");
    return 0;
}

int wordingPlanted() {
    // MG-308 / MG-537 passed state: an approval announced only the count of changes still waiting.
    const std::string passed = "No changes wait for your approval.";
    const std::string m = missingParts(passed, "bass");
    if (m.empty()) return fail("the planted count-only text was accepted as an AI change announcement");
    std::printf("ai_change_announcement_check: OK planted wording (passed state caught: missing%s)\n", m.c_str());
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(ai_change_announcement_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "wording") return wording();
    if (mode == "wording-planted") return wordingPlanted();
    std::fprintf(stderr, "usage: ai_change_announcement_check wording|wording-planted\n");
    return 2;
}
