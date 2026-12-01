// Layered piano roll proposal overlay (MG-427). Qt-free. RED-PHASE STUB: replaced by the implementation.
#include "midigenesis/pianoroll/proposal.h"

namespace mg::roll {
std::uint64_t sceneFingerprint(const Scene&, const TimeMap*) { return 0; }
Result<ProposalDiff> diffProposal(const Composition&, const Composition&) { return ProposalDiff{}; }
std::string proposalSummary(const ProposalDiff&) { return {}; }
std::vector<std::string> proposalLines(const ProposalDiff&, const Composition&, std::size_t, const LayerOrder*) { return {}; }
void appendProposalOverlay(DrawList&, const ProposalDiff&, const LayerOrder&, const Viewport&, const RenderTheme&) {}
}  // namespace mg::roll
