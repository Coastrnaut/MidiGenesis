// Qt-free check of MG-1592: work that a limit or the person stopped is shown apart from work that failed. Cases: a budget
// stop (paused, every unwritten range paused, the text never says failed); a budget stop plus a failed request (not
// complete, two lists without a common range); only a failure; a refusal that ends the song (never asked = failed); the counts per section; the sections with staged changes.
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

// The AI service declines the first request for the lead (MG-1370): the song ends there. The declined range and every range
// that was never asked for count as failed, so no section says paused.
int caseRefusal() {
    const Song song;
    Run run(song, [](const StudyWindow& w, int) {
        return w.key == "lead@1-8" ? std::optional<ai::StructuredResponse>(answer("", ai::StopReason::Refusal)) : std::nullopt;
    });
    auto r = run.go();
    CHECK(r.ok() && songOutcome(r.value()) == SongOutcome::Stopped && pausedParts(r.value()).empty());
    std::size_t failed = 0, notAsked = 0;
    for (const auto& s : r->sections) {
        CHECK(s.paused == 0 && s.failed > 0);
        failed += s.failed;
    }
    for (const auto& p : r->missing) notAsked += p.reason == missing::kNotAsked ? 1 : 0;
    CHECK(notAsked > 0 && failed == notAsked + 1);
    // Planted: the never-asked ranges called stopped by a limit are paused and no longer in the failed list.
    FullSongReport wrong = r.value();
    for (auto& p : wrong.missing)
        if (p.reason == missing::kNotAsked) p.reason = missing::kBudget;
    CHECK(pausedParts(wrong).size() == notAsked && failedParts(wrong).size() == 1);
    return checkSections(song, r.value());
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
    if (caseBudget() || caseNothingWritten() || caseMixed() || caseFailedOnly() || caseRefusal() || caseWaitingSections()) return 1;
    std::printf("paused_or_failed_check: OK (paused and failed work never mixed; counts per section add up)\n");
    return 0;
}
