// `mg_evidence reproduce label` (MG-1162): one origin label and one outcome label per reproduction leg, with the
// leg's identity, written as a mg.reproduce_leg/1 record (evidence-reproduce-leg.schema.json in record-schemas.json).
// Contract: specs/1162-mg-1162-reproduction-labels/contracts/reproduce-label.md.
// MG-2940: a mg.reproduce_leg_input/2 leg writes mg.reproduce_leg/2 (evidence-reproduce-leg-v2.schema.json) with a plain
// explanation, engine/model versions, regeneration seed, per-leg tolerance and the reason of a leg that did not run.
#pragma once

#include "cli.h"

namespace mgevidence {

Command reproduceLabelCommand();

}  // namespace mgevidence
