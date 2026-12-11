# Research: RP-194

## D1. Delete only with five conditions met
- Decision: X06 recorded, file emptied, not protected, per-path approval, every reader re-pointed.
- Rationale: acceptance names each; steer §11.10 Q6/Q8 asks for per-path owner approval.
- Alternatives: delete by folder (rejected: folders mix protected and living files).

## D2. Delete, not archive
- Decision: no archive folder or copy; content stays in git history, reached by commit sha.
- Rationale: owner 2026-12-09 "delete, not archive"; only parked records are protected (owner 18:19).

## D3. Count by the owner's rule
- Decision: the counting rule of doc-cut-decision-packet.md §2 ("Also count tool READMEs"); pages, files and protected
  counts reported (steer §11.10 Q7). B16 (MG-1126) replaces the manual count once it exists.
- Alternatives: count only `.md` (rejected: the owner counts every file type under `docs/`).

## D4. Frozen records that name deleted paths
- Decision: not edited; resolved by commit sha through the paper README locator table (owner decision 5 of the packet).

## D5. One protocol file in `after-t6/`
- Decision: protocol plus wave records in one file; no new folder.
