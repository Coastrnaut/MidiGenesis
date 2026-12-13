// `mg_evidence reproduce label` (Round 8 MG-1162): one origin label and one outcome label per reproduction leg, with the
// leg's identity, written as a mg.reproduce_leg/1 record (evidence-reproduce-leg.schema.json in record-schemas.json).
// Contract: specs/1162-mg-1162-reproduction-labels/contracts/reproduce-label.md.
#pragma once

#include "cli.h"

namespace mgevidence {

Command reproduceLabelCommand();

}  // namespace mgevidence
