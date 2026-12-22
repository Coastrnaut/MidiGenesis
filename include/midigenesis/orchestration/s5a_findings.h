#pragma once
// MG-3283 (residual acceptance of MG-1196): the host's check of an S5a critic reply. A finding is presented as advice only when
// it says where (a bar or a note), why (at least one fact this run sent, and no other) and how sure (an uncertainty); every other
// finding is listed as rejected with its reasons. The frozen S5a system text (kS5aSystem) is not changed: the reply is only
// read. No Qt, no I/O. Contract: specs/3283-mg-3283-residual-acceptance-mg-1196/contracts/s5a-findings.md.
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/orchestration/prompt_kit.h"

namespace mg::orch {

struct FindingCheck {
    int index = 0;  // 0-based place in the reply's findings array
    bool accepted = false;
    // In this order: "not an object", "no bar or note", "no fact", "unknown fact <id>" (one per id), "no uncertainty".
    std::vector<std::string> reasons;
};

struct S5aFindingsCheck {
    bool present = false;  // the reply had a findings array
    int accepted = 0;
    std::vector<FindingCheck> checks;  // one per finding, in reply order
    Json rejectedJson() const;          // [{index, reasons}] of the rejected ones
};

S5aFindingsCheck checkS5aFindings(const Json& reply, const std::vector<CriticFact>& sent);

}  // namespace mg::orch
