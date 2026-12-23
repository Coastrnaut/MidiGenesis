// MG-2356 (extends MG-179) Qt-free check, backlog.mg2356.ac01..ac03: the privacy notice (MG-591) is tied to the current
// inputs (ac01, staleness by line id), states the creator-rights condition for imported material (ac02, MG-3449) and names
// every part of the musical summary actually sent (ac03, MG-2480 rows over minimalScoreContext). Each mode rejects one
// planted fault. Synthetic songs and policies only: no provider, no key, no network, nothing written.
#include "mg_test_main.h"
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/ai/context_scope.h"
#include "midigenesis/ai/privacy.h"
#include "midigenesis/ai/privacy_summary.h"

namespace {
using namespace mg;
using namespace mg::ai;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}
bool contains(const std::vector<std::string>& v, const std::string& x) {
    for (const auto& s : v)
        if (s == x) return true;
    return false;
}
std::string join(const std::vector<std::string>& v) {
    std::string out;
    for (const auto& s : v) out += (out.empty() ? "" : ",") + s;
    return out;
}
const PrivacyStatement* line(const PrivacySummary& s, const std::string& id) {
    for (const auto& st : s.statements)
        if (st.id == id) return &st;
    return nullptr;
}

PrivacySummaryInput claudeInput() {
    PrivacySummaryInput in;
    in.provider = ProviderKind::Claude;
    in.remote = true;
    in.destination = "api.anthropic.com";
    in.model = "test-model";
    return in;
}

Composition song(bool withChords, bool withSections) {
    Composition c;
    c.title = "Planted Title 2356";
    if (withSections)
        for (int i = 0; i < 2; ++i) {
            Section s;
            s.label = i == 0 ? "verse" : "chorus";
            s.type = s.label;
            s.startBar = i * 4;
            s.bars = 4;
            c.sections.push_back(s);
        }
    if (withChords)
        for (int bar = 0; bar < 8; ++bar) {
            ChordEvent ch;
            ch.start = bar * 1920;
            ch.duration = 1920;
            ch.symbol = bar % 2 ? "F" : "C";
            ch.roman = bar % 2 ? "IV" : "I";
            c.chords.push_back(ch);
        }
    for (int k = 0; k < 2; ++k) {
        Track t;
        t.id = c.allocateId();
        t.name = k == 0 ? "Low" : "Keys";
        t.role = k == 0 ? TrackRole::Bass : TrackRole::Piano;
        for (int beat = 0; beat < 16; ++beat) {
            Note n;
            n.id = c.allocateId();
            n.start = beat * 480;
            n.duration = 400;
            n.pitch = (k == 0 ? 36 : 60) + beat % 5;
            t.notes.push_back(n);
        }
        c.tracks.push_back(t);
    }
    return c;
}

// US1: each input changed alone makes the old notice stale with the matching line.
void ac01() {
    const PrivacySummaryInput base = claudeInput();
    const PrivacySummary shown = describeWhatIsSent(base);
    check(noticeStaleIds(shown, base).empty(), "unchanged inputs: current");
    {
        PrivacySummary reordered = shown;
        std::swap(reordered.statements.front(), reordered.statements.back());
        check(noticeStaleIds(reordered, base).empty(), "reordered lines: still current");
    }
    struct Flip {
        const char* name;
        std::function<void(PrivacySummaryInput&)> apply;
        const char* expect;
    };
    const std::vector<Flip> flips = {
        {"title", [](PrivacySummaryInput& i) { i.policy.shareTitle = true; }, "title"},
        {"track names", [](PrivacySummaryInput& i) { i.policy.shareTrackNames = true; }, "track_names"},
        {"listed secrets", [](PrivacySummaryInput& i) { i.policy.secrets = {"planted-secret-value"}; }, "redaction"},
        {"listed personal terms", [](PrivacySummaryInput& i) { i.policy.personalTerms = {"Plantedname"}; }, "redaction"},
        {"summary limit", [](PrivacySummaryInput& i) { i.policy.maxContextChars = 4000; }, "caps"},
        {"message limit", [](PrivacySummaryInput& i) { i.policy.maxTurnChars = 9000; }, "caps"},
        {"raw media", [](PrivacySummaryInput& i) { i.policy.allowRawMedia = true; }, "raw_media"},
        {"transcripts", [](PrivacySummaryInput& i) { i.transcriptsStored = true; }, "transcripts"},
        {"provider", [](PrivacySummaryInput& i) { i.provider = ProviderKind::LocalCompatible; i.remote = false; }, "recipient"},
        {"destination", [](PrivacySummaryInput& i) { i.destination = "eu.api.example.test"; }, "recipient"},
        {"model", [](PrivacySummaryInput& i) { i.model = "other-model"; }, "recipient"},
        // Beyond the 11 of SC-001 (analyze C1).
        {"statistics-only tools", [](PrivacySummaryInput& i) { i.statisticsOnlyRoleTools = true; }, "content_scope"},
        {"imported material", [](PrivacySummaryInput& i) { i.importedMaterial = true; }, "send_rights"},
    };
    int hit = 0;
    for (const auto& f : flips) {
        PrivacySummaryInput now = base;
        f.apply(now);
        const auto ids = noticeStaleIds(shown, now);
        const bool ok = contains(ids, f.expect);
        check(ok, std::string("flip ") + f.name + " names " + f.expect + " (got " + join(ids) + ")");
        if (ok) ++hit;
    }
    {
        PrivacySummaryInput local;
        local.provider = ProviderKind::LocalCompatible;
        local.destination = "127.0.0.1:1234";
        const PrivacySummary s = describeWhatIsSent(local);
        PrivacySummaryInput logOn = local;
        logOn.localServerLog = PromptLogSetting::On;
        check(contains(noticeStaleIds(s, logOn), "local_server_log"), "flip local server log");
        PrivacySummaryInput moved = local;
        moved.destination = "127.0.0.1:5678";
        check(contains(noticeStaleIds(s, moved), "recipient_header"), "flip destination: recipient header");
        PrivacySummaryInput remote = local;
        remote.remote = true;
        const auto ids = noticeStaleIds(s, remote);
        check(contains(ids, "recipient") && contains(ids, "retention") && contains(ids, "recipient_header") && !contains(ids, "retention_facts"), "flip remote: recipient, retention and header, same retention facts (" + join(ids) + ")");
    }
    std::printf("inputs flipped: %d of %zu named the matching line\n", hit, flips.size());
    // Planted fault: a notice built before the title was shared is shown after it is shared.
    PrivacySummaryInput shared = base;
    shared.policy.shareTitle = true;
    const auto ids = noticeStaleIds(shown, shared);
    const bool caught = ids.size() == 1 && ids[0] == "title";
    check(caught, "planted stale notice names exactly the title line (" + join(ids) + ")");
    std::printf("planted fault (stale notice shown after the title setting changed): %s\n", caught ? "caught" : "MISSED");
}

