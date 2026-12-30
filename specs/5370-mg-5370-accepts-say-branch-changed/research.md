# Research: MG-5370 (code read at 64e037feee; nothing was run)

## What is there

- `CompareDock::acceptOpened` stores the waiting edit, previews the whole candidate on the stored branch and always asks. After a yes a newer version gives "Not accepted (ws.service.stale)".
- `CandidateDecisionsPanel::acceptPreviewed` stores the waiting edit and accepts the preview made earlier. It asks nothing. A preview on an older version gives the same refusal.
- A refused acceptance doesn't refresh what the studio shows. Both windows send `workspaceChanged` after an acceptance, and the studio then shows the stored song.
- The names in `merge.applied` say what is taken. The candidate is fixed by its content hash, so the same names mean the same values (unlike the source branch in MG-5350).

## Decisions

- **R1. Version seen.** *Decision*: what the studio shows at the press, after the waiting edit is stored. *Alternative*: the one at Preview part. The decisions window stays open beside the studio, so own edits made
  after the preview would be named as somebody else's.
- **R2. One box for the A/B page.** *Decision*: the places stand above today's question. It has No as the default and for Escape.
- **R3. A question of Accept part only for a changed branch.** *Rationale*: the preview is the look; `acceptPartByKeyboard` and the window flow rely on no question.
- **R4. When a new preview is enough.** *Decision*: when it is safe, and its result has the same content hash or it takes the same changes and the question will name what changed. The same hash alone isn't enough: when another
  writer took the part meanwhile, the branch is already the promised result and nothing is left to take. *Rationale*: after an own edit there is
  nothing to name, so the person would get another result than the preview showed, without a word. `acceptPartStoresPendingEditFirst` and the planted stale preview of the window flow ask for exactly that stop.
  *Alternative*: always stop. One more press for each unrelated change; MG-5350 decided against it (its R4).
- **R5. The box.** *Decision*: the decisions window uses the box of the compare window (`acceptQuestion`, title "Accept the candidate"), through one function that survives the end of its window.
  *Alternative*: `QMessageBox::question`; it isn't safe when the window goes away meanwhile, and it is one more box to list.
- **R6. No endless loop.** Each round needs a new version by another writer. When the new preview stands on the same version as the refused one, the refusal is shown.
- **R7. After a No.** *Decision*: send `workspaceChanged`, so the host shows the stored branch. The sentence "The studio shows the branch as it is now" comes only when the shown version is another one than before.
