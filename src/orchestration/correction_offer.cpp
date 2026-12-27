// MG-2534: correction offer after a refused role result (see include/midigenesis/orchestration/correction_offer.h).
#include "midigenesis/orchestration/correction_offer.h"

#include "midigenesis/core/project.h"

namespace mg::orch {

Result<CorrectionOffer> correctionOfferFor(const IngestResult& result, std::string baseToken) {
    if (result.outcome != IngestOutcome::Quarantined)
        return Error{"orch.correction.accepted", "the result was not refused, so there is nothing to correct"};
    CorrectionOffer o;
    o.code = result.issues.empty() ? std::string("ingest.quarantined") : result.issues.front().code;
    o.lines = formatIngestIssueLines(result.issues);
    o.actions = {"ask_again", "edit_by_hand", "discard"};
    o.baseToken = std::move(baseToken);
    std::string joined;
    for (std::size_t i = 0; i < o.lines.size(); ++i) joined += (i ? "\n" : "") + o.lines[i];
    o.resultHash = sha256Hex(joined);
    return o;
}

Result<std::string> askAgainRequest(const CorrectionOffer& offer, const TaskActor& actor, std::string_view headToken, bool decided) {
    if (decided) return Error{"orch.correction.decided", "this offer was already decided"};
    if (actor.kind != TaskActorKind::User) return Error{"orch.correction.not_permitted", "only the person may ask again"};
    if (headToken != offer.baseToken)
        return Error{"ws.service.stale", "the song has changed since this result; edit by hand or discard it"};
    std::string text = "Your previous answer was refused for these reasons. Answer the same task again without them:";
    for (const auto& l : offer.lines) text += "\n- " + l;
    return text;
}

}  // namespace mg::orch