// US2: the rights line appears only for imported material on a sending provider; own-song notices are unchanged.
void ac02() {
    std::vector<PrivacySummaryInput> kinds(4);
    kinds[0].provider = ProviderKind::Offline;
    kinds[1].provider = ProviderKind::LocalCompatible;
    kinds[1].destination = "127.0.0.1:1234";
    kinds[2] = claudeInput();
    kinds[3].provider = ProviderKind::Mock;
    int unchanged = 0;
    for (const auto& k : kinds) {
        PrivacySummaryInput explicitOff = k;
        explicitOff.importedMaterial = false;
        const auto a = describeWhatIsSent(k), b = describeWhatIsSent(explicitOff);
        const bool same = privacySummaryText(a) == privacySummaryText(b) && !line(a, "send_rights");
        check(same, "own song notice unchanged for " + providerKindName(k.provider));
        if (same) ++unchanged;
    }
    std::printf("own-song notices unchanged: %d of 4 provider kinds\n", unchanged);
    for (const auto& k : {kinds[1], kinds[2]}) {
        PrivacySummaryInput in = k;
        in.importedMaterial = true;
        const auto s = describeWhatIsSent(in);
        const auto* r = line(s, "send_rights");
        check(r && r->text == kSendRightsStatement && !r->sent, "imported material carries the rights line for " + providerKindName(k.provider));
        bool afterComposition = false;
        for (std::size_t i = 1; i < s.statements.size(); ++i)
            if (s.statements[i].id == "send_rights") afterComposition = s.statements[i - 1].id == "score_context";
        check(afterComposition, "rights line follows score_context");
    }
    for (const auto& k : {kinds[0], kinds[3]}) {
        PrivacySummaryInput in = k;
        in.importedMaterial = true;
        check(!line(describeWhatIsSent(in), "send_rights"), "no rights line when nothing is sent (" + providerKindName(k.provider) + ")");
    }
    // The rights line promises only what is enforced. MG-4036: every AI request asks, once per song and run (the provider
    // chain refuses otherwise). Planted faults: the wording before the 2026-12-22 review (a confirmation on every send) and
    // the MG-3449 wording that only AI actions ask (no longer true, and it would understate the rule). Reader 2026-12-23
    // (lead ruling C): the line names MusicXML imports and the gap of the plan ways (decompiled plans carry no import
    // mark, MG-4320); planted: the line without that sentence. Reader round 3: a song made from such a plan or chart is taken as
    // the person's own too, on every way; planted: the line that named only the two ways that read plans.
    auto honestRightsLine = [](const std::string& t) {
        return t.find("any AI request") != std::string::npos && t.find("once per song") != std::string::npos &&
               t.find("MusicXML") != std::string::npos && t.find("`mgl decompile`") != std::string::npos &&
               t.find("studio critique s5a") != std::string::npos && t.find("midigenesis_mcp") != std::string::npos &&
               t.find("`chart-import`") != std::string::npos && t.find("a song made from it, as your own and does not ask") != std::string::npos &&
               t.find("do not ask") == std::string::npos &&
               t.find("is sent only after") == std::string::npos && t.find("each time") == std::string::npos;
    };
    const bool gapCaught = !honestRightsLine(
        "Before any AI request sends imported material (from a MIDI file, a MusicXML file or a song text), you confirm once per song and "
        "run that you may send it; without your confirmation nothing is sent.");
    check(gapCaught, "planted rights line without the decompiled-plan gap is rejected");
    std::printf("planted fault (rights line hides the decompiled-plan gap): %s\n", gapCaught ? "caught" : "MISSED");
    const bool songCaught = !honestRightsLine(
        "Before any AI request sends imported material (from a MIDI file, a MusicXML file or a song text), you confirm once per song and "
        "run that you may send it; without your confirmation such a song is not sent. Not covered yet: a song plan made from an imported "
        "file with `mgl decompile` no longer carries the note that it was imported, so the ways that read song plans (`studio critique "
        "s5a` and the midigenesis_mcp server) cannot ask for it.");
    check(songCaught, "planted rights line without the songs made from such plans is rejected");
    std::printf("planted fault (rights line hides the songs made from such plans): %s\n", songCaught ? "caught" : "MISSED");
    const bool narrowCaught = !honestRightsLine(
        "Before an AI action sends imported material (from a MIDI file or a song text), it asks you to confirm you may send it. "
        "Other AI requests do not ask this yet.");
    check(narrowCaught, "planted MG-3449 rights line (only AI actions ask) is rejected");
    std::printf("planted fault (rights line says only AI actions ask): %s\n", narrowCaught ? "caught" : "MISSED");
    check(honestRightsLine(kSendRightsStatement), std::string("rights line states only what is enforced: ") + kSendRightsStatement);
    const bool overPromiseCaught = !honestRightsLine(
        "Imported material (from a MIDI file or a song text) is sent only after you confirm you may send it, each time.");
    check(overPromiseCaught, "planted over-promising rights line is rejected");
    std::printf("planted fault (rights line promises a confirmation on every send): %s\n", overPromiseCaught ? "caught" : "MISSED");
    // Planted fault: a notice shown for imported material without the rights line.
    PrivacySummaryInput imported = kinds[2];
    imported.importedMaterial = true;
    PrivacySummary planted = describeWhatIsSent(kinds[2]);  // built as if the song were the person's own
    const auto ids = noticeStaleIds(planted, imported);
    const bool caught = contains(ids, "send_rights");
    check(caught, "planted notice without the rights line is stale (" + join(ids) + ")");
    std::printf("planted fault (imported material shown without the rights line): %s\n", caught ? "caught" : "MISSED");
}

