// MG-2648 (extends MG-678): backlog.r8_375.ac01..ac04. ac01: the plan precheck's step allowance and wait bound, each
// computed and refused on its own beside the share, invalid bounds refused, the retry-wait worst case shown only, late
// cancels marked, counted and charged, and the MG-678 JSON unchanged without bounds. ac02: the section-order finding of
// the requested-form check. ac03: the fixed scope statements. ac04: stop reasons counted per call class. Scripted mock
// provider and fake clock, planted songs; Qt-free, offline, 0 USD.
#include "mg_test_main.h"

#include <cstdio>
#include <string>
#include <vector>

#include "budget_mock.h"
#include "midigenesis/analysis/brief_adherence.h"

using namespace mg;
using namespace mg::r6budget;

#define FX_CHECK(x) do { if (!(x)) { std::printf("budget_form_ext_check: FAIL %s (line %d)\n", #x, __LINE__); return 1; } } while (0)

namespace {
std::vector<ai::StructuredRequest> plan(int calls) {
    std::vector<ai::StructuredRequest> p;
    for (int i = 0; i < calls; ++i) p.push_back(request("lead_composer"));
    return p;
}
const ai::BudgetTotals kNone{};

std::string codes(const ai::PlanPrecheck& p) {
    std::string s;
    for (const auto& c : p.failedChecks()) s += (s.empty() ? "" : ",") + c;
    return s;
}

int ac01() {
    ai::BudgetLimits limits;
    limits.maxRequests = 10;  // share 10 for 1 role
    limits.requestsPerMinute = 6;  // one call every 10 000 ms
    limits.maxRateLimitRetries = 2;
    limits.maxRetryWaitMs = 1000;
    const std::string model = "mock-model";
    // Steps alone over: allowance 4, plan 5 (share and wait fine).
    {
        ai::PlanBounds b;
        b.stepAllowance = 4;
        b.maxWaitMs = 100000;
        auto r = ai::precheckPlanBudget(plan(5), 1, limits, kNone, prices(), model, b);
        FX_CHECK(r.ok());
        const auto& p = r.value();
        std::printf("steps over: %s\n", p.toJson().dump().c_str());
        FX_CHECK(!p.admitted() && codes(p) == "budget.plan_over_steps");
        FX_CHECK(p.steps && p.steps->allowance == 4 && p.steps->calls == 5 && p.steps->withRetries == 15 && p.steps->over);
        FX_CHECK(p.wait && !p.wait->over && p.wait->paceWaitMs == 40000);
        const Status g = ai::planPrecheckGate(p);
        FX_CHECK(!g.ok() && g.error().code == "budget.plan_over_steps");
        FX_CHECK(g.error().message == "plan over the step allowance (allowance 4, plan 5); nothing was sent");
    }
    // Wait alone over: rpm 6, bound 30 000, 5 calls -> pace wait 40 000.
    {
        ai::PlanBounds b;
        b.maxWaitMs = 30000;
        auto r = ai::precheckPlanBudget(plan(5), 1, limits, kNone, prices(), model, b);
        FX_CHECK(r.ok());
        const auto& p = r.value();
        FX_CHECK(!p.steps && p.wait && p.wait->boundMs == 30000 && p.wait->paceWaitMs == 40000 && p.wait->over);
        FX_CHECK(p.wait->retryWaitWorstMs == 5 * 2 * 1000 && p.wait->mayExceed);
        FX_CHECK(codes(p) == "budget.plan_wait_over_bound");
        const Status g = ai::planPrecheckGate(p);
        FX_CHECK(!g.ok() && g.error().code == "budget.plan_wait_over_bound");
        std::printf("wait over: %s\n", g.error().message.c_str());
        FX_CHECK(g.error().message == "plan waits longer than allowed (bound 30000 ms, pace wait 40000 ms); nothing was sent");
    }
    // All three over: the gate code is the share's, the message names all three.
    {
        ai::BudgetLimits l = limits;
        l.maxRequests = 5;
        ai::PlanBounds b;
        b.stepAllowance = 4;
        b.maxWaitMs = 30000;
        auto r = ai::precheckPlanBudget(plan(6), 1, l, kNone, prices(), model, b);
        FX_CHECK(r.ok());
        FX_CHECK(codes(r.value()) == "budget.plan_over_share,budget.plan_over_steps,budget.plan_wait_over_bound");
        const Status g = ai::planPrecheckGate(r.value());
        std::printf("all over: %s\n", g.error().message.c_str());
        FX_CHECK(g.error().code == "budget.plan_over_share");
        FX_CHECK(g.error().message ==
                 "plan over the role's share: requests (share 5, plan 6); plan over the step allowance (allowance 4, plan 6); plan waits "
                 "longer than allowed (bound 30000 ms, pace wait 50000 ms); nothing was sent");
    }
    // All within; may_exceed is shown without a refusal (pace 20 000 + retry worst 6 000 > bound 25 000).
    {
        ai::PlanBounds b;
        b.stepAllowance = 3;
        b.maxWaitMs = 25000;
        auto r = ai::precheckPlanBudget(plan(3), 1, limits, kNone, prices(), model, b);
        FX_CHECK(r.ok() && r.value().admitted() && r.value().failedChecks().empty());
        FX_CHECK(r.value().wait->paceWaitMs == 20000 && !r.value().wait->over && r.value().wait->mayExceed);
        FX_CHECK(ai::planPrecheckGate(r.value()).ok());
        // Pace off: no pace wait; a plan of one call never waits; a zero-call plan is admitted by every check.
        ai::BudgetLimits off = limits;
        off.requestsPerMinute = 0;
        auto o = ai::precheckPlanBudget(plan(3), 1, off, kNone, prices(), model, b);
        FX_CHECK(o.ok() && o.value().wait->paceWaitMs == 0 && o.value().admitted());
        auto one = ai::precheckPlanBudget(plan(1), 1, limits, kNone, prices(), model, b);
        FX_CHECK(one.ok() && one.value().wait->paceWaitMs == 0 && one.value().admitted());
        auto zero = ai::precheckPlanBudget({}, 1, limits, kNone, prices(), model, b);
        FX_CHECK(zero.ok() && zero.value().admitted());
        // Allowance 0 and bound 0: no step or wait line (old route).
        ai::PlanBounds z;
        z.stepAllowance = 0;
        z.maxWaitMs = 0;
        auto n = ai::precheckPlanBudget(plan(50), 1, ai::BudgetLimits{}, kNone, prices(), model, z);
        FX_CHECK(n.ok() && !n.value().steps && !n.value().wait && n.value().admitted());
    }
    // Invalid bounds.
    {
        ai::PlanBounds neg;
        neg.stepAllowance = -1;
        auto a = ai::precheckPlanBudget(plan(2), 1, limits, kNone, prices(), model, neg);
        FX_CHECK(!a.ok() && a.error().code == "budget.plan_invalid");
        for (std::int64_t bad : {std::int64_t{-5}, std::int64_t{86400001}}) {
            ai::PlanBounds w;
            w.maxWaitMs = bad;
            auto e = ai::precheckPlanBudget(plan(2), 1, limits, kNone, prices(), model, w);
            FX_CHECK(!e.ok() && e.error().code == "budget.plan_invalid");
        }
        ai::PlanBounds day;
        day.maxWaitMs = 86400000;
        FX_CHECK(ai::precheckPlanBudget(plan(2), 1, limits, kNone, prices(), model, day).ok());
    }
    // Empty bounds: the MG-678 JSON, byte for byte; planted fault: writing the MG-2648 keys without bounds is caught.
    {
        auto old = ai::precheckPlanBudget(plan(3), 1, limits, kNone, prices(), model);
        auto ext = ai::precheckPlanBudget(plan(3), 1, limits, kNone, prices(), model, ai::PlanBounds{});
        FX_CHECK(old.ok() && ext.ok());
        FX_CHECK(old.value().toJson().dump() == ext.value().toJson().dump());
        FX_CHECK(!old.value().toJson().contains("late_cancelled"));
        ai::PlanPrecheck planted = ext.value();
        planted.bounded = true;
        const bool caught = planted.toJson().dump() != old.value().toJson().dump();
        std::printf("planted fault (MG-2648 keys written without bounds): %s\n", caught ? "caught" : "MISSED");
        FX_CHECK(caught);
    }
    // Late cancel: a sent request cancelled in flight is marked, counted and charged at its worst case; a cancel
    // before sending counts nothing. The precheck reports the count when bounded.
    {
        ai::StructuredResponse inFlight =
            failReply(ai::makeFailure(ai::FailureKind::Cancelled, "provider.cancelled", "cancelled while waiting for the answer"));
        ai::ScriptedModelProvider mock("mock", caps(), {okReply(), inFlight});
        FakeClock clock;
        ai::BudgetedProvider b(mock, ai::BudgetLimits{}, prices(), {}, &clock);
        FX_CHECK(b.send(request("critic")).ok);
        const auto r = b.send(request("critic", 200));
        FX_CHECK(!r.ok && r.failure.kind == ai::FailureKind::Cancelled);
        const auto& late = b.ledger().attempts().back();
        FX_CHECK(late.sent && late.lateCancel && late.chargedOutput == 200);
        b.cancel();
        const auto pre = b.send(request("critic"));
        FX_CHECK(!pre.ok && !b.ledger().attempts().back().sent && !b.ledger().attempts().back().lateCancel);
        FX_CHECK(b.ledger().totals().lateCancelledAttempts == 1 && b.ledger().totals().requestsSent == 2);
        FX_CHECK(b.ledger().totals().outputTokens == 50 + 200);
        ai::PlanBounds bounds;
        bounds.stepAllowance = 5;
        auto p = b.precheckPlan(plan(2), 1, bounds);
        FX_CHECK(p.ok() && p.value().lateCancelled == 1 && p.value().toJson()["late_cancelled"].asInt() == 1);
        FX_CHECK(mock.calls() == 2);  // the prechecks sent nothing
    }
    return 0;
}

const char* kSong =
    "MGL 1\nCOMPOSITION \"Order\"\nKEY C_MAJOR\nTEMPO 100\nMETER 4/4\n"
    "SECTION Verse 8 BARS { TYPE VERSE; ENERGY 0.5 }\nSECTION Chorus 8 BARS { TYPE CHORUS; ENERGY 0.8 }\n"
    "SECTION Verse2 8 BARS { TYPE VERSE; ENERGY 0.5 }\nSECTION Chorus2 8 BARS { TYPE CHORUS; ENERGY 0.8 }\n"
    "HARMONY main { C | F | G | C | Am | F | G | C }\n"
    "TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }\nTRACK KEYS { ENGINE comp_block; ROLE PIANO }\n";

analysis::AdherenceTargets brief(std::vector<std::string> labels) {
    analysis::AdherenceTargets t;
    t.source = "brief_targets";
    t.tempo = 100;
    t.lengthBars = 32;
    std::vector<analysis::SectionTarget> s;
    for (auto& l : labels) s.push_back({l, 8});
    t.sections = std::move(s);
    return t;
}

int ac02(const Composition& song) {
    const auto vcvc = brief({"verse", "chorus", "verse", "chorus"});
    // The song as written: order delivered, complete.
    {
        auto r = analysis::checkRequestedForm(vcvc, song, true);
        FX_CHECK(r.ok());
        FX_CHECK(r.value().status == "complete" && r.value().sectionOrder.status == "delivered" && r.value().firstDifference == 0);
    }
    // Swapped: incomplete, only order flagged, first difference 1.
    {
        Composition swapped = song;
        for (auto& s : swapped.sections) s.label = s.label == "Verse" ? "Chorus" : "Verse";
        auto r = analysis::checkRequestedForm(vcvc, swapped, true);
        FX_CHECK(r.ok());
        const auto& f = r.value();
        std::printf("swapped: %s\n", f.toJson().dump().c_str());
        FX_CHECK(f.status == "incomplete");
        FX_CHECK(f.fields.size() == 3);
        for (const auto& x : f.fields) FX_CHECK(x.status == "delivered");
        FX_CHECK(f.sectionOrder.status == "missing" && f.firstDifference == 1);
        FX_CHECK(f.sectionOrder.requested == "verse,chorus,verse,chorus" && f.sectionOrder.delivered == "chorus,verse,chorus,verse");
        FX_CHECK(f.missing() == std::vector<std::string>{"section_order"});
        // Planted fault: the MG-678 rule alone (the three fields) reads the swapped song as complete; the finding does not.
        bool fieldsOnlyComplete = true;
        for (const auto& x : f.fields) fieldsOnlyComplete = fieldsOnlyComplete && x.status != "missing";
        const bool caught = fieldsOnlyComplete && f.status == "incomplete";
        std::printf("planted fault (a swapped section order read as a complete form): %s\n", caught ? "caught" : "MISSED");
        FX_CHECK(caught);
    }
    // Case and surrounding-space variants: delivered.
    {
        auto r = analysis::checkRequestedForm(brief({" VERSE ", "Chorus  ", "  verse", "CHORUS"}), song, true);
        FX_CHECK(r.ok() && r.value().sectionOrder.status == "delivered" && r.value().status == "complete");
    }
    // Unlabelled brief: not_stated, never incomplete (the swapped song included).
    {
        Composition swapped = song;
        for (auto& s : swapped.sections) s.label = s.label == "Verse" ? "Chorus" : "Verse";
        auto r = analysis::checkRequestedForm(brief({"", " ", "", ""}), swapped, true);
        FX_CHECK(r.ok() && r.value().sectionOrder.status == "not_stated" && r.value().status == "complete");
    }
    // Shorter delivered song with a matching prefix: order delivered, sections missing.
    {
        Composition shorter = song;
        shorter.sections.resize(2);
        auto r = analysis::checkRequestedForm(vcvc, shorter, true);
        FX_CHECK(r.ok());
        FX_CHECK(r.value().sectionOrder.status == "delivered" && r.value().fields[0].status == "missing" && r.value().status == "incomplete");
    }
    // not_checked: order not_stated.
    {
        auto r = analysis::checkRequestedForm(vcvc, song, false, "max_tokens");
        FX_CHECK(r.ok() && r.value().status == "not_checked" && r.value().sectionOrder.status == "not_stated");
    }
    return 0;
}

int ac03(const Composition& song) {
    const auto vcvc = brief({"verse", "chorus", "verse", "chorus"});
    Composition swapped = song;
    for (auto& s : swapped.sections) s.label = s.label == "Verse" ? "Chorus" : "Verse";
    const std::string wantScope =
        R"({"checks":["sections","section_order","length","tempo"],"not_established":["human_referenced_soft_bands","genre_soft_ranges","musical_quality"]})";
    struct Case {
        const char* name;
        Result<analysis::RequestedForm> r;
    };
    std::vector<Case> cases;
    cases.push_back({"complete", analysis::checkRequestedForm(vcvc, song, true)});
    cases.push_back({"incomplete", analysis::checkRequestedForm(vcvc, swapped, true)});
    cases.push_back({"not_checked", analysis::checkRequestedForm(vcvc, song, false)});
    for (auto& c : cases) {
        FX_CHECK(c.r.ok());
        FX_CHECK(c.r.value().status == c.name);
        const std::string scope = c.r.value().toJson()["scope"].dump();
        std::printf("%s scope: %s\n", c.name, scope.c_str());
        FX_CHECK(scope == wantScope);
    }
    ai::BudgetLedger empty;
    FX_CHECK(empty.capHitsJson().dump() == "{}");
    FX_CHECK(empty.countersJson().dump() == R"({"cap_hits":{},"scope":{"counts":"events","not_established":["musical_quality"]},"stops":{}})");
    return 0;
}

ai::StructuredResponse stopped(ai::StopReason s) {
    auto r = okReply();
    r.stopReason = s;
    return r;
}

int ac04() {
    // 10 critic replies, 3 stopped at max tokens.
    {
        std::vector<ai::StructuredResponse> script;
        for (int i = 0; i < 10; ++i) script.push_back(stopped(i % 3 == 0 && i < 9 ? ai::StopReason::MaxTokens : ai::StopReason::EndTurn));
        ai::ScriptedModelProvider mock("mock", caps(), script);
        FakeClock clock;
        ai::BudgetedProvider b(mock, ai::BudgetLimits{}, prices(), {}, &clock);
        for (int i = 0; i < 10; ++i) FX_CHECK(b.send(request("critic")).ok);
        const auto& c = b.ledger().stopCounts().at("critic");
        std::printf("critic: sent %d max_tokens %d stop_unknown %d\n", c.sent, c.maxTokens, c.stopUnknown);
        FX_CHECK(c.sent == 10 && c.maxTokens == 3 && c.stopUnknown == 0);
        FX_CHECK(b.ledger().stopCounts().size() == 1);
    }
    // A refused-before-send attempt is counted nowhere; no stop reason is stop_unknown; unlabelled class.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {stopped(ai::StopReason::None)});
        ai::BudgetLimits l;
        l.maxRequests = 1;
        FakeClock clock;
        ai::BudgetedProvider b(mock, l, prices(), {}, &clock);
        FX_CHECK(b.send(request("")).ok);
        FX_CHECK(!b.send(request("")).ok);  // refused before send (request limit)
        FX_CHECK(mock.calls() == 1);
        const auto& c = b.ledger().stopCounts().at("unlabelled");
        FX_CHECK(c.sent == 1 && c.stopUnknown == 1 && c.maxTokens == 0);
    }
    // A cap hit that is also truncated: both counters.
    {
        ai::ScriptedModelProvider mock("mock", caps(), {stopped(ai::StopReason::MaxTokens)});
        ai::BudgetLimits l;
        l.maxOutputTokens = 100;
        FakeClock clock;
        ai::BudgetedProvider b(mock, l, prices(), [](const ai::OverCapRequest&) { return true; }, &clock);
        FX_CHECK(b.send(request("critic", 500)).ok);
        FX_CHECK(b.ledger().capHits().at("critic").at("output_tokens").approved == 1);
        FX_CHECK(b.ledger().stopCounts().at("critic").maxTokens == 1);
        const std::string j = b.ledger().countersJson().dump();
        std::printf("counters: %s\n", j.c_str());
        FX_CHECK(j.find(R"("stops":{"critic":{"max_tokens":1,"sent":1,"stop_unknown":0}})") != std::string::npos);
    }
    return 0;
}
}  // namespace

MG_TEST_MAIN_ARGS(budget_form_ext_check, int argc, char** argv) {
    const std::string which = argc > 1 ? argv[1] : "";
    int rc = 2;
    if (which == "ac01") rc = ac01();
    else if (which == "ac04") rc = ac04();
    else if (which == "ac02" || which == "ac03") {
        auto p = analysis::instrumentPlanFromMgl(kSong);
        if (!p.ok()) {
            std::printf("budget_form_ext_check: FAIL the planted song does not compile: %s\n", p.error().message.c_str());
            return 1;
        }
        // A plan needs a name of its own for every section; the song under test repeats its two labels.
        Composition song = p.value().realised;
        FX_CHECK(song.sections.size() == 4);
        for (std::size_t i = 0; i < song.sections.size(); ++i) song.sections[i].label = i % 2 ? "Chorus" : "Verse";
        rc = which == "ac02" ? ac02(song) : ac03(song);
    } else {
        std::printf("usage: budget_form_ext_check ac01|ac02|ac03|ac04\n");
    }
    if (rc == 0) std::printf("budget_form_ext_check: OK\n");
    return rc;
}
