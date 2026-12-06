// MG-765 (R6-101): album sequencing with relation objectives and an exact permutation baseline (see the header).
// Qt-free, offline, deterministic.
#include "midigenesis/analysis/album_sequence.h"

namespace mg::analysis {

Result<SeqReport> albumSequence(const std::vector<SeqTrack>&, const album::RelationPlan&, const ProfileScorer*,
                                const SeqOptions&) {
    return Result<SeqReport>::fail("ws.album.sequence", "not implemented");  // T003 stub, replaced in T007
}

Json albumSequenceJson(const SeqReport&) { return Json::object(); }

}  // namespace mg::analysis
