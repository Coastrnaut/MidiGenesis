# Data Model: MG-3009

## PickupRule (new, include/midigenesis/arrange/section_edit.h)
- ByOnset (default, value 0): today's ownership by onset bar.
- LeadsInto: a pickup note belongs to the bar it leads into (move and duplicate only; resize, split and delete ignore it).

## SectionEditRequest (extended)
- pickups: PickupRule, default ByOnset. Not serialised anywhere (requests are not stored); callers that do not set it get ByOnset.

## SectionEditSummary (extended, no field removed)
- pickupsMoved, pickupsCopied, pickupsDropped: int, default 0.
- notices gains: "pickup into '<label>' moves with it", "pickup into '<label>' stays with '<label>'", and the bar-1 notice (research.md R3).

## Refrain audition (studio, not stored)
- sides: A = document song ("now"), B = preview result ("after the edit").
- startBar: max(0, chorusStart - 1); loop: chorus bars plus the lead-in bar.
- state: disabled (no preview | no refrain | preview stale) | ready | loaded.
