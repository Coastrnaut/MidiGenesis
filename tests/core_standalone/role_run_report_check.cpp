// MG-2826 Qt-free check (core.role_run_report): the role run summary of a session whose bass role is cut at the output limit
// says "bass: truncated, fallback used" and all_roles_model_written=false; the work record classes every runnable role as
// requested or optional; two runs of the same request at two session output limits join their truncated roles with the
// notes their approved results changed, counted again here independently; planted pairs are refused.
// Scripted mock providers only (protocol tests, not real models); nothing is sent.
#include "mg_test_main.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/mgl/compiler.h"
#include "midigenesis/mgl/parser.h"
#include "midigenesis/orchestration/coordinator.h"
#include "midigenesis/orchestration/role_run_report.h"
#include "midigenesis/orchestration/specialist_stage.h"
#include "midigenesis/orchestration/state.h"

using namespace mg;
using namespace mg::orch;

namespace {
int failures = 0;
void check(bool ok, const std::string& what) {
    if (!ok) {
        std::printf("FAIL %s\n", what.c_str());
        ++failures;
    }
}

const char* kAnswer = R"j({"commentary":"mock commentary (scripted, not a real model)"})j";
constexpr int kAnswerTokens = 100;  // every scripted answer uses this many output tokens

// Answers every request; `cutRole`'s first request stops at max_tokens with half an answer; any request whose output limit
// is below kAnswerTokens stops there too (as a provider at that limit would).
class ReportMock : public ai::ModelProvider {
public:
    std::string name() const override { return "role-run-report-mock"; }
    bool isMock() const override { return true; }
    ai::ProviderCapabilities capabilities() const override { return ai::claudeCapabilities(); }
    ai::StructuredResponse send(const ai::StructuredRequest& req) override {
        // The generation specialists' requests carry no role label; they are known by their system prompt's opening.
        const bool mine = !cutRole.empty() && (req.role == cutRole || (req.role.empty() && !cutPrompt.empty() && req.system.rfind(cutPrompt, 0) == 0));
        const int n = mine ? ++cutSeen : 0;
        ++byRole[req.role];
        ai::StructuredResponse r;
        r.ok = true;
        r.providerName = name();
        r.isMock = true;
        const bool cut = (mine && n == 1) || (req.maxTokens > 0 && req.maxTokens < kAnswerTokens);
        if (cut) {
            r.text = std::string(kAnswer).substr(0, 20);
            r.stopReason = ai::StopReason::MaxTokens;
            r.stopReasonRaw = "max_tokens";
            r.usage = {50, req.maxTokens > 0 && req.maxTokens < kAnswerTokens ? req.maxTokens : kAnswerTokens, 0, 0, true};
            return r;
        }
        r.text = kAnswer;
        r.stopReason = ai::StopReason::EndTurn;
        r.stopReasonRaw = "end_turn";
        r.usage = {50, kAnswerTokens, 0, 0, true};
        return r;
    }
    std::string cutRole;
    std::string cutPrompt;  // the opening of the cut role's system prompt, for requests without a role label
    int cutSeen = 0;
    std::map<std::string, int> byRole;
};

mgl::Project project() {
    mgl::Project p;
    auto parsed = mgl::parseText(
        "MGL 1\nCOMPOSITION \"Run report check\"\nPPQ 96\nTEMPO 110\nKEY A_MINOR\nMETER 4/4\n"
        "SECTION VERSE 8 BARS\nSECTION CHORUS 8 BARS\nHARMONY main { Am | F | C | G }\n"
        "TRACK LEAD { ENGINE contour_arch; ROLE LEAD }\nTRACK BASS { ENGINE bass_octave; ROLE BASS }\n"
        "TRACK DRUMS { ENGINE drums_rock; ROLE DRUMS }\nTRACK PAD { ENGINE pad_voice_led; ROLE PAD }\n");
    if (!parsed.document) return p;
    p.plan = *parsed.document;
    auto compiled = mgl::compile(p.plan);
    if (compiled.composition) p.score = *compiled.composition;
    return p;
}

struct Run {
    std::vector<RoleOutcome> outcomes;
    std::map<std::string, int> byRole;  // provider requests per request role
    Composition before, after;
};

// One session (the AI song roles unless `roles` is given) at `outputLimit`; every staged proposal is then approved.
Run session(const std::string& cutRole, std::int64_t outputLimit, std::vector<std::string> roles = aiSongSessionRoles(), int maxSteps = 16) {
    ReportMock mock;
    mock.cutRole = cutRole;
    if (cutRole == "bass_specialist") mock.cutPrompt = "You are the Bass specialist role";
    auto st = CompositionState::create(project());
    Run out;
    out.before = st.state->current()->project.score;
    SessionConfig cfg;
    cfg.roles = std::move(roles);
    cfg.provider = &mock;
    cfg.seed = 7;
    cfg.budget.maxSteps = maxSteps;
    cfg.budget.providerCallsPerSession = 32;
    cfg.budget.outputTokensPerSession = outputLimit;
    Coordinator coord(*st.state, cfg);
    coord.run();
    std::set<std::string> tried;
    for (int guard = 0; guard < 128; ++guard) {
        const SessionProposal* next = nullptr;
        for (const auto& prop : coord.proposals())
            if (!prop.pendingId.empty() && !tried.count(prop.pendingId) &&
                (prop.status == ProposalStatus::Staged || prop.status == ProposalStatus::Restaged)) {
                next = &prop;
                break;
            }
        if (!next) break;
        const std::string id = next->pendingId;
        tried.insert(id);
        std::string baseRev;
        for (const auto& info : st.state->pending())
            if (info.id == id) baseRev = info.baseRevision;
        st.state->approve({id, baseRev, kUserAuthor});
        coord.refresh();
    }
    out.outcomes = coord.roleOutcomes();
    out.byRole = mock.byRole;
    out.after = st.state->current()->project.score;
    return out;
}

bool allModel(const std::vector<RoleOutcome>& os) {  // the MG-1141 rule 1 (mocks never count)
    if (os.empty()) return false;
    for (const auto& o : os)
        if (o.fallback || o.source != "model") return false;
    return true;
}

std::vector<std::string> strings(const Json& a) {
    std::vector<std::string> v;
    for (const auto& x : a.asArray()) v.push_back(x.asString());
    return v;
}

void summaryCases() {
    const Run r = session("bass_specialist", 8192);
    const Json s = roleRunSummary(r.outcomes, allModel(r.outcomes));
    int bassLines = 0;
    for (const auto& l : strings(s["lines"])) bassLines += l == "bass: truncated, fallback used" ? 1 : 0;
    check(bassLines == 1, "exactly one line 'bass: truncated, fallback used'");
    if (bassLines != 1) {
        for (const auto& [role, n] : r.byRole) std::printf("requests %s=%d\n", role.c_str(), n);
        for (const auto& o : r.outcomes)
            std::printf("outcome %s source=%s calls=%d truncated=%d fallback=%d code=%s\n", o.role.c_str(), o.source.c_str(), o.calls,
                        o.truncatedResponses, o.fallback ? 1 : 0, o.fallbackReasonCode.c_str());
    }
    const std::string text = s["text"].asString();
    const std::string end = "all_roles_model_written=false";
    check(text.size() >= end.size() && text.compare(text.size() - end.size(), end.size(), end) == 0, "text ends with the false aggregate");
    check(text.find("bass: truncated, fallback used; ") != std::string::npos, "text names the bass role, its reason and the fallback");
    check(!s["all_roles_model_written"].asBool(), "aggregate false");
    check(s["lines"].asArray().size() == r.outcomes.size(), "one line per outcome");
    std::printf("summary: %s\n", text.c_str());
    // Line kinds.
    RoleOutcome m;
    m.role = "lead_composer";
    m.source = "model";
    check(roleOutcomeLine(m) == "lead_composer: model-written", "model line");
    m.source = "mock";
    check(roleOutcomeLine(m) == "lead_composer: mock", "mock line");
    m.source = "offline";
    check(roleOutcomeLine(m) == "lead_composer: offline", "offline line");
    m.fallback = true;
    m.fallbackReasonCode = "refused";
    m.role = "melody_specialist";
    check(roleOutcomeLine(m) == "melody: refused, fallback used", "refusal line");
    m.fallbackReasonCode.clear();
    check(roleOutcomeLine(m) == "melody: fallback, fallback used", "fallback without a code");
    check(shortRoleName("reviewer") == "reviewer" && shortRoleName("_specialist") == "_specialist", "short names");
    const Json none = roleRunSummary({}, false);
    check(none["lines"].asArray().empty() && none["text"].asString() == "all_roles_model_written=false", "empty session summary");
}

void workCases() {
    const Run r = session("", 8192, {"lead_composer", "bass_specialist"});
    const Json w = roleWorkRecord({"lead_composer", "bass_specialist"}, r.outcomes);
    const auto all = coordinatorRoles();
    check(w["roles"].asArray().size() == all.size(), "every runnable role classed");
    std::map<std::string, Json> byRole;
    for (const auto& row : w["roles"].asArray()) byRole[row["role"].asString()] = row;
    check(byRole["bass_specialist"]["class"].asString() == "requested", "a listed role is requested");
    check(byRole[kReviewerRole]["class"].asString() == "requested", "the review step is requested");
    check(byRole["melody_specialist"]["class"].asString() == "optional", "an unlisted role is optional");
    const auto skipped = strings(w["optional_skipped"]);
    check(std::find(skipped.begin(), skipped.end(), "melody_specialist") != skipped.end(), "the unlisted role is recorded as skipped");
    std::size_t optional = 0, optionalRan = 0;
    for (const auto& row : w["roles"].asArray())
        if (row["class"].asString() == "optional") {
            ++optional;
            optionalRan += row["ran"].asBool() ? 1 : 0;
        }
    check(skipped.size() + optionalRan == optional, "optional skipped plus optional run equals the optional count");
    // A requested role not run: the step limit stops the session after one step.
    const Run one = session("", 8192, aiSongSessionRoles(), 1);
    const Json w1 = roleWorkRecord(aiSongSessionRoles(), one.outcomes);
    check(!w1["requested_not_run"].asArray().empty(), "the step limit leaves requested roles not run");
}

using Key = std::tuple<std::string, int, Tick, Tick, int>;
std::map<Key, int> count(const Composition& c) {
    std::map<Key, int> m;
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes) ++m[{t.name, n.pitch, n.start, n.duration, n.velocity}];
    return m;
}
// Independent count of notes only in `a` (with multiplicity).
std::int64_t onlyIn(const std::map<Key, int>& a, const std::map<Key, int>& b) {
    std::int64_t n = 0;
    for (const auto& [k, v] : a) {
        const auto it = b.find(k);
        n += std::max(0, v - (it == b.end() ? 0 : it->second));
    }
    return n;
}

