#pragma once
// MG-2534 (extends MG-489): after a role result is refused, the person is offered a way forward: the typed code, the
// fixed issue lines (product text, never the model's text) and three actions: ask again with the issue lines (a new
// role request on the same task and base, which the caller hands to the ordinary consented send path, recorded before
// it is sent), edit by hand, or discard. Building an offer or the ask-again text writes nothing and sends nothing; only
// the person may ask again, and only while the song's head is still the result's base. Never stored. Qt-free.
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/orchestration/task_lifecycle.h"

namespace mg::orch {

struct CorrectionOffer {
    std::string code;                      // the first issue's code
    std::vector<std::string> lines;        // formatIngestIssueLines (at most kIssueLineLimit)
    std::vector<std::string> actions;      // ask_again, edit_by_hand, discard
    std::string baseToken;                 // the task's base version
    std::string resultHash;                // SHA-256 hex of the lines joined by '\n'
};

// Error orch.correction.accepted: the result is not quarantined (no offer).
Result<CorrectionOffer> correctionOfferFor(const IngestResult& result, std::string baseToken);

// The text appended to the task's request when the person asks again: a fixed sentence and the issue lines.
// Errors: orch.correction.decided (the offer was already decided), orch.correction.not_permitted (an agent or the
// system), ws.service.stale (the head is no longer the offer's base). Sends nothing.
Result<std::string> askAgainRequest(const CorrectionOffer& offer, const TaskActor& actor, std::string_view headToken, bool decided);

}  // namespace mg::orch
