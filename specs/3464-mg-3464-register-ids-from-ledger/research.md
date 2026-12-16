# Research: MG-3464

## D1 Where the ids come from

- **Decision**: a small reader in the check itself: parse the ledger, take the `id` of every entry of `features`, keep those
  of the form `MG-` plus three or four digits with a number of at least 137, in number order.
- **Rationale**: the sorted order is needed, because the check reports the later features in order. Text order would put
  MG-1000 before MG-302.
- **Alternatives**: the reader of `research-records` reads the research ledger and keeps no order; a new last number in the
  check would be wrong again with the next feature.

## D2 A ledger that can't be used

- **Decision**: exit 2 with one line `ERROR cannot read <file>: <reason>`, the form the check already uses for its other
  inputs. "Holds no feature from MG-137 on" counts as a reason.
- **Rationale**: an empty list would refuse every id, several hundred lines that hide the cause.

## D3 The message

- **Decision**: `unknown feature id MG-9999 (not in the ledger from MG-137 on)`.
- **Finding**: the old text "(allowed MG-137..MG-993)" is written only in this file; no test compares it.

## D4 Planted ids

- **Decision**: the self-test works out the id after the last one and the first gap from the ledger it has read. If the
  ledger has no gap, the gap case uses the id after the last one again.
- **Finding**: today the gap is MG-994 to MG-999.

## D5 Same verdict as before

- **Finding** (read from the files on 2026-12-12, not by a run of the check): all 443 ids named by sources and all 474 ids of the
  feature map are in the ledger; the highest is MG-876. The ledger holds every id from MG-137 to MG-993, so nothing that was
  allowed is refused now.
