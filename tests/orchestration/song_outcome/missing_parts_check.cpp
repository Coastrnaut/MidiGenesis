// Qt-free check of MG-4432: a song with a missing part is never called complete, and every missing bar range is named.
// Cases: complete; an answer that stays unusable; an answer that is no JSON; a failed request; a used-up budget; a part
// whose answers have no notes; one empty range (information only); two keyboards on the same bars; the joined text lines.
// Scripted mock provider only, nothing is sent.
#include "mg_test_main.h"
#include <cstdio>
#include <string>

#include "song_outcome_mocks.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace song_outcome_mocks;

bool holds(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

int caseComplete() {
    const Song song;
    for (const auto& w : song.windows) CHECK(song.planned(w));  // the other cases rely on notes in every range
    Run run(song, {});
    auto r = run.go();
    CHECK(r.ok());
    CHECK(songOutcome(r.value()) == SongOutcome::Complete && r->missing.empty() && r->leftEmpty.empty());
    CHECK(songOutcomeSentence(r.value()) == "The song is complete." && missingPartLines(r.value()).empty());
    CHECK(!r->toJson().contains("outcome"));  // the stored report of a complete song keeps its bytes
    Json j = Json::object();
    addSongOutcome(j, r.value());
    CHECK(j["outcome"].asString() == "complete" && j["complete"].asBool() && j["missing_parts"].asArray().empty());
    return 0;
}

// One range of the lead part never gets a usable answer.
int oneMissing(const Song& song, const Script& script, const std::string& key, const std::string& reason, const std::string& codeStart) {
    Run run(song, script);
    auto r = run.go();
    CHECK(r.ok() && run.mainUnchanged());
    CHECK(songOutcome(r.value()) != SongOutcome::Complete && r->missing.size() == 1);
    const MissingPart& p = r->missing[0];
    const StudyWindow* w = song.find(key);
    CHECK(w && p.key == key && p.track == w->track && p.fromBar == w->fromBar && p.toBar == w->toBar && !p.section.empty());
    if (p.reason != reason || p.code.rfind(codeStart, 0) != 0) std::fprintf(stderr, "%s: %s %s\n", key.c_str(), p.reason.c_str(), p.code.c_str());
    CHECK(p.reason == reason && p.code.rfind(codeStart, 0) == 0);
    const auto lines = missingPartLines(r.value());
    CHECK(lines.size() == 1 && holds(lines[0], w->track + ", bars " + std::to_string(w->fromBar) + "-" + std::to_string(w->toBar)) && holds(lines[0], p.code));
    CHECK(holds(songOutcomeSentence(r.value()), "not complete: 1 bar range is missing in 1 track"));
    Json j = Json::object();
    addSongOutcome(j, r.value());  // the same fields as the compose command and the song tool
    CHECK(j["outcome"].asString() == "incomplete" && !j["complete"].asBool() && j["missing_parts"].asArray().size() == 1);
    CHECK(j["missing_parts"].asArray()[0]["from_bar"].asInt() == w->fromBar && j["missing_parts"].asArray()[0]["reason"].asString() == reason);
    return 0;
}

int caseOneRange() {
    const Song song;
    const auto only = [](const std::string& key, ai::StructuredResponse r) -> Script {
        return [key, r](const StudyWindow& w, int) { return w.key == key ? std::optional<ai::StructuredResponse>(r) : std::nullopt; };
    };
    // A note on another track is outside the part's scope, on every try.
    NotePatch wrong;
    wrong.add.push_back(NoteAdd{"Bass", 40, 0, 480, 90});
    if (oneMissing(song, only("lead@1-8", answer(roleResultDocument("wrong track", {}, wrong).dump())), "lead@1-8", "invalid", "ingest.")) return 1;
    if (oneMissing(song, only("lead@9-16", answer("here are your notes")), "lead@9-16", "invalid", "ingest.json")) return 1;
    if (oneMissing(song, only("bass@17-24", failure(ai::FailureKind::ServerError, "http.500")), "bass@17-24", "failed", "http.500")) return 1;
    return 0;
}

int caseBudget() {
    const Song song;
    Run run(song, {});
    run.options.budget.maxCalls = 4;
    auto r = run.go();
    CHECK(r.ok() && run.sent->count() == 4);
    CHECK(r->missing.size() == song.windows.size() - 4 && songOutcome(r.value()) != SongOutcome::Complete);
    for (const auto& p : r->missing) CHECK(p.reason == "budget");
    // Every range is either in the song or in the list.
    const auto draft = run.svc->snapshot(r->finalBranch).take().envelope.score;
    for (const auto& w : song.windows) {
        bool listed = false;
        for (const auto& p : r->missing) listed = listed || p.key == w.key;
        CHECK(listed == windowPatch(draft, w).add.empty());
    }
    return 0;
}

int caseEmpty() {
    const Song song;
    Run part(song, [](const StudyWindow& w, int) { return w.track == "Lead" ? std::optional<ai::StructuredResponse>(answer(emptyAnswer())) : std::nullopt; });
    auto r = part.go();
    CHECK(r.ok() && r->missing.size() == 3 && r->leftEmpty.empty());
    for (const auto& p : r->missing) CHECK(p.track == "Lead" && p.reason == "no_notes");
    const auto lines = missingPartLines(r.value());
    CHECK(lines.size() == 1 && lines[0] == "Lead, bars 1-24: the answers had no notes");
    // One empty range in a part with notes is information, not a failure.
    Run range(song, [](const StudyWindow& w, int) { return w.key == "lead@9-16" ? std::optional<ai::StructuredResponse>(answer(emptyAnswer())) : std::nullopt; });
    auto e = range.go();
    CHECK(e.ok() && songOutcome(e.value()) == SongOutcome::Complete && e->leftEmpty.size() == 1 && e->leftEmpty[0].key == "lead@9-16");
    CHECK(leftEmptyLines(e.value()).size() == 1 && holds(leftEmptyLines(e.value())[0], "Lead, bars 9-16"));
    return 0;
}

int caseTwoKeyboards() {
    const Song song(2);
    for (const char* name : {"Piano", "Organ"}) CHECK(song.plannedNotes(name) > 0);
    for (const bool offline : {false, true}) {
        Run run(song, {});
        if (offline) run.options.variant = WorkflowVariant::Offline;
        auto r = run.go();
        CHECK(r.ok());
        for (const auto& line : missingPartLines(r.value())) std::fprintf(stderr, "%s\n", line.c_str());
        CHECK(songOutcome(r.value()) == SongOutcome::Complete);
        for (const auto& s : r->stages) CHECK(s.conflicts == 0);
        const auto draft = run.svc->snapshot(r->finalBranch).take().envelope.score;
        for (const char* name : {"Piano", "Organ", "Lead"}) CHECK(notesOf(draft, name) == song.plannedNotes(name));
    }
    return 0;
}

int caseText() {
    FullSongReport r;
    const auto part = [](const char* track, int from, int to, const char* reason, const char* code) {
        return MissingPart{std::string(track) + "@" + std::to_string(from), track, "A", from, to, reason, code};
    };
    CHECK(missingReasonFor(JobOutcome::Conflict, "context_stale") == "clash" && missingReasonFor(JobOutcome::Cancelled, "") == "cancelled");
    r.missing = {part("Lead", 1, 8, "clash", "context_stale"), part("Lead", 9, 16, "clash", "context_stale"), part("Lead", 25, 32, "clash", "context_stale"),
                 part("Pad", 1, 8, "failed", "http.500")};
    const auto lines = missingPartLines(r);
    CHECK(lines.size() == 2);
    CHECK(lines[0] == "Lead, bars 1-16 and 25-32: held back, it clashes with another part (context_stale)");
    CHECK(lines[1] == "Pad, bars 1-8: the request failed (http.500)");
    CHECK(songOutcomeSentence(r) == "The song is not complete: 4 bar ranges are missing in 2 tracks.");
    return 0;
}

}  // namespace

MG_TEST_MAIN(missing_parts_check) {
    if (caseComplete() || caseOneRange() || caseBudget() || caseEmpty() || caseTwoKeyboards() || caseText()) return 1;
    std::printf("missing_parts_check: OK (every missing bar range named; a song with a hole is never complete; two keyboards both kept)\n");
    return 0;
}
