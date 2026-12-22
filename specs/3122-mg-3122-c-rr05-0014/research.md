# Research: MG-3122

## R1 Already implemented?
Yes (MG-2211): Alt+Left restores the full ViewPlace. The existing test compares track, zoom and horizontal scroll only. Decision: add the source's exact sequence and compare row height and vertical scroll too. Alternative: close as covered (rejected: the source's "zoom and scroll" includes the vertical scroll the test never compares).

## R2 Planted fault
Decision: in `stepView`, a temporary line that keeps the current `vp.scrollX` (skip `vp.scrollX = to->scrollX`) must fail the slot; a second plant skipping `vp.rowHeight = to->rowHeight` must fail it too.
