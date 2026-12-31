// Qt-free check of MG-1592: work that a limit or the person stopped is shown apart from work that failed. Cases: a budget
// stop (paused, every unwritten range paused, the text never says failed); a budget stop plus a failed request (not
// complete, two lists without a common range); only a failure; a refusal (parts never asked for count as failed); the counts per section; the sections with staged changes.
// Planted: a report whose paused ranges are relabelled as failed is no longer paused. Scripted mock provider only.
#include "mg_test_main.h"
#include <cstdio>
#include <set>
#include <string>

#include "midigenesis/orchestration/section_changes.h"
#include "song_outcome_mocks.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace song_outcome_mocks;

bool holds(const std::string& text, const std::string& part) { return text.find(part) != std::string::npos; }

int checkSections(const Song& song, const FullSongReport& r) {
    CHECK(r.sections.size() == 2 && r.sections[0].fromBar == 1 && r.sections[0].toBar == 16 && r.sections[1].fromBar == 17 && r.sections[1].toBar == 24);
    std::size_t planned = 0, missing = 0;
    for (const auto& s : r.sections) {
        CHECK(s.planned == s.written + s.paused + s.failed + s.empty);
        CHECK(s.draftBranch.empty() == (s.written == 0));
        planned += s.planned;
        missing += s.paused + s.failed;
    }
    CHECK(planned == song.windows.size() && missing == r.missing.size());
    return 0;
}

int caseBudget() {
    const Song song;
    Run run(song, {});
    run.options.budget.maxCalls = 4;
    auto r = run.go();
    CHECK(r.ok());
    CHECK(songOutcome(r.value()) == SongOutcome::Paused && songOutcomeName(songOutcome(r.value())) == "paused");
    CHECK(pausedParts(r.value()).size() == song.windows.size() - 4 && failedParts(r.value()).empty());
    const auto sentence = songOutcomeSentence(r.value());
    CHECK(holds(sentence, "paused") && holds(sentence, "kept") && holds(sentence, "higher limit"));
    std::string all = sentence;
    for (const auto& line : songOutcomeDetails(r.value())) all += "\n" + line;
    CHECK(holds(all, "paused: ") && holds(all, "section: ") && !holds(all, "failed") && !holds(all, "missing: "));
    if (checkSections(song, r.value())) return 1;
    const Json j = r->toJson();
    CHECK(j["outcome"].asString() == "paused" && !j["complete"].asBool() && j["sections"].asArray().size() == 2);
    CHECK(j["missing_parts"].asArray()[0]["paused"].asBool());
    // Planted: the same song with its paused work called failed is not paused, so the two can be told apart.
    FullSongReport wrong = r.value();
    for (auto& p : wrong.missing) p.reason = missing::kFailed;
    CHECK(songOutcome(wrong) == SongOutcome::Incomplete && pausedParts(wrong).empty());
    return 0;
}

// What `midigenesis_ws compose` prints, also after a time stop: the limit first, then paused, not failed, and each section.
int caseComposeText() {
    const Song song;
    Run run(song, {});
    run.options.budget.maxCalls = 4;
    auto r = run.go();
    CHECK(r.ok());
    std::string rest = songOutcomeSentence(r.value()) + "\n";
    for (const auto& line : songOutcomeDetails(r.value())) rest += "  " + line + "\n";
    FullSongReport stopped = r.value();
    stopped.timeStop.reset();
    CHECK(songOutcomeText(stopped) == rest);
    TimeStop time;
    time.message = "the time limit of 1 s was reached";
    time.completeSections = {0};
    time.lastCompleteSection = 0;
    time.remaining.resize(1);
    time.remaining[0].section = 1;
    time.remaining[0].track = "Lead";
    time.remaining[0].fromBar = 17;
    time.remaining[0].toBar = 24;
    time.remaining[0].stage = "melody";
    stopped.timeStop = time;
    const std::string text = songOutcomeText(stopped);
    CHECK(text == "time limit: the time limit of 1 s was reached\ncomplete sections: 1 (last complete: 1)\nremaining parts (1):\n  section 2, Lead, bars 17-24 (melody)\n" + rest);
    CHECK(holds(text, "\nThe song is paused: ") && holds(text, "\n  paused: ") && holds(text, "\n  section: ") && !holds(text, "failed") && !holds(text, "missing: "));
    return 0;
}

int caseNothingWritten() {
    const Song song;
    Run run(song, {});
    run.options.budget.maxTokens = 1;  // no request fits
    auto r = run.go();
    CHECK(r.ok() && run.sent->count() == 0 && songOutcome(r.value()) == SongOutcome::Paused);
    if (checkSections(song, r.value())) return 1;
    for (const auto& line : sectionLines(r.value())) CHECK(holds(line, "no draft yet"));
    return 0;
}

