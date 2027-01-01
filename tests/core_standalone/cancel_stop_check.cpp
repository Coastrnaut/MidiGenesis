// MG-3028 (CAP-0228 AC-1): a cancel requested by the caller during the whole-song compose keeps every part written
// before it on the drafts, reports the complete sections and the last playable one, lists the parts not written
// because of the cancel apart from its message, and skips the review stage; without a cancel nothing changes. A
// counting cancel check and one worker make the cancel fall on a known part. Qt-free, offline, nothing sent.
// Modes: playable | missing | review (the cancel comes during it) | nothing (parts with nothing to write) | sent (scripted provider) | planted.
#include "mg_test_main.h"
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <exception>
#include <map>
#include <memory>
#include <regex>
#include <set>
#include <string>
#include <thread>

#include "../orchestration/song_outcome/song_outcome_mocks.h"
#include "midigenesis/orchestration/full_song_workflow.h"
#include "midigenesis/orchestration/fullsong_records.h"

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "CHECK failed: %s (%s:%d)\n", #x, __FILE__, __LINE__); return 1; } } while (0)

namespace {
using namespace mg;
using namespace mg::orch;

struct Run {
    ws::MemoryWorkspaceStore store;
    std::optional<ws::WorkspaceService> svc;
    std::string mainBefore;
    std::optional<FullSongReport> report;
    std::int64_t asked = 0;
};

// cancelAt = 0: no cancel check; otherwise the check answers true from its cancelAt-th question on. With one worker the
// i-th question is asked before the i-th window in start order, so cancelAt = K lets windows 1..K-1 start.
int compose(Run& run, std::int64_t cancelAt) {
    run.svc.emplace(ws::WorkspaceService::create(run.store, "study").take());
    run.mainBefore = run.svc->snapshot("main").take().token.str();
    FullSongOptions o;
    o.variant = WorkflowVariant::Offline;
    o.workers = 1;
    o.critiqueRounds = 1;
    if (cancelAt > 0) {
        auto asked = std::make_shared<std::int64_t>(0);
        o.cancelRequested = [asked, cancelAt] { return ++*asked >= cancelAt; };
        auto r = runFullSongWorkflow(*run.svc, o);
        run.asked = *asked;
        if (!r.ok()) std::fprintf(stderr, "compose failed: %s %s\n", r.error().code.c_str(), r.error().message.c_str());
        CHECK(r.ok());
        run.report = r.value();
    } else {
        auto r = runFullSongWorkflow(*run.svc, o);
        CHECK(r.ok());
        run.report = r.value();
    }
    CHECK(run.svc->snapshot("main").take().token.str() == run.mainBefore);  // main never changes
    return 0;
}

// The order the windows start in (as time_stop_check): stage by stage, even windows before odd ones, plan order.
std::vector<StudyWindow> startOrder(const std::vector<StudyWindow>& windows) {
    const std::vector<std::vector<std::vector<TaskKind>>> stages{{{TaskKind::Harmony}, {TaskKind::Motif}},
                                                                 {{TaskKind::Bass, TaskKind::Rhythm}},
                                                                 {{TaskKind::Orchestration}}};
    std::vector<StudyWindow> out;
    for (const auto& stage : stages)
        for (int parity = 0; parity < 2; ++parity)
            for (const auto& kinds : stage)
                for (const auto& w : windows)
                    if (w.index % 2 == parity && std::find(kinds.begin(), kinds.end(), w.kind) != kinds.end()) out.push_back(w);
    return out;
}

std::string stageOf(const StudyWindow& w) {
    return (w.kind == TaskKind::Harmony || w.kind == TaskKind::Motif) ? "foundation"
           : (w.kind == TaskKind::Bass || w.kind == TaskKind::Rhythm)  ? "rhythm"
                                                                       : "orchestration";
}

// The oracle: recomputes the cancel record from the report's own windows.
bool cancelRecordHolds(const FullSongReport& rep) {
    if (!rep.cancelStop) return false;
    const CancelStop& cs = *rep.cancelStop;
    std::map<int, bool> complete;
    std::vector<RemainingWindow> remaining;
    for (const auto& r : rep.windows) {
        const StudyWindow& w = r.window;
        auto [it, fresh] = complete.emplace(w.section, true);
        (void)fresh;
        if (r.outcome != JobOutcome::Merged && r.outcome != JobOutcome::Analysis) it->second = false;
        if (r.outcome == JobOutcome::Cancelled) remaining.push_back({w.section, w.track, w.fromBar, w.toBar, stageOf(w), w.key});
    }
    std::vector<int> sections;
    for (const auto& [s, done] : complete)
        if (done) sections.push_back(s);
    if (cs.completeSections != sections) return false;
    if (cs.lastCompleteSection != (sections.empty() ? std::optional<int>() : std::optional<int>(sections.back()))) return false;
    if (cs.remaining.size() != remaining.size()) return false;
    for (std::size_t i = 0; i < remaining.size(); ++i) {
        const auto &a = cs.remaining[i], &b = remaining[i];
        if (a.section != b.section || a.track != b.track || a.fromBar != b.fromBar || a.toBar != b.toBar || a.stage != b.stage || a.key != b.key)
            return false;
    }
    return true;
}

int checkPlayable(const Composition& reference, const std::vector<StudyWindow>& windows, std::int64_t cancelAt, bool expectComplete) {
    Run run;
    if (compose(run, cancelAt)) return 1;
    const FullSongReport& rep = *run.report;
    std::printf("cancel at question %lld: %s\n", static_cast<long long>(cancelAt), rep.toJson()["cancel_stop"].dump().c_str());
    CHECK(rep.cancelStop.has_value() && !rep.timeStop);
    const CancelStop& cs = *rep.cancelStop;
    CHECK(run.asked == cancelAt);  // asked once more than the parts started, never again after the cancel
    const std::size_t started = static_cast<std::size_t>(cancelAt - 1);
    const auto order = startOrder(windows);
    std::set<std::string> notWritten;
    for (std::size_t i = started; i < order.size(); ++i)
        if (!windowPatch(reference, order[i]).add.empty()) notWritten.insert(order[i].key);  // a part with nothing to write is never missing
    std::map<std::string, std::size_t> expected;
    std::map<int, bool> complete;
    for (const auto& w : windows) {
        const bool written = notWritten.count(w.key) == 0;
        if (written) expected[w.track] += windowPatch(reference, w).add.size();
        auto [it, fresh] = complete.emplace(w.section, true);
        (void)fresh;
        if (!written) it->second = false;
    }
    // FR-002: every part written before the cancel is on the final draft, and nothing else.
    const auto draft = run.svc->snapshot(rep.finalBranch).take();
    for (const auto& t : draft.envelope.score.tracks) CHECK(t.notes.size() == expected[t.name]);
    std::vector<int> wantComplete;
    for (const auto& [s, done] : complete)
        if (done) wantComplete.push_back(s);
    CHECK(cs.completeSections == wantComplete);
    CHECK(expectComplete ? !wantComplete.empty() : wantComplete.empty());
    CHECK(cs.lastCompleteSection == (wantComplete.empty() ? std::optional<int>() : std::optional<int>(wantComplete.back())));
    CHECK(cs.message.find("cancelled") != std::string::npos && cs.message.find("bars") == std::string::npos);
    for (const auto& w : windows) CHECK(cs.message.find(w.key) == std::string::npos);
    CHECK(rep.calls == 0);  // offline: nothing sent
    // FR-004: no review after the cancel, and the report says why.
    CHECK(rep.critiqueStop == kCancelStopCritique && rep.critiqueDetail.find("cancelled") != std::string::npos);
    for (const auto& st : rep.stages) CHECK(st.name != "review");
    const Json j = rep.toJson()["cancel_stop"];
    CHECK(j["message"].asString() == cs.message && j["remaining"].asArray().size() == cs.remaining.size());
    CHECK(j["complete_sections"].asArray().size() == cs.completeSections.size());
    if (!expectComplete) CHECK(j["last_complete_section"].isNull());
    CHECK(cs.remaining.size() == notWritten.size());
    CHECK(!rep.toJson().contains("time_stop"));
    return 0;
}

// Two runs differ only in the run time and in the generated record ids (revision ids); everything else is compared.
std::string comparable(Json j) {
    j.mutObject().erase("seconds");
    static const std::regex id("\"[a-z]{2,6}_[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}\"");
    return std::regex_replace(j.dump(), id, "\"<id>\"");
}

int checkMissing(const Composition& reference, const std::vector<StudyWindow>& windows) {
    Run run;
    if (compose(run, 101)) return 1;
    const FullSongReport& rep = *run.report;
    CHECK(rep.cancelStop.has_value());
    const auto order = startOrder(windows);
    std::set<std::string> notWritten;
    for (std::size_t i = 100; i < order.size(); ++i)
        if (!windowPatch(reference, order[i]).add.empty()) notWritten.insert(order[i].key);
    // FR-003: exactly the cancelled windows, plan order, with section, track, bars, stage and key; no merged window.
    std::size_t at = 0;
    for (const auto& w : windows) {
        if (!notWritten.count(w.key)) continue;
        CHECK(at < rep.cancelStop->remaining.size());
        const RemainingWindow& r = rep.cancelStop->remaining[at++];
        CHECK(r.key == w.key && r.track == w.track && r.section == w.section && r.fromBar == w.fromBar && r.toBar == w.toBar && r.stage == stageOf(w));
    }
    CHECK(at == rep.cancelStop->remaining.size());
    for (const auto& r : rep.windows)
        if (r.outcome == JobOutcome::Merged)
            for (const auto& m : rep.cancelStop->remaining) CHECK(m.key != r.window.key);
    CHECK(rep.critiqueStop == kCancelStopCritique);
    // A cancel asked only before the review: every part written, no cancel record, the review skipped (FR-004).
    Run late;
    if (compose(late, static_cast<std::int64_t>(windows.size()) + 1)) return 1;
    CHECK(!late.report->cancelStop && late.report->critiqueStop == kCancelStopCritique);
    CHECK(!late.report->toJson().contains("cancel_stop"));
    for (const auto& st : late.report->stages) CHECK(st.name != "review");
    // FR-005: no cancel check, and a check that never answers true, give the same report (the run time aside).
    Run none, never;
    if (compose(none, 0) || compose(never, 1000000)) return 1;
    CHECK(!none.report->cancelStop && !never.report->cancelStop);
    CHECK(comparable(none.report->toJson()) == comparable(never.report->toJson()));
    CHECK(!none.report->toJson().contains("cancel_stop") && none.report->stages.back().name == "review");
    return 0;
}

// The cancel comes after the review has begun: the song is whole and stays, and the report says that the review was cancelled.
int checkReview(const std::vector<StudyWindow>& windows) {
    Run whole;
    if (compose(whole, 1000000)) return 1;
    CHECK(!composeCancelled(*whole.report) && whole.asked > static_cast<std::int64_t>(windows.size()) + 1);  // also asked during the review
    // Every question of the review: before its round and after its end.
    for (std::int64_t at = static_cast<std::int64_t>(windows.size()) + 2; at <= whole.asked; ++at) {
        Run run;
        if (compose(run, at)) return 1;
        const FullSongReport& rep = *run.report;
        std::printf("cancel at question %lld: %s; %s\n", static_cast<long long>(at), rep.critiqueStop.c_str(), rep.critiqueDetail.c_str());
        CHECK(run.asked == at);  // never again after the yes
        CHECK(composeCancelled(rep) && !rep.cancelStop && songOutcome(rep) == SongOutcome::Complete);
        CHECK(rep.critiqueStop == kCancelDuringCritique && rep.critiqueDetail.find("cancelled during the review") != std::string::npos);
        CHECK(rep.critiqueDetail.find(std::to_string(rep.roundsRun) + " of 1 ") != std::string::npos);
        if (at == static_cast<std::int64_t>(windows.size()) + 2) CHECK(rep.roundsRun == 0);
        CHECK(rep.notes == whole.report->notes && rep.missing.empty());
        const auto draft = run.svc->snapshot(rep.finalBranch).take();
        std::size_t notes = 0;
        for (const auto& t : draft.envelope.score.tracks) notes += t.notes.size();
        CHECK(notes == rep.notes);
    }
    return 0;
}

// A part that was sent before the cancel finishes, with its repair; what the report calls missing was never asked.
int checkSent() {
    namespace mocks = song_outcome_mocks;
    const mocks::Song song;
    {
        auto cancelled = std::make_shared<std::atomic<bool>>(false);
        mocks::Run run(song, [cancelled](const StudyWindow& w, int attempt) -> std::optional<ai::StructuredResponse> {
            if (w.key != "lead@1-8" || attempt > 0) return std::nullopt;
            *cancelled = true;  // the person cancels while this answer is on its way
            return mocks::answer("not a result");
        });
        run.options.cancelRequested = [cancelled] { return cancelled->load(); };
        auto r = run.go();
        CHECK(r.ok() && r->cancelStop && run.mainUnchanged());
        CHECK(run.sent->asked.back() == "lead@1-8#1" && r->repairTurns == 1);
        const auto draft = run.svc->snapshot(r->finalBranch).take().envelope.score;
        CHECK(!windowPatch(draft, *song.find("lead@1-8")).add.empty());
        CHECK(windowPatch(draft, *song.find("lead@17-24")).add.empty() && mocks::notesOf(draft, "Bass") == 0);
        CHECK(run.sent->count() + r->cancelStop->remaining.size() == song.windows.size() + 1);  // one part was asked twice
        CHECK(cancelRecordHolds(r.value()));
    }
    {
        std::atomic<int> inside{0}, twiceAtOnce{0}, afterYes{0};
        std::atomic<bool> yes{false};
        mocks::Run run(song, {});
        run.options.workers = 4;
        run.options.cancelRequested = [&] {
            if (++inside > 1) ++twiceAtOnce;
            if (yes) ++afterYes;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            yes = run.sent->count() >= 3;
            --inside;
            return yes.load();
        };
        auto r = run.go();
        CHECK(r.ok() && r->cancelStop && twiceAtOnce == 0 && afterYes == 0);
        std::set<std::string> asked, missing;
        for (const auto& key : run.sent->asked) asked.insert(key.substr(0, key.find('#')));
        for (const auto& p : r->cancelStop->remaining) missing.insert(p.key);
        CHECK(!missing.empty() && asked.size() >= 3 && asked.size() == run.sent->asked.size());
        for (const auto& w : song.windows) CHECK(asked.count(w.key) != missing.count(w.key));
    }
    return 0;
}

// A part with nothing to write is never missing, whichever stop reaches it, and never keeps a section from being complete.
int checkNothingToWrite() {
    namespace mocks = song_outcome_mocks;
    mocks::Song song;
    const auto empties = [&song] { return std::count_if(song.windows.begin(), song.windows.end(), [&](const StudyWindow& w) { return !song.planned(w); }); };
    for (double energy = 0.3; empties() == 0 && energy < 1.0; energy += 0.05) {  // the lead then rests in the quieter section
        for (auto& r : song.request.roleSpecs)
            if (r.role == TrackRole::Lead) r.minEnergy = energy;
        song.reference = gen::composeSong(song.request).take();
        song.windows = studyWindows(song.reference);
    }
    CHECK(empties() > 0 && empties() < static_cast<std::ptrdiff_t>(song.windows.size()));
    const auto parts = static_cast<std::int64_t>(song.windows.size());
    for (const bool time : {false, true})
        for (std::int64_t at = 1; at <= parts + 1; ++at) {  // the stop is there from the at-th question on
            ws::MemoryWorkspaceStore store;
            auto svc = ws::WorkspaceService::create(store, "rests").take();
            FullSongOptions o;
            o.request = song.request;
            o.variant = WorkflowVariant::Offline;
            o.workers = 1;
            o.critiqueRounds = 0;
            auto asked = std::make_shared<std::int64_t>(0);
            if (time) {
                o.budget.maxWallMs = at;
                o.clock = [asked] { return ++*asked; };
            } else {
                o.cancelRequested = [asked, at] { return ++*asked >= at; };
            }
            const auto r = runFullSongWorkflow(svc, o);
            CHECK(r.ok());
            const auto& stop = time ? r->timeStop : r->cancelStop;
            std::set<std::string> missing, remaining;
            std::set<int> incomplete;
            for (const auto& p : r->missing) missing.insert(p.key);
            if (stop)
                for (const auto& p : stop->remaining) remaining.insert(p.key);
            CHECK(missing == remaining);
            for (const auto& w : r->windows) {
                const bool planned = song.planned(w.window);
                CHECK(nothingPlanned(w) == !planned);
                if (!planned) CHECK(missing.count(w.window.key) == 0);
                else if (w.outcome != JobOutcome::Merged) incomplete.insert(w.window.section);
            }
            CHECK(stop.has_value() == !incomplete.empty());
            CHECK((songOutcome(r.value()) == SongOutcome::Complete) == incomplete.empty());
            if (stop)
                for (int s = 0; s < static_cast<int>(song.reference.sections.size()); ++s)
                    CHECK((std::find(stop->completeSections.begin(), stop->completeSections.end(), s) == stop->completeSections.end()) == (incomplete.count(s) > 0));
        }
    return 0;
}

int checkPlanted() {
    Run run;
    if (compose(run, 135)) return 1;
    const FullSongReport& rep = *run.report;
    CHECK(cancelRecordHolds(rep));
    FullSongReport a = rep;  // last playable section set to 3
    a.cancelStop->lastCompleteSection = 3;
    CHECK(rep.cancelStop->lastCompleteSection != 3);
    CHECK(!cancelRecordHolds(a));
    FullSongReport b = rep;  // one cancelled window removed
    CHECK(!b.cancelStop->remaining.empty());
    b.cancelStop->remaining.pop_back();
    CHECK(!cancelRecordHolds(b));
    FullSongReport c = rep;  // one merged window added
    for (const auto& r : rep.windows)
        if (r.outcome == JobOutcome::Merged) {
            c.cancelStop->remaining.push_back({r.window.section, r.window.track, r.window.fromBar, r.window.toBar, stageOf(r.window), r.window.key});
            break;
        }
    CHECK(!cancelRecordHolds(c));
    return 0;
}

}  // namespace

MG_TEST_MAIN_ARGS(cancel_stop_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    try {
        const Composition reference = offlineReference().take();
        const auto windows = studyWindows(reference);
        CHECK(windows.size() == 140);
        if (mode == "playable") {
            // A cancel in the last stage keeps complete sections; a cancel before the first part keeps none.
            if (checkPlayable(reference, windows, 135, true) || checkPlayable(reference, windows, 1, false)) return 1;
        } else if (mode == "missing") {
            if (checkMissing(reference, windows)) return 1;
        } else if (mode == "review") {
            if (checkReview(windows)) return 1;
        } else if (mode == "nothing") {
            if (checkNothingToWrite()) return 1;
        } else if (mode == "sent") {
            if (checkSent()) return 1;
        } else if (mode == "planted") {
            if (checkPlanted()) return 1;
        } else {
            std::fprintf(stderr, "usage: cancel_stop_check playable|missing|review|nothing|sent|planted\n");
            return 2;
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "exception: %s\n", e.what());
        return 1;
    }
    std::printf("cancel_stop_check: OK %s\n", mode.c_str());
    return 0;
}
