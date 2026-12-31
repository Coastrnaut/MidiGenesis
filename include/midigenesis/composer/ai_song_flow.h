#pragma once
// AI song creation flow (MG-592, Round 4): the Qt-free part of the guided flow "Compose with AI" (brief, LLM plan,
// plan review, full-song generation through the roles, approval). Contract:
// specs/592-mg-592-ai-song-creation-flow/contracts/ai-song-flow.md.
// - The flow keeps no state of its own: flowSnapshot() derives the step from the durable records it was built on (the
//   MG-447 brief draft, the MG-593 plan attempts and their adoption), so reopening a song shows the step its saved work
//   reached and never contacts a provider.
// - generationPlanText() turns the reviewed (possibly edited) plan back into the MGL plan the roles generate from: the
//   proposed MGL with the person's title, key, tempo, metre and sections; it must validate (mgl::checkPlan), otherwise
//   the reasons are returned and nothing is generated.
// - MG-3986: an edited key or section name is used in full or refused; a renamed section keeps its details and its tracks.
// Part of mg_core: no Qt, no network.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/mgl/ast.h"
#include "midigenesis/orchestration/llm_song_plan.h"
#include "midigenesis/orchestration/plan_editing.h"
#include "midigenesis/workspace/service.h"

namespace mg::composer {

enum class AiFlowStep { Brief, Plan, Review, Generate, Approve };
inline constexpr int kAiFlowStepCount = 5;
std::string_view aiFlowStepName(AiFlowStep s);   // brief | plan | review | generate | approve
std::string_view aiFlowStepLabel(AiFlowStep s);  // Brief | AI plan | Plan review | Generate the song | Approve
int aiFlowStepNumber(AiFlowStep s);              // 1..5

struct AiFlowSnapshot {
    AiFlowStep step = AiFlowStep::Brief;
    bool briefSaved = false;
    std::optional<orch::PlanAttemptView> latest;  // newest plan attempt (any status)
    std::string note;  // plain sentence for the status line (e.g. an uncertain request)
};
// MG-1982: what a person should know before approving a stored plan, and what they can do about it: the plan has no notes or a
// section without notes, parts of the brief it left out, statements a repair removed. "" when there is nothing to say.
// A changed tempo or metre is not named here: orch::divergenceText says it beside this note.
std::string planReviewNote(const std::vector<mgl::SongFlag>& flags, const std::vector<orch::PlanPart>& translation,
                           const orch::PlanRepairReport& repair);

// Errors: ws.store.*, composer.brief.stored.
Result<AiFlowSnapshot> flowSnapshot(ws::WorkspaceService& song, std::string_view branch);

// MG-4871: what the song's records, apart from the planner's own marks, tell about the generation of an approved plan.
//   Ran      the composer's record of a run names the plan's session, in any state (done, interrupted, running), or the command line's
//            record names it with the version it made. A record of a start that was refused ("never_ran") is no run.
//   Unclear  no such record, but the approval is of an earlier version, which didn't note every run (PlanAttemptView::runsNoted), or a
//            composer session stored changes after the approval, or the records can't be read.
//   None     nothing of the kind: the generation has not started.
// Read only. The newest record of a branch counts, as one is kept for each branch.
inline constexpr const char* kRunRecordDraftKey = "composer.resume";  // MG-611: written by the composer session
enum class PlanRunTrace { None, Unclear, Ran };
PlanRunTrace planRunTrace(ws::WorkspaceService& song, const orch::PlanAttemptView& approved);

// MG-3775: one row per section of an adopted plan and where it stands in its guided session (read only, nothing sent).
// The section's tasks are the session's section tasks whose bar range overlaps it (song-wide tasks are left out). State,
// first match: plan not approved | waiting for your approval (a task waits for the person's decision) | needs attention
// (failed, cancelled, interrupted or uncertain) | approved (every task succeeded: in a guided session only after the
// person's approval) | not finished | no section work (no task). `session` null: every section "not finished" unless
// the plan is not approved.
inline constexpr const char* kSectionPlanNotApproved = "plan not approved";
inline constexpr const char* kSectionWaiting = "waiting for your approval";
inline constexpr const char* kSectionAttention = "needs attention";
inline constexpr const char* kSectionApproved = "approved";
inline constexpr const char* kSectionNotFinished = "not finished";
inline constexpr const char* kSectionNoWork = "no section work";
struct PlanSectionState {
    std::string label;
    int fromBar = 1, toBar = 1;  // 1-based inclusive
    std::string state;
    bool operator==(const PlanSectionState&) const = default;
};
std::vector<PlanSectionState> planSectionStates(const orch::PlanDraft& plan, const orch::SessionView* session, bool planApproved);

using orch::planKeyFromText;  // MG-3986: a key text of the plan editor or of a brief file
// MG-3986: a section name a plan can have, made from `wanted` ("my verse" -> my_verse), and none of `taken` (capitals ignored).
std::string allowedSectionName(std::string_view wanted, const std::vector<std::string>& taken = {});

// Which section of the proposed plan a row of `reviewed` stands for: the one named by PlanSection::from, else the one with its
// label if no other row has it; other rows are new (name and bars only). Tracks follow a rename.
// Errors: composer.flow.mgl (the proposed MGL no longer loads), composer.flow.key, composer.flow.section (equal, empty or
// impossible names), composer.flow.plan (the edited plan does not validate; message lists the first reason codes).
Result<std::string> generationPlanText(std::string_view proposedMgl, const orch::PlanDraft& reviewed);
// MG-3987: the keys of planDraftToJson that generationPlanText doesn't read ("brief.mood", "songKinds"), in the order of the Plan
// editor. A new field of the draft either acts there or belongs in this list. (layers and tuning come from the AI's plan.)
const std::vector<std::string>& planFieldsWithoutEffect();
// Those of them that differ between two drafts.
std::vector<std::string> changedWithoutEffect(const orch::PlanDraft& from, const orch::PlanDraft& now);

// MG-4043: the plan that the built-in planner makes from the brief, as the roles would generate from it. Only for looking ahead
// before a plan is paid for; never stored or shown. "" when it cannot plan this brief.
std::string standInPlanText(const orch::PlanDraft& base);

}  // namespace mg::composer
