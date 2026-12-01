# Data model: MG-456 Inline correction

## CorrectionRequest (stored)
Instruction blob (brief kind, `mg.region.instruction/1`) + event `candidate.correction` subject = task id:
{schema mg.candidate.correction/1, parent (record hash), instruction (blob hash), baseRevision, actor "user"}.
Identity = event id.

## Child candidate
An ordinary MG-363 candidate of the same task and base version (own `candidate/` draft branch); provenance role = the
parent's role, profile/model naming the engine (e.g. offline / native-correction:transpose).

## LineageLink (stored)
Event `candidate.lineage` subject = task id: {schema mg.candidate.lineage/1, parent, child, request}. At most one link
per child; links never form a cycle (results equal to existing candidates are refused).

## NativeCorrection
kind transpose (amount -24..24, != 0) | velocity (-126..126, != 0) | remove | lengthen (-90..300 percent, != 0, capped at
the end of the instruction's bars); locked notes skipped and returned.