int caseMixed() {
    const Song song;
    Run run(song, [](const StudyWindow& w, int) {
        return w.key == "lead@1-8" ? std::optional<ai::StructuredResponse>(failure(ai::FailureKind::ServerError, "http.500")) : std::nullopt;
    });
    run.options.budget.maxCalls = 6;
    auto r = run.go();
    CHECK(r.ok() && songOutcome(r.value()) == SongOutcome::Incomplete);
    const auto paused = pausedParts(r.value()), failed = failedParts(r.value());
    CHECK(failed.size() == 1 && failed[0].key == "lead@1-8" && paused.size() + 1 == r->missing.size() && !paused.empty());
    std::set<std::string> keys;
    for (const auto& p : paused) keys.insert(p.key);
    CHECK(!keys.count(failed[0].key));
    bool missingLine = false, pausedLine = false;
    for (const auto& line : songOutcomeDetails(r.value())) {
        missingLine = missingLine || holds(line, "missing: Lead, bars 1-8: the request failed");
        pausedLine = pausedLine || holds(line, "paused: ");
    }
    CHECK(missingLine && pausedLine);
    return checkSections(song, r.value());
}

int caseFailedOnly() {
    const Song song;
    Run run(song, [](const StudyWindow& w, int) {
        return w.key == "bass@17-24" ? std::optional<ai::StructuredResponse>(failure(ai::FailureKind::Timeout, "net.timeout")) : std::nullopt;
    });
    auto r = run.go();
    CHECK(r.ok() && songOutcome(r.value()) == SongOutcome::Incomplete && pausedParts(r.value()).empty());
    CHECK(r->sections[0].failed == 0 && r->sections[1].failed == 1);
    CHECK(!holds(songOutcomeSentence(r.value()), "paused"));
    return checkSections(song, r.value());
}

// The AI service declines one range: the song stops, and the parts that were never asked for count as failed, not as paused.
int caseRefused() {
    const Song song;
    Run run(song, [](const StudyWindow& w, int) {
        return w.key == "lead@1-8" ? std::optional<ai::StructuredResponse>(answer("I can't help with that.", ai::StopReason::Refusal)) : std::nullopt;
    });
    auto r = run.go();
    CHECK(r.ok() && songOutcome(r.value()) == SongOutcome::Incomplete && pausedParts(r.value()).empty());
    CHECK(run.sent->count() < song.windows.size());  // the song really stopped
    std::size_t refused = 0, notAsked = 0;
    for (const auto& p : r->missing) {
        refused += p.reason == missing::kRefused;
        notAsked += p.reason == missing::kNotAsked;
    }
    CHECK(refused == 1 && notAsked >= 1 && failedParts(r.value()).size() == r->missing.size());
    std::size_t failed = 0;
    for (const auto& s : r->sections) {
        CHECK(s.paused == 0 && s.planned == s.written + s.failed + s.empty);
        failed += s.failed;
    }
    CHECK(failed == r->missing.size());
    CHECK(!holds(songOutcomeSentence(r.value()), "paused"));
    return 0;
}

int caseWaitingSections() {
    const Song song;
    const auto proposal = [](ProposalStatus status, std::set<std::pair<std::string, int>> cells) {
        SessionProposal p;
        p.status = status;
        p.footprint.cells = std::move(cells);
        return p;
    };
    SessionProposal plan = proposal(ProposalStatus::Staged, {});
    plan.footprint.whole = true;
    const std::vector<SessionProposal> proposals{
        proposal(ProposalStatus::Staged, {{"Lead", 3}, {"Lead", 4}}), proposal(ProposalStatus::Restaged, {{"Bass", 16}, {"Bass", 17}}),
        proposal(ProposalStatus::Applied, {{"Lead", 20}}), proposal(ProposalStatus::Rejected, {{"Lead", 20}}), plan};
    const auto waiting = sectionsWithChanges(song.reference, proposals);
    CHECK(waiting.size() == 3);
    CHECK(waiting[0].fromBar == 1 && waiting[0].waiting == 2 && waiting[1].fromBar == 17 && waiting[1].waiting == 1);
    CHECK(waiting[2].label == "whole song" && waiting[2].waiting == 1);
    CHECK(sectionsWithChanges(song.reference, {}).empty());
    return 0;
}

}  // namespace

MG_TEST_MAIN(paused_or_failed_check) {
    if (caseBudget() || caseComposeText() || caseNothingWritten() || caseMixed() || caseFailedOnly() || caseRefused() || caseWaitingSections()) return 1;
    std::printf("paused_or_failed_check: OK (paused and failed work never mixed; counts per section add up)\n");
    return 0;
}
