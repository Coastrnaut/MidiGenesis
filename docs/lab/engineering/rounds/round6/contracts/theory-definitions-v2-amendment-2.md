# Theory definitions version 2, amendment A2 (MG-887)

- Amendment A2 to version 2, `docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md`, after amendment
  A1 (`theory-definitions-v2-amendment-1.md`, MG-882). A2 changes no rule text. It decides the reading A1.3 item 3 left
  open and relabels the two passages that reading affects.
- Fixtures: `tests/r6/theory/fixtures-v2/` (the manifest records this file's sha256 under `amendments.A2`; labels
  changed here list `A2` in `changes`). Written by `python -I scripts/experiments/validity.py theory write-v2`.
- Reference: the MG-875 reference checkers become reference version 3 (protocol section 12.1, change-log row R3-1).
- Status: decided by the research recheck of A1 (A2.3); research rechecks the committed labels after merge.

## A2.1 Reading of TD 9 step 4 under V8

TD 9 step 4: "*Inner-voice exception*: no finding when the voice is neither the highest nor the lowest in role order,
the span starting at tc is I (i), and r.pitch = n.pitch - 4 (scale degree 5)."

V8 item 3: "TD 9 step 2 (a rest ends the line) and step 4 (inner-voice exception) are unchanged."

V8 replaces the resolution test of TD 9 step 3 but defines no new r. Step 4 therefore tests r in its step-3 meaning:
"the voice's first note with onset in [tc, tc + 480] whose pitch differs from n.pitch", with n chosen by V5 and V8
item 2. When step 4 applies there is no finding, whatever V8 item 1 would say.

## A2.2 Relabelled passages

| passage | voice | n (V8 item 2) | inside the ending span | r (step 3) | label before A2 | label after A2 |
|---|---|---|---|---|---|---|
| hn.seventh_held_chord_tone-chorale-k00maj-0180 | T (inner) | B3 at 3840 | G3 at 4800 (V7) | G3 at tc = 5760, over I | one `vl.unresolved_leading_tone` finding, T 3840 warning (A1.2) | no finding; the rule in `expected_absent` |
| hn.seventh_held_chord_tone-chorale-k01min-0183 | A (inner) | B#3 at 960 | G#3 at 1920 (V7) | G#3 at tc, over i | one `vl.unresolved_leading_tone` finding, A 960 warning (A1.2) | no finding; the rule in `expected_absent` |

`changes` of both labels: ["C2", "A2"] (A1's finding is superseded; A1's table keeps the row as history). The other
19 labels of A1.2 and every other version 2 file are unchanged. Both passages are in the development split, so no
test-split number moves.

## A2.3 Research recheck

Research recheck of amendment A1 (research/paper commit ea165f0f7, docs/lab/eng-support/redteam-verification.md,
section "MG-882 amendment A1 recheck"): A1.1 agreed; 19 of 21 relabels agreed; on the two passages above research
reads step 4 as applying (the reading of A2.1), so neither has a finding. Recheck of the committed A2 labels: pending
(research).

## A2.4 Not decided here

A voice that holds degree 5 over tc without striking it again has no r in the window, so step 4 does not apply under
A2.1. Whether the exception should cover it is a version 3 question; A2 changes nothing for it.
