#pragma once
// MG-2870: records of `studio song create` and `studio song status`: the launch prerequisites a plan request needs (listed by a
// dry run and by a consent or budget refusal), the plan refused after its one repair turn (re-opened at the located MGL error)
// and the flow work kept on the draft branch. Qt-free; builds JSON only, sends nothing.
#include <string>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/llm_song_plan.h"

namespace mg::studio {

// [brief, provider, consent, budget], each {name, status ok | refused | not_checked, detail}. `refusedAt`: "" (all passed),
// "consent" or "budget". MG-1379: the refused item also has `reason_code` = `reasonCode` (the envelope's error.code, copied
// from the refusal the provider dispatch returned) when it is non-empty; ok and not_checked items never carry one.
// `briefSaved` false: the launch was refused before a draft existed, so nothing was saved.
Json launchPrerequisites(const std::string& providerName, const std::string& refusedAt, const std::string& reasonCode = "",
                         bool briefSaved = true);
// {attempt, text_sha256, lines, located {code, where, message}, reasons, repair_turns_used, repair_limit}.
Json refusedPlanJson(const orch::LlmPlanOutcome& outcome, int repairTurnsUsed);
// {draft, steps (brief .. reached), revision}.
Json retainedJson(const std::string& draft, const std::string& reached, const std::string& headRevision);

}  // namespace mg::studio