// US3: every part the summary carries is named by the notice.
void ac03() {
    struct Case {
        const char* label;
        bool chords, sections, shareTitle;
    };
    for (const auto& k : {Case{"full song", true, true, false}, Case{"no chords", false, true, false}, Case{"no sections", false, false, false},
                          Case{"title shared", true, true, true}}) {
        PrivacySummaryInput in = claudeInput();
        in.policy.shareTitle = k.shareTitle;
        const std::string summary = minimalScoreContext(song(k.chords, k.sections), in.policy);
        const auto gaps = noticeDisclosureGaps(describeWhatIsSent(in), summary);
        std::string fields;
        for (const auto& r : summaryContextFields(summary)) fields += (fields.empty() ? "" : ",") + r.field;
        check(gaps.empty(), std::string(k.label) + ": no sent part missing (gaps " + join(gaps) + ")");
        std::printf("%s: sent parts %s; missing from the notice: %zu\n", k.label, fields.c_str(), gaps.size());
    }
    {
        PrivacySummaryInput off;
        check(noticeDisclosureGaps(describeWhatIsSent(off), "").empty(), "offline: nothing to certify");
    }
    // Planted fault: the composition line no longer names chords while the summary sends them.
    PrivacySummaryInput in = claudeInput();
    PrivacySummary notice = describeWhatIsSent(in);
    for (auto& st : notice.statements)
        if (st.id == "score_context") {
            const auto at = st.text.find(", energy and chords");
            if (at != std::string::npos) st.text.replace(at, std::string(", energy and chords").size(), " and energy");
        }
    const auto gaps = noticeDisclosureGaps(notice, minimalScoreContext(song(true, true), in.policy));
    const bool caught = gaps.size() == 1 && gaps[0] == "chords";
    check(caught, "planted composition line without chords reports chords (" + join(gaps) + ")");
    std::printf("planted fault (composition line leaves the sent chords out): %s\n", caught ? "caught" : "MISSED");
}

}  // namespace

MG_TEST_MAIN_ARGS(mg2356_notice_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "ac01") ac01();
    else if (mode == "ac02") ac02();
    else if (mode == "ac03") ac03();
    else {
        std::printf("usage: mg2356_notice_check ac01|ac02|ac03\n");
        return 2;
    }
    if (failures) return 1;
    std::printf("mg2356_notice_check %s: OK\n", mode.c_str());
    return 0;
}
