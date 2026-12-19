// MG-1637: one person commit that adds a reference licence declaration (see the header).
#include "midigenesis/workspace/reference_licence.h"

#include "midigenesis/workspace/envelope.h"

namespace mg::ws {

Result<CommitResult> declareReferenceLicence(WorkspaceService& svc, std::string_view branch, const std::string& baseToken,
                                             const LicenceDeclaration& declaration, const Actor& person) {
    using R = Result<CommitResult>;
    if (person.kind != ActorKind::User)
        return R::fail("ws.licence.not_permitted", "only the person declares a reference licence; nothing was stored");
    auto head = svc.snapshot(branch);
    if (!head.ok()) return head.error();
    auto score = withLicenceDeclaration(head->envelope.score, declaration);
    if (!score.ok()) return score.error();
    RevisionEnvelope next = head->envelope;  // the music is unchanged, so the plan state and locks stay as they are
    next.score = std::move(score).take();
    if (auto v = validateEnvelope(next); !v.ok()) return v.error();
    ChangeRequest request;
    request.branch = head->branch.id.str();
    request.baseToken = baseToken;
    request.proposed = std::move(next);
    request.kind = ChangeKind::ManualEdit;
    request.reason = "declare reference licence";
    return svc.commit(request, person);
}

}  // namespace mg::ws
