// MG-2519 (extends MG-462) Qt-free check of the stop decision and the variation comparison. Modes:
//   budget  (backlog.r8_246.ac01): a budget stop (or an ended brief) with an accepted plan finishes the song offline, announced.
//   stopped (backlog.r8_246.ac02): a stopped run is offered an offline finish; only the explicit choice makes it one.
//   compare (backlog.r8_246.ac03): a remote and an offline song are compared before any claim; never "equivalent".
// Synthetic inputs only: no provider is called and these fixtures are not evidence of any real run. Each mode rejects one
// planted fault: a decision reverted to the passed MG-462 behaviour, or an equivalence claim.
#include "mg_test_main.h"
#include <cstdio>
#include <array>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/orchestration/stop_finish.h"

namespace {
using namespace mg;
using namespace mg::orch;

int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

struct Expect {
    StopFinishInput in;
    std::string source;  // campaign | none (offline_finish needs a successful export, so the decision gives finishOffline)
    std::string reason;
    bool finishOffline;
    bool offer;
    std::string announcementStart;
};

using Decide = std::function<StopFinish(const StopFinishInput&)>;

// The oracle: true when the decision matches every expectation.
bool matches(const Decide& decide, const std::vector<Expect>& cases, bool report) {
    bool all = true;
    for (const auto& e : cases) {
        const StopFinish d = decide(e.in);
        const std::string name = "stop=" + e.in.stop + " brief=" + e.in.briefState + " plan=" + (e.in.planAccepted ? "1" : "0") +
                                 " choice=" + (e.in.finishOfflineChosen ? "1" : "0");
        const bool ok = d.source == e.source && d.reason == e.reason && d.finishOffline == e.finishOffline &&
                        (!d.offer.empty()) == e.offer && d.announcement.rfind(e.announcementStart, 0) == 0;
        if (!ok && report) check(false, name + " -> " + stopFinishToJson(d).dump());
        all = all && ok;
    }
    return all;
}

const std::string kBudgetWhy = "The campaign stopped because the next Claude request would pass the stop line (80% of the run allowance); ";
const std::string kFinished = "the song was finished offline from the accepted plan (S1, seed 1) without critique, revision or selection.";

std::vector<Expect> budgetCases() {
    return {
        {{"budget", "", true, false, false}, "none", "budget", true, false, kBudgetWhy + kFinished},
        {{"budget", "", false, false, false}, "none", "budget", false, false, kBudgetWhy + "no plan was accepted, so no song was made."},
        {{"budget", "", true, false, true}, "none", "budget", true, false, kBudgetWhy + kFinished},
        {{"completed", "held", true, false, false}, "none", "brief_held", true, false, "The campaign stopped because the brief is held (see held); " + kFinished},
        {{"completed", "failed", true, false, false}, "none", "brief_failed", true, false, "The campaign stopped because the brief is failed"},
        {{"completed", "abandoned", false, false, false}, "none", "brief_abandoned", false, false, "The campaign stopped because the brief is abandoned"},
        {{"completed", "decided", true, true, false}, "campaign", "", false, false, ""},
        {{"budget", "", true, true, false}, "campaign", "", false, false, ""},
        {{"persistence", "", true, false, false}, "none", "persistence", false, false, "no song yet"},
        {{"persistence", "", true, false, true}, "none", "persistence", false, false, "no song yet"},
    };
}

std::vector<Expect> stoppedCases() {
    return {
        {{"interrupted", "", true, false, false}, "none", "interrupted", false, true, "interrupted; run the same command again to resume"},
        {{"interrupted", "", false, false, false}, "none", "interrupted", false, false, "interrupted; run the same command again to resume"},
        {{"interrupted", "", true, false, true}, "none", "run_stopped", true, false, "The run was stopped and you chose to finish offline; " + kFinished},
        {{"interrupted", "", false, false, true}, "none", "run_stopped", false, false,
         "The run was stopped and you chose to finish offline; no plan was accepted, so no song was made."},
        {{"completed", "decided", true, true, true}, "campaign", "", false, false, ""},
    };
}

// The planted faults: the decision reverted to the passed MG-462 behaviour (offline continuation never chosen by the run).
StopFinish revertedBudget(const StopFinishInput& in) {
    StopFinish d = decideStopFinish(in);
    if (in.stop == "budget" && !in.exportedByCampaign) {
        d.finishOffline = false;  // MG-462 alone: the budget stop leaves no song
        d.announcement = "no song yet";
    }
    return d;
}
StopFinish revertedStopped(const StopFinishInput& in) {
    StopFinishInput plain = in;
    plain.finishOfflineChosen = false;  // the choice is ignored
    StopFinish d = decideStopFinish(plain);
    d.offer.clear();  // and never offered
    return d;
}

int budgetMode() {
    const auto cases = budgetCases();
    matches(decideStopFinish, cases, true);
    check(std::string(stopFinishToJson(decideStopFinish(cases[0].in))["finish_offline"].dump()) == "true", "json finish_offline");
    const bool caught = !matches(revertedBudget, cases, false);
    check(caught, "planted reverted budget decision rejected");
    std::printf("planted fault (MG-462 behaviour reverted: budget stop leaves no song): %s\n", caught ? "caught" : "MISSED");
    if (failures) return 1;
    std::printf("mg2519_stop_finish_check budget: OK\n");
    return 0;
}

int stoppedMode() {
    const auto cases = stoppedCases();
    matches(decideStopFinish, cases, true);
    check(decideStopFinish(cases[0].in).offer == "finish offline: run the same command again with --finish-offline yes", "offer text");
    const bool caught = !matches(revertedStopped, cases, false);
    check(caught, "planted reverted stopped-run decision rejected");
    std::printf("planted fault (MG-462 behaviour reverted: no offer, choice ignored): %s\n", caught ? "caught" : "MISSED");
    if (failures) return 1;
    std::printf("mg2519_stop_finish_check stopped: OK\n");
    return 0;
}

Track track(const std::string& name, const std::vector<std::array<int, 4>>& notes) {
    Track t;
    t.name = name;
    for (const auto& n : notes) {
        Note x;
        x.start = n[0];
        x.duration = n[1];
        x.pitch = n[2];
        x.velocity = n[3];
        t.notes.push_back(x);
    }
    return t;
}

// The comparison oracle: counts recomputed by hand for the fixtures, and the wording never claims equivalence.
bool wordingOk(const Json& j, bool same) {
    const std::string w = j["wording"].asString();
    const bool claims = w.find("is equivalent") != std::string::npos || w.find("are equivalent") != std::string::npos ||
                        w.find("same song") != std::string::npos;
    return !claims && w == (same ? kVariantSameNotes : kVariantDiffers);
}

int compareMode() {
    Composition remote, offline;
    remote.tracks = {track("Bass", {{0, 480, 36, 90}, {480, 480, 38, 90}}), track("Lead", {{0, 240, 72, 100}, {240, 240, 74, 100}, {480, 240, 76, 100}})};
    offline.tracks = {track("Lead", {{0, 240, 72, 100}, {240, 240, 74, 101}, {480, 240, 76, 100}, {720, 240, 77, 100}}),
                      track("Bass", {{0, 480, 36, 90}, {480, 480, 38, 90}}), track("Pad", {{0, 1920, 60, 70}})};
    const Json j = compareFinishVariants(remote, offline);
    const auto& t = j["tracks"].asArray();
    check(t.size() == 3, "three tracks by name");
    check(t[0]["track"].asString() == "Bass" && t[0]["shared"].asInt() == 2 && t[0]["only_remote"].asInt() == 0 && t[0]["only_offline"].asInt() == 0, "Bass");
    check(t[1]["track"].asString() == "Lead" && t[1]["remote_notes"].asInt() == 3 && t[1]["offline_notes"].asInt() == 4 &&
              t[1]["shared"].asInt() == 2 && t[1]["only_remote"].asInt() == 1 && t[1]["only_offline"].asInt() == 2, "Lead (velocity counts)");
    check(t[2]["track"].asString() == "Pad" && t[2]["remote_notes"].asInt() == 0 && t[2]["only_offline"].asInt() == 1, "Pad only offline");
    check(j["totals"]["shared"].asInt() == 4 && j["totals"]["only_remote"].asInt() == 1 && j["totals"]["only_offline"].asInt() == 3, "totals");
    check(wordingOk(j, false), "differing wording");
    const Json same = compareFinishVariants(remote, remote);
    check(same["totals"]["only_remote"].asInt() == 0 && same["totals"]["only_offline"].asInt() == 0, "same notes: zero differing");
    check(wordingOk(same, true), "same-notes wording makes no equivalence claim");
    // Planted fault: the wording claims equivalence when the notes match.
    Json planted = same;
    planted["wording"] = "The offline result is equivalent to the remote result.";
    const bool caught = !wordingOk(planted, true);
    check(caught, "planted equivalence wording rejected");
    std::printf("planted fault (equivalence claimed): %s\n", caught ? "caught" : "MISSED");
    if (failures) return 1;
    std::printf("mg2519_stop_finish_check compare: OK\n");
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(mg2519_stop_finish_check, int argc, char** argv) {
    const std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "budget") return budgetMode();
    if (mode == "stopped") return stoppedMode();
    if (mode == "compare") return compareMode();
    std::printf("usage: mg2519_stop_finish_check budget|stopped|compare\n");
    return 2;
}