void pairedCases() {
    const Run hi = session("", 8192);
    const Run lo = session("", 250);
    LimitArm a{8192, "req-1", hi.outcomes, hi.after}, b{250, "req-1", lo.outcomes, lo.after};
    const auto cmp = pairedLimitComparison(hi.before, a, b);
    check(cmp.ok(), "the pair is compared");
    if (!cmp.ok()) return;
    const auto& arms = cmp.value()["arms"].asArray();
    check(arms.size() == 2 && arms[0]["output_limit"].asInt() == 250, "the smaller limit first");
    check(!arms[0]["truncated_roles"].asArray().empty(), "the small limit truncates roles");
    check(arms[1]["truncated_roles"].asArray().empty(), "the large limit truncates none");
    for (const auto& t : strings(arms[0]["truncated_roles"])) {
        const auto fb = strings(arms[0]["fallback_roles"]);
        check(std::find(fb.begin(), fb.end(), t) != fb.end(), "a truncated role fell back: " + t);
    }
    const auto base = count(hi.before);
    for (std::size_t i = 0; i < 2; ++i) {
        const auto after = count(i == 0 ? lo.after : hi.after);
        check(arms[i]["notes_added"].asInt() == onlyIn(after, base), "notes added equal the independent count");
        check(arms[i]["notes_removed"].asInt() == onlyIn(base, after), "notes removed equal the independent count");
        std::int64_t sumA = 0, sumR = 0;
        for (const auto& row : arms[i]["by_track"].asArray()) {
            sumA += row["added"].asInt();
            sumR += row["removed"].asInt();
        }
        check(sumA == arms[i]["notes_added"].asInt() && sumR == arms[i]["notes_removed"].asInt(), "per-track counts add up");
    }
    std::printf("paired: %s\n", cmp.value().dump().substr(0, 400).c_str());
    // Planted pairs.
    LimitArm other = b;
    other.requestHash = "req-2";
    const auto d1 = pairedLimitComparison(hi.before, a, other);
    check(!d1.ok() && d1.error().code == "orch.compare.request_differs", "different requests refused");
    LimitArm same = b;
    same.outputLimit = 8192;
    const auto d2 = pairedLimitComparison(hi.before, a, same);
    check(!d2.ok() && d2.error().code == "orch.compare.same_limit", "equal limits refused");
    LimitArm zero = b;
    zero.outputLimit = 0;
    const auto d3 = pairedLimitComparison(hi.before, a, zero);
    check(!d3.ok() && d3.error().code == "orch.compare.bad_limit", "a zero limit refused");
    // Identical songs: no change.
    LimitArm s1{100, "x", {}, hi.before}, s2{200, "x", {}, hi.before};
    const auto z = pairedLimitComparison(hi.before, s1, s2);
    check(z.ok() && z.value()["arms"].asArray()[0]["notes_added"].asInt() == 0 && z.value()["arms"].asArray()[1]["notes_removed"].asInt() == 0,
          "identical songs give zero changes");
}

}  // namespace

MG_TEST_MAIN(role_run_report_check) {
    summaryCases();
    workCases();
    pairedCases();
    if (failures) return 1;
    std::printf("role_run_report_check: OK\n");
    return 0;
}
