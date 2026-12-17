# Research: MG-3644

## Where the 512 limit and the overlap refusal live

- Decision: the limits are in the offline review runner (`experiment.py` choice entry, `review_queue.py` job check,
  `chart_review.py` groups and the expanded-bundle check); the overlap refusal Music sees is the chart writer's
  `chart.write.overlap` ("… precedes its previous release …"), raised per written scope.
- Rationale: `midigenesis experiment` runs `mg.experiment/1` plans through `experiment.py`; the C++ lifecycle controller
  (`mg.experiment.controller/1`) receives observations, never edits.
- Finding: each scope (lane, section) is written once with all of its edits, so the writer's own check already sees
  that scope's final notes. A bundle is applied scope by scope; the final-state guarantee for a whole bundle or lane is
  therefore given by one check over the combined final rows before any write (new in `replaceChart`) and by the
  per-scope writes running on the bundle's own accumulating text. The title-148 chart is private and is not used; the
  synthetic swap on the dev fixture is the regression case.

## Applying whole lanes

- Decision: split absolute-tick lane notes by section in C++ and write each changed section through the existing
  writer as a preserved TAKE.
- Rationale: every existing write check (locked crossing notes, readback of other lanes and sections, MIDI layout) is
  reused; Python stays thin.
- Alternatives: Python splitting (rejected: heavy logic in Python); one TAKE for the whole lane (rejected: the chart
  format scopes TAKEs per section).

## Generators that add or remove notes

- Decision: chart-morph strategy output identities that do not map one to one become added notes or omissions with
  reason `strategy`; the readback compares with the writer's answer.
- Alternatives: keep refusing (rejected by owner decision 171).

## Acceptance for replaced lanes

- Decision: call `accept.accept` in process from `experiment.py` with a contract built from the proof's pinned final
  pair, the parent and the original; never pass report-only switches.
- Rationale: the guards (RG7, decision 154, E1, 140, 141) already exist there; no duplication.

## How parts are applied (implementation note)

The C++ writer has no 512 limit; the limit lived only in the Python runner. The runner already merges every edit of a
bundle that names the same lane and section into one writer call, so a scope is written once, on its final notes.
Parts of 512 are therefore the recording and naming unit (`parts` on the row, positions with part numbers in an overlap
refusal); writing part by part would only reintroduce intermediate states (the title-148 class of false refusal) and
index drift after onset changes. One choice is still one row, one score and at most one credit.

## Which generators add or remove notes today (probe, 2026-12-17)

All 175 enabled shape-notes catalogue entries were run through `chart-morph` (seed 7) on funk-002 BASS, CLAV, KICK and
SNARE in section 3. None returned an added note or dropped an input identity; the refusals seen were role, motif and
scope refusals unrelated to note counts. So generator output that adds or removes notes reaches the runner as a lane
replace (US4); the chart-morph change (FR-010) makes the strategy path accept such output when an editor produces it,
instead of refusing it with `chart.morph.identity`. The added-only and removed-only tests therefore use lane replace
entries (R-04, R-05 in `atomic_bundles_test.py`).
